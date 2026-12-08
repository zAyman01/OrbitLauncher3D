#include "Game.h"
#include "HUD.h"
#include "Renderer.h"
#include <GL/freeglut.h>

// Owner: Member 1 (Tech Lead — Physics & Core Engine)

namespace {
GameContext g_game;
CameraState g_camera;
int g_windowWidth = 1280;
int g_windowHeight = 720;
int g_lastTimeMs = 0;

// Mouse camera control
bool g_mouseDragging = false;
int g_lastMouseX = 0;
int g_lastMouseY = 0;

void displayCallback() {
    renderScene(g_game, g_camera);
    renderHUD(g_game, g_windowWidth, g_windowHeight);
    glutSwapBuffers();
}

void reshapeCallback(int w, int h) {
    g_windowWidth = (w > 0) ? w : 1;
    g_windowHeight = (h > 0) ? h : 1;
    reshapeViewport(g_windowWidth, g_windowHeight);
}

void timerCallback(int value) {
    (void)value;
    const int nowMs = glutGet(GLUT_ELAPSED_TIME);
    const float realDt = (g_lastTimeMs > 0) ? (nowMs - g_lastTimeMs) / 1000.0f : 0.016f;
    g_lastTimeMs = nowMs;

    updateGame(g_game, realDt);
    glutPostRedisplay();
    glutTimerFunc(16, timerCallback, 0);
}


void keyboardCallback(unsigned char key, int x, int y) {
    (void)x;
    (void)y;

    if (key == 27) {
        glutLeaveMainLoop();
        return;
    }

    // Camera mode: switch between 3 modes
    if (key == 'c' || key == 'C') {
        if (g_camera.mode == CameraMode::OVERVIEW) {
            g_camera.mode = CameraMode::TOP_DOWN;
            g_camera.pitchDeg = 85.0f;
            g_camera.distance = 30.0f;
        }
        else if (g_camera.mode == CameraMode::TOP_DOWN) {
            g_camera.mode = CameraMode::FOLLOW;
            g_camera.distance = 12.0f;
            g_camera.pitchDeg = 25.0f;
        }
        else {
            g_camera.mode = CameraMode::OVERVIEW;
            g_camera.yawDeg = 25.0f;
            g_camera.pitchDeg = 28.0f;
            g_camera.distance = 26.0f;
        }
        glutPostRedisplay();
        return;
    }

    // Camera rotation
    if (key == 'j' || key == 'J') {
        g_camera.yawDeg -= 5.0f;
    }
    else if (key == 'l' || key == 'L') {
        g_camera.yawDeg += 5.0f;
    }
    else if (key == 'i' || key == 'I') {
        g_camera.pitchDeg += 3.0f;
    }
    else if (key == 'k' || key == 'K') {
        g_camera.pitchDeg -= 3.0f;
    }
    else {
        handleKeyDown(g_game, key);
        return;
    }

    // Keep camera pitch within safe limits
    if (g_camera.pitchDeg > 85.0f)
        g_camera.pitchDeg = 85.0f;

    if (g_camera.pitchDeg < -85.0f)
        g_camera.pitchDeg = -85.0f;

    glutPostRedisplay();
}


void mouseCallback(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            g_mouseDragging = true;
            g_lastMouseX = x;
            g_lastMouseY = y;
        }
        else if (state == GLUT_UP) {
            g_mouseDragging = false;
        }
    }
}

void mouseMotionCallback(int x, int y) {
    if (!g_mouseDragging)
        return;

    int deltaX = x - g_lastMouseX;
    int deltaY = y - g_lastMouseY;

    g_camera.yawDeg += deltaX * 0.5f;
    g_camera.pitchDeg -= deltaY * 0.5f;

    // Limit camera pitch
    if (g_camera.pitchDeg > 85.0f)
        g_camera.pitchDeg = 85.0f;

    if (g_camera.pitchDeg < -85.0f)
        g_camera.pitchDeg = -85.0f;

    g_lastMouseX = x;
    g_lastMouseY = y;

    glutPostRedisplay();
}



void specialCallback(int key, int x, int y) {
    (void)x;
    (void)y;
    handleSpecialKey(g_game, key);
}
} // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(g_windowWidth, g_windowHeight);
    glutCreateWindow("Orbit Launcher 3D");

    initOpenGL();
    initGame(g_game);

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutSpecialFunc(specialCallback);

    // Mouse camera controls
    glutMouseFunc(mouseCallback);
    glutMotionFunc(mouseMotionCallback);
    
    glutTimerFunc(16, timerCallback, 0);

    glutMainLoop();
    return 0;
}
