#include "renderer.h"
#include <algorithm>
#include <cmath>
#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

void MeshRenderer::setMesh(const Mesh& m) {
    const size_t n = m.points.size();
    vertices_.resize(n * 3);
    for (size_t i = 0; i < n; ++i) {
        vertices_[i * 3] = (float)m.points[i].x;
        vertices_[i * 3 + 1] = (float)m.points[i].y;
        vertices_[i * 3 + 2] = (float)m.points[i].z;
    }
    indices_.clear();
    for (const Polygon& p : m.polygons)
        indices_.insert(indices_.end(), {p.v[0], p.v[1], p.v[2]});
    for (int k = 0; k < 3; ++k) {
        min_[k] = max_[k] = n ? vertices_[k] : 0;
        for (size_t i = 0; i < n; ++i) {
            min_[k] = std::min(min_[k], vertices_[i * 3 + k]);
            max_[k] = std::max(max_[k], vertices_[i * 3 + k]);
        }
    }
    // нормаль точки = сумма векторных произведений рёбер прилегающих полигонов
    normals_.assign(n * 3, 0.0f);
    for (size_t t = 0; t < indices_.size(); t += 3) {
        const float *a = &vertices_[indices_[t] * 3], *b = &vertices_[indices_[t + 1] * 3],
                    *c = &vertices_[indices_[t + 2] * 3];
        const float u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]},
                    v[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
        const float nrm[3] = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2],
                              u[0] * v[1] - u[1] * v[0]};
        for (int k = 0; k < 3; ++k)
            for (int j = 0; j < 3; ++j) normals_[indices_[t + k] * 3 + j] += nrm[j];
    }
    for (size_t i = 0; i < n; ++i) {
        float* d = &normals_[i * 3];
        const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (len > 1e-12f) {
            d[0] /= len;
            d[1] /= len;
            d[2] /= len;
        } else {
            d[0] = d[1] = 0;
            d[2] = 1;
        }
    }
    // цвет по глубине: синий -> голубой -> зелёный -> жёлтый -> красный
    static const float stops[5][3] = {{0.15f, 0.25f, 0.85f},
                                      {0.10f, 0.75f, 0.90f},
                                      {0.25f, 0.80f, 0.30f},
                                      {0.95f, 0.85f, 0.20f},
                                      {0.90f, 0.25f, 0.15f}};
    const float zr = std::max(1e-6f, max_[2] - min_[2]);
    colors_.resize(n * 3);
    for (size_t i = 0; i < n; ++i) {
        const float s = 4 * (vertices_[i * 3 + 2] - min_[2]) / zr;
        const int k = std::min(3, (int)s);
        for (int c = 0; c < 3; ++c)
            colors_[i * 3 + c] = stops[k][c] * (1 - (s - k)) + stops[k + 1][c] * (s - k);
    }
}

void MeshRenderer::initGL() {
    glClearColor(0.12f, 0.13f, 0.15f, 1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);  // оболочка видна с обеих сторон
    const GLfloat amb[] = {0.25f, 0.25f, 0.25f, 1}, d0[] = {0.8f, 0.8f, 0.8f, 1},
                  d1[] = {0.3f, 0.3f, 0.35f, 1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, d0);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, d1);
    glEnable(GL_COLOR_MATERIAL);  // материал берётся из цвета вершин
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

void MeshRenderer::drawArrays(bool useColors) const {
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, vertices_.data());
    glNormalPointer(GL_FLOAT, 0, normals_.data());
    if (useColors) {
        glEnableClientState(GL_COLOR_ARRAY);
        glColorPointer(3, GL_FLOAT, 0, colors_.data());
    }
    glDrawElements(GL_TRIANGLES, (GLsizei)indices_.size(), GL_UNSIGNED_INT, indices_.data());
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

// Оси X (красная), Y (зелёная), Z (синяя) в углу габаритного контейнера
void MeshRenderer::drawAxes() const {
    const float* o = min_;
    const float len = 0.25f * std::max(max_[0] - o[0], max_[1] - o[1]);
    glDisable(GL_LIGHTING);
    glLineWidth(2);
    glBegin(GL_LINES);
    glColor3f(1, 0.2f, 0.2f);
    glVertex3f(o[0], o[1], o[2]);
    glVertex3f(o[0] + len, o[1], o[2]);
    glColor3f(0.2f, 1, 0.2f);
    glVertex3f(o[0], o[1], o[2]);
    glVertex3f(o[0], o[1] + len, o[2]);
    glColor3f(0.3f, 0.5f, 1);
    glVertex3f(o[0], o[1], o[2]);
    glVertex3f(o[0], o[1], o[2] + len);
    glEnd();
    glLineWidth(1);
    glEnable(GL_LIGHTING);
}

void MeshRenderer::render(const Camera& cam, int w, int h) const {
    glViewport(0, 0, w, h);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (empty()) return;
    const float dx = max_[0] - min_[0], dy = max_[1] - min_[1], dz = max_[2] - min_[2];
    const float radius = 0.5f * std::sqrt(dx * dx + dy * dy + dz * dz);
    const float aspect = (float)w / h, zn = radius * 0.05f, zf = radius * 20.0f;
    // 0.36397 = tan(20 градусов)
    const float top = (cam.ortho ? cam.distance * radius : zn) * 0.36397f;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // ортогональная проекция: размеры не зависят от глубины; иначе перспектива
    if (cam.ortho)
        glOrtho(-top * aspect, top * aspect, -top, top, zn, zf);
    else
        glFrustum(-top * aspect, top * aspect, -top, top, zn, zf);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    // направленные источники света
    const GLfloat l0[] = {0.4f, 0.6f, 1, 0}, l1[] = {-0.6f, -0.3f, 0.4f, 0};
    glLightfv(GL_LIGHT0, GL_POSITION, l0);
    glLightfv(GL_LIGHT1, GL_POSITION, l1);
    glTranslatef(0, 0, -cam.distance * radius);
    glRotatef(cam.rotX, 1, 0, 0);
    glRotatef(cam.rotY, 0, 1, 0);
    glTranslatef(-(min_[0] + max_[0]) / 2, -(min_[1] + max_[1]) / 2, -(min_[2] + max_[2]) / 2);

    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1, 1);
    drawArrays(true);  // заливка
    glDisable(GL_POLYGON_OFFSET_FILL);
    if (cam.wire) {  // каркас поверх заливки
        glDisable(GL_LIGHTING);
        glColor3f(0.05f, 0.05f, 0.05f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        drawArrays(false);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glEnable(GL_LIGHTING);
    }
    drawAxes();
}
