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

    const auto prevBestScores = g_game.bestScores;
    updateGame(g_game, realDt);
    if (g_game.bestScores != prevBestScores) {
        saveBestScores(g_game);
    }
    glutPostRedisplay();
    glutTimerFunc(16, timerCallback, 0);
}

void keyboardCallback(unsigned char key, int x, int y) {
    (void)x;
    (void)y;
    if (key == 27) { // ESC
        glutLeaveMainLoop();
        return;
    }
    if (handleCameraKey(g_camera, key)) {
        glutPostRedisplay();
        return;
    }
    handleKeyDown(g_game, key);
}

void mouseCallback(int button, int state, int x, int y) {
    handleCameraMouse(g_camera, button, state, x, y);
}

void mouseMotionCallback(int x, int y) {
    if (!g_camera.isDragging) {
        return;
    }
    handleCameraMotion(g_camera, x, y);
    glutPostRedisplay();
}
void mouseWheelCallback(int wheel, int direction, int x, int y) {
    (void)wheel;
    (void)x;
    (void)y;

    handleCameraScroll(g_camera, direction);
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
    loadBestScores(g_game);

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutSpecialFunc(specialCallback);
    glutMouseFunc(mouseCallback);
    glutMouseWheelFunc(mouseWheelCallback);
    glutMotionFunc(mouseMotionCallback);
    glutTimerFunc(16, timerCallback, 0);

    glutMainLoop();
    return 0;
}
