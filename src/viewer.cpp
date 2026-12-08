#include "viewer.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

namespace {  // состояние окна (GLUT вызывает обработчики как обычные функции)
const MeshRenderer* g_source = nullptr;
const MeshRenderer* g_file = nullptr;
Camera g_cam;
bool g_showFile = false;
int g_winW = 1100, g_winH = 800, g_mouseX = 0, g_mouseY = 0, g_button = -1;

void zoom(float k) { g_cam.distance = std::min(20.0f, std::max(0.3f, g_cam.distance * k)); }

void updateTitle() {
    glutSetWindowTitle(g_showFile ? "LR3: mesh from output file" : "LR3: mesh from depth map");
}

void onDisplay() {
    (g_showFile ? g_file : g_source)->render(g_cam, g_winW, g_winH);
    glutSwapBuffers();
}

void onReshape(int w, int h) {
    g_winW = w;
    g_winH = std::max(h, 1);
}

void onMouse(int button, int state, int x, int y) {
    if (button == 3 || button == 4) {  // колесо мыши
        if (state == GLUT_DOWN) {
            zoom(button == 3 ? 0.9f : 1.1f);
            glutPostRedisplay();
        }
        return;
    }
    g_button = (state == GLUT_DOWN) ? button : -1;
    g_mouseX = x;
    g_mouseY = y;
}

void onMotion(int x, int y) {
    if (g_button == GLUT_LEFT_BUTTON) {  // вращение
        g_cam.rotY += (x - g_mouseX) * 0.4f;
        g_cam.rotX += (y - g_mouseY) * 0.4f;
    } else if (g_button == GLUT_RIGHT_BUTTON) {  // приближение
        zoom(std::exp((y - g_mouseY) * 0.005f));
    }
    g_mouseX = x;
    g_mouseY = y;
    glutPostRedisplay();
}

void onKeyboard(unsigned char key, int, int) {
    switch (std::tolower(key)) {
        case 27:
        case 'q': std::exit(0);
        case 'm':  // карта глубины / выходной файл
            if (g_file) g_showFile = !g_showFile;
            break;
        case 'w': g_cam.wire = !g_cam.wire; break;  // каркас
        case 't':  // вид сверху
            g_cam.rotX = g_cam.rotY = 0;
            g_cam.ortho = true;
            break;
        case 'o': g_cam.ortho = !g_cam.ortho; break;  // перспектива / ортогональная
        case '+':
        case '=': zoom(0.9f); break;
        case '-': zoom(1.1f); break;
        default: return;
    }
    updateTitle();
    glutPostRedisplay();
}
}  // namespace

void Viewer::run(int& argc, char** argv, const MeshRenderer& source,
                 const MeshRenderer* fromFile) {
    g_source = &source;
    g_file = fromFile;
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(g_winW, g_winH);
    glutCreateWindow("LR3");
    MeshRenderer::initGL();
    updateTitle();
    glutDisplayFunc(onDisplay);
    glutReshapeFunc(onReshape);
    glutMouseFunc(onMouse);
    glutMotionFunc(onMotion);
    glutKeyboardFunc(onKeyboard);
    glutMainLoop();
}
