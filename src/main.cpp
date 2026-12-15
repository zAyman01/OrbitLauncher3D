#include "Game.h"
#include "HUD.h"
#include "Menu.h"
#include "MenuView.h"
#include "Records.h"
#include "Renderer.h"
#include "Sound.h"
#include <GL/freeglut.h>

// Owner: Member 1 (Tech Lead — Physics & Core Engine)

#ifdef _WIN32
// Laptops with two GPUs run OpenGL on the slower integrated one unless the .exe exports these
// symbols, which the NVIDIA and AMD drivers look for.
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

namespace {
    constexpr const char* RECORDS_FILE = "best_score.txt";

    GameContext g_game;
    CameraState g_camera;
    int g_windowWidth = 1280;
    int g_windowHeight = 720;
    int g_lastTimeMs = 0;

    bool isMenuOpen() {
        return g_game.state != GameState::AIMING && g_game.state != GameState::FLYING;
    }

    // Moves the game forward by the real time since the last frame, then saves and plays sounds.
    void advanceGame() {
        const int nowMs = glutGet(GLUT_ELAPSED_TIME);
        const float realDt = static_cast<float>(nowMs - g_lastTimeMs) / 1000.0f;
        g_lastTimeMs = nowMs;

        updateGame(g_game, realDt);
        updateCamera(g_camera, g_game, realDt);
        if (g_game.recordsChanged) {
            saveRecords(g_game, RECORDS_FILE);
            g_game.recordsChanged = false;
        }
        if (g_game.pendingSound != GameSound::NONE) {
            playSound(g_game.pendingSound);
            g_game.pendingSound = GameSound::NONE;
        }
    }

    // Some drivers start with VSync off, which shows up as tearing and uneven motion.
    void enableVSync() {
#ifdef _WIN32
        using SwapIntervalFn = int(__stdcall*)(int);
        const auto swapInterval = reinterpret_cast<SwapIntervalFn>(glutGetProcAddress("wglSwapIntervalEXT"));
        if (swapInterval != nullptr) {
            swapInterval(1);
        }
#endif
    }

    // Draws one frame and immediately asks for the next. With VSync on, glutSwapBuffers() waits
    // for the screen, so the game runs at exactly the monitor's refresh rate.
    void displayCallback() {
        advanceGame();
        if (g_game.quitRequested) {
            glutLeaveMainLoop();
            return;
        }
        renderScene(g_game, g_camera);
        if (isMenuOpen()) {
            renderMenu(g_game, g_windowWidth, g_windowHeight);
        } else {
            renderHUD(g_game, g_windowWidth, g_windowHeight);
        }
        glutSwapBuffers();
        glutPostRedisplay();
    }

    void reshapeCallback(int w, int h) {
        g_windowWidth = (w > 0) ? w : 1;
        g_windowHeight = (h > 0) ? h : 1;
        reshapeViewport(g_windowWidth, g_windowHeight);
    }

    // Window and sound keys first, then the camera, then the game.
    void keyboardCallback(unsigned char key, int x, int y) {
        (void) x;
        (void) y;
        if (key == 'f' || key == 'F') {
            glutFullScreenToggle();
        } else if (key == 'm' || key == 'M') {
            toggleMute();
        } else if (!handleCameraKey(g_camera, key)) {
            handleKeyDown(g_game, key);
        }
    }

    void mouseCallback(int button, int state, int x, int y) {
        const int item = menuItemAt(g_game, g_windowHeight, x, y);
        if (item >= 0 && button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
            selectMenuItem(g_game, item);
            activateMenuItem(g_game);
        } else {
            handleCameraMouse(g_camera, button, state, x, y);
        }
    }

    void mouseDragCallback(int x, int y) {
        handleCameraMotion(g_camera, x, y);
    }

    void mouseHoverCallback(int x, int y) {
        const int item = menuItemAt(g_game, g_windowHeight, x, y);
        if (item >= 0) {
            selectMenuItem(g_game, item);
        }
    }

    void specialCallback(int key, int x, int y) {
        (void) x;
        (void) y;
        handleSpecialKey(g_game, key);
    }
} // namespace

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutSetOption(GLUT_MULTISAMPLE, 4); // Smooths jagged edges.
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutInitWindowSize(g_windowWidth, g_windowHeight);
    glutCreateWindow("Orbit Launcher 3D");

    enableVSync();
    initOpenGL();
    initGame(g_game);
    loadRecords(g_game, RECORDS_FILE);
    createSounds();

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutSpecialFunc(specialCallback);
    glutMouseFunc(mouseCallback);
    glutMotionFunc(mouseDragCallback);
    glutPassiveMotionFunc(mouseHoverCallback);

    glutMainLoop();
    return 0;
}
