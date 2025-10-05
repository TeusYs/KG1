#include "glview.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QtMath>

static const char* vsrc = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;

// Матрицы как массивы векторов
uniform vec4 uM[4];
uniform vec4 uV[4];
uniform vec4 uP[4];

out vec3 vertexColor;

//  умножение матрицы на вектор
vec4 multiplyMatrixVector(const vec4 matrix[4], vec4 vector) {
    return vec4(
        dot(matrix[0], vector),
        dot(matrix[1], vector),
        dot(matrix[2], vector),
        dot(matrix[3], vector)
    );
}

void main(){
    vec4 pos = vec4(aPos, 1.0);

    // Умножаем матрицы : P * V * M * pos
    pos = multiplyMatrixVector(uM, pos);
    pos = multiplyMatrixVector(uV, pos);
    pos = multiplyMatrixVector(uP, pos);

    gl_Position = pos;

    // Цвета
    if (gl_VertexID >= 16 && gl_VertexID <= 21) {
        if (gl_VertexID == 16 || gl_VertexID == 17) vertexColor = vec3(1.0, 0.0, 0.0);
        else if (gl_VertexID == 18 || gl_VertexID == 19) vertexColor = vec3(0.0, 1.0, 0.0);
        else vertexColor = vec3(0.0, 0.0, 1.0);
    } else {
        vertexColor = vec3(1.0);
    }
}
)GLSL";

static const char* fsrc = R"GLSL(
#version 330 core
out vec4 fragColor;
in vec3 vertexColor;

void main(){
    fragColor = vec4(vertexColor, 1.0);
}
)GLSL";

GLView::GLView(QWidget* parent)
    : QOpenGLWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);

    // БУКВА "T" ИЗ ДВУХ ВЫТЯНУТЫХ КУБОВ
    m_vertices = {
        // ВЕРХНЯЯ ПЕРЕКЛАДИНА (горизонтальный вытянутый куб, ЦЕНТР НАД НОЖКОЙ)
        // Задняя грань
        {-2, 2, 0}, {4, 2, 0}, {4, 3, 0}, {-2, 3, 0},  // Сместили: было -3..3, стало -2..4
        // Передняя грань
        {-2, 2, 1}, {4, 2, 1}, {4, 3, 1}, {-2, 3, 1},      // Сместили: было -3..3, стало -2..4

        // НИЖНЯЯ НОЖКА (вертикальный вытянутый куб, ЛЕВЫЙ НИЖНИЙ УГОЛ В НАЧАЛЕ КООРДИНАТ)
        // Задняя грань
        {0, 0, 0}, {2, 0, 0}, {2, 2, 0}, {0, 2, 0},
        // Передняя грань
        {0, 0, 1}, {2, 0, 1}, {2, 2, 1}, {0, 2, 1},

        // Оси координат
        {0,0,0}, {10,0,0},    // ось X
        {0,0,0}, {0,10,0},     // ось Y
        {0,0,0}, {0,0,15}      // ось Z
    };

    // Индексы для линий двух кубов
    m_edgesIdx = {
        // ВЕРХНЯЯ ПЕРЕКЛАДИНА (14)
        // Задняя грань
        0,11, 10,1, 1,2, 2,3, 3,0,
        // Передняя грань
        4,15, 14,5, 5,6, 6,7, 7,4,
        // Боковые ребра
        0,4, 1,5, 2,6, 3,7,

        // НИЖНЯЯ НОЖКА (11)
        // Задняя грань
        8,9, 9,10,  11,8,
        // Передняя грань
        12,13, 13,14,  15,12,
        // Боковые ребра
        8,12, 9,13,

        // Оси координат
        16,17, 18,19, 20,21
    };

    connect(&m_timer, &QTimer::timeout, this, [this]{
        tick(1.0f/60.0f);
        update();
    });

    m_T = {0, 0, 0};
    m_S = {1.0f, 1.0f, 1.0f};
}
GLView::~GLView(){
    makeCurrent();
    if (m_ebo) glDeleteBuffers(1, &m_ebo);
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    doneCurrent();
}

void GLView::initializeGL(){
    initializeOpenGLFunctions();

    m_prog.create();
    m_prog.addShaderFromSourceCode(QOpenGLShader::Vertex, vsrc);
    m_prog.addShaderFromSourceCode(QOpenGLShader::Fragment, fsrc);
    m_prog.link();

    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);

    glGenBuffers(1, &m_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, m_vertices.size() * sizeof(QVector3D), m_vertices.constData(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(QVector3D), (void*)0);

    glGenBuffers(1, &m_ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_edgesIdx.size() * sizeof(unsigned int), m_edgesIdx.constData(), GL_STATIC_DRAW);

    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glLineWidth(1.6f);
    glClearColor(0.07f, 0.07f, 0.10f, 1.0f);
}

void GLView::resizeGL(int w, int h){
    glViewport(0, 0, w, h);
}

void GLView::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float V[16], P[16], M_axes[16], M_cube[16];
    getViewMatrix(V);
    getProjectionMatrix(P);
    getIdentityMatrix(M_axes);
    getModelMatrix(M_cube);

    m_prog.bind();
    glBindVertexArray(m_vao);

    // Функция для передачи матрицы как массива векторов
    auto setMatrix = [&](const char* name, const float matrix[16]) {
        QVector4D rows[4] = {
            QVector4D(matrix[0], matrix[1], matrix[2], matrix[3]),
            QVector4D(matrix[4], matrix[5], matrix[6], matrix[7]),
            QVector4D(matrix[8], matrix[9], matrix[10], matrix[11]),
            QVector4D(matrix[12], matrix[13], matrix[14], matrix[15])
        };
        m_prog.setUniformValueArray(name, rows, 4);
    };

    // 1. Оси координат (без трансформации)
    setMatrix("uM", M_axes);
    setMatrix("uV", V);
    setMatrix("uP", P);
    glDrawElements(GL_LINES, 6, GL_UNSIGNED_INT, (void*)(44 * sizeof(unsigned int)));

    // 2. Куб (с трансформацией)
    setMatrix("uM", M_cube);
    setMatrix("uV", V);
    setMatrix("uP", P);
    glDrawElements(GL_LINES, 44, GL_UNSIGNED_INT, 0);

    glBindVertexArray(0);
    m_prog.release();
}

// ЕДИНИЧНАЯ МАТРИЦА
void GLView::getIdentityMatrix(float result[16]) const {
    for (int i = 0; i < 16; ++i) result[i] = 0.0f;
    result[0] = result[5] = result[10] = result[15] = 1.0f;
}

// УМНОЖЕНИЕ МАТРИЦ 4x4
void GLView::multiplyMatrices(float result[16], const float a[16], const float b[16]) const {
    for (int i = 0; i < 16; ++i) result[i] = 0.0f;

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            for (int k = 0; k < 4; ++k) {
                result[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j];
            }
        }
    }
}

// МАТРИЦА МОДЕЛИ
void GLView::getModelMatrix(float result[16]) const {
    float T[16], R[16], S[16];
    getTranslationMatrix(T, m_T);
    getRotationMatrix(R, m_Rdeg);
    getScaleMatrix(S, m_S);

    // M = T * R * S
    float temp[16];
    multiplyMatrices(temp, R, S);
    multiplyMatrices(result, T, temp);
}

// МАТРИЦА ПЕРЕНОСА
void GLView::getTranslationMatrix(float result[16], const QVector3D& translation) const {
    getIdentityMatrix(result);
    result[3] = translation.x();
    result[7] = translation.y();
    result[11] = translation.z();
}

// МАТРИЦА МАСШТАБИРОВАНИЯ
void GLView::getScaleMatrix(float result[16], const QVector3D& scale) const {
    getIdentityMatrix(result);
    result[0] = scale.x();
    result[5] = scale.y();
    result[10] = scale.z();
}

// МАТРИЦА ВРАЩЕНИЯ
void GLView::getRotationMatrix(float result[16], const QVector3D& rotationDegrees) const {
    float rx = qDegreesToRadians(rotationDegrees.x());
    float ry = qDegreesToRadians(rotationDegrees.y());
    float rz = qDegreesToRadians(rotationDegrees.z());

    // Матрица вращения вокруг X
    float Rx[16] = {
        1.0f, 0.0f,      0.0f,      0.0f,
        0.0f, cosf(rx), -sinf(rx),  0.0f,
        0.0f, sinf(rx),  cosf(rx),  0.0f,
        0.0f, 0.0f,      0.0f,      1.0f
    };

    // Матрица вращения вокруг Y
    float Ry[16] = {
        cosf(ry),  0.0f, sinf(ry), 0.0f,
        0.0f,      1.0f, 0.0f,     0.0f,
        -sinf(ry), 0.0f, cosf(ry), 0.0f,
        0.0f,      0.0f, 0.0f,     1.0f
    };

    // Матрица вращения вокруг Z
    float Rz[16] = {
        cosf(rz), -sinf(rz), 0.0f, 0.0f,
        sinf(rz),  cosf(rz), 0.0f, 0.0f,
        0.0f,      0.0f,     1.0f, 0.0f,
        0.0f,      0.0f,     0.0f, 1.0f
    };

    // R = Rz * Ry * Rx
    float temp[16];
    multiplyMatrices(temp, Ry, Rx);
    multiplyMatrices(result, Rz, temp);
}

// МАТРИЦА ВИДА
void GLView::getViewMatrix(float result[16]) const {
    QVector3D eye(0, 0, 5);
    QVector3D center(0, 0, 0);
    QVector3D up(0, 1, 0);

    QVector3D f = (center - eye).normalized();
    QVector3D s = QVector3D::crossProduct(f, up).normalized();
    QVector3D u = QVector3D::crossProduct(s, f);

    float data[16] = {
        s.x(), s.y(), s.z(), -QVector3D::dotProduct(s, eye),
        u.x(), u.y(), u.z(), -QVector3D::dotProduct(u, eye),
        -f.x(), -f.y(), -f.z(), QVector3D::dotProduct(f, eye),
        0.0f, 0.0f, 0.0f, 1.0f
    };

    for (int i = 0; i < 16; ++i) result[i] = data[i];
}

// МАТРИЦА КАБИНЕТНОЙ ПРОЕКЦИИ (УВЕЛИЧЕННАЯ ОБЛАСТЬ ВИДИМОСТИ)
void GLView::getCabinetProjectionMatrix(float result[16]) const {
    // Увеличил область видимости для большой буквы "T"
    const float left = -20.0f;
    const float right = 20.0f;
    const float bottom = -15.0f;
    const float top = 15.0f;
    const float nearPlane = 0.1f;
    const float farPlane = 1000.0f;

    // Параметры кабинетной проекции
    float f = 0.5f;
    float alpha = M_PI / 4.0f;

    // Матрица кабинетной проекции
    float cabinet[16] = {
        1.0f, 0.0f, -f * cosf(alpha), 0.0f,
        0.0f, 1.0f, -f * sinf(alpha), 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };

    // Ортографическая проекция
    float ortho[16] = {
        2.0f / (right - left), 0.0f, 0.0f, -(right + left) / (right - left),
        0.0f, 2.0f / (top - bottom), 0.0f, -(top + bottom) / (top - bottom),
        0.0f, 0.0f, -2.0f / (farPlane - nearPlane), -(farPlane + nearPlane) / (farPlane - nearPlane),
        0.0f, 0.0f, 0.0f, 1.0f
    };

    multiplyMatrices(result, ortho, cabinet);
}

// МАТРИЦА ПРОЕКЦИИ
void GLView::getProjectionMatrix(float result[16]) const {
    getCabinetProjectionMatrix(result);
}


void GLView::tick(float dt){
    if (!m_anim) return;

    const float omega = 3.5f;
    const float c = 2.0f * omega;

    auto stepAxis = [&](float s, float v, float target, float &sOut, float &vOut){
        float a = -c * v - omega * omega * (s - target);
        v += a * dt;
        s += v * dt;
        sOut = s;
        vOut = v;
    };

    float sx = m_S.x(), sy = m_S.y(), sz = m_S.z();
    float vx = m_S_vel.x(), vy = m_S_vel.y(), vz = m_S_vel.z();

    stepAxis(sx, vx, m_S_target.x(), sx, vx);
    stepAxis(sy, vy, m_S_target.y(), sy, vy);
    stepAxis(sz, vz, m_S_target.z(), sz, vz);

    m_S = QVector3D(sx, sy, sz);
    m_S_vel = QVector3D(vx, vy, vz);

    const bool near = (std::abs(sx - m_S_target.x()) < 0.002f && std::abs(vx) < 0.002f) &&
                      (std::abs(sy - m_S_target.y()) < 0.002f && std::abs(vy) < 0.002f) &&
                      (std::abs(sz - m_S_target.z()) < 0.002f && std::abs(vz) < 0.002f);

    if (near) {
        m_anim = false;
        m_timer.stop();
    }
}

void GLView::resetAll(){
    m_T = {0, 0, 0};
    m_Rdeg = {0, 0, 0};
    m_S = {1.0f, 1.0f, 1.0f};
    m_S_vel = {0, 0, 0};
    m_anim = false;
    m_timer.stop();
    update();
}

void GLView::toggleAnim(){
    if (!m_anim) {
        m_S_vel = {0, 0, 0};
        m_anim = true;
        m_timer.start(16);
    } else {
        m_anim = false;
        m_timer.stop();
    }
}

void GLView::keyPressEvent(QKeyEvent *e){
    const bool Shift = e->modifiers() & Qt::ShiftModifier;
    const float tr = Shift ? 0.2f : 0.1f;
    const float rot = Shift ? 10.0f : 5.0f;
    const float sc = Shift ? 0.15f : 0.07f;

    switch (e->key()) {
    case Qt::Key_Left:  m_T.setX(m_T.x() - tr); break;
    case Qt::Key_Right: m_T.setX(m_T.x() + tr); break;
    case Qt::Key_Up:    m_T.setY(m_T.y() + tr); break;
    case Qt::Key_Down:  m_T.setY(m_T.y() - tr); break;
    case Qt::Key_PageUp:   m_T.setZ(m_T.z() + tr); break;    // Перемещение вперед по Z
    case Qt::Key_PageDown: m_T.setZ(m_T.z() - tr); break;    // Перемещение назад по Z

    case Qt::Key_W: m_Rdeg.setX(m_Rdeg.x() + rot); break;
    case Qt::Key_S: m_Rdeg.setX(m_Rdeg.x() - rot); break;
    case Qt::Key_A: m_Rdeg.setY(m_Rdeg.y() + rot); break;
    case Qt::Key_D: m_Rdeg.setY(m_Rdeg.y() - rot); break;
    case Qt::Key_Q: m_Rdeg.setZ(m_Rdeg.z() + rot); break;
    case Qt::Key_E: m_Rdeg.setZ(m_Rdeg.z() - rot); break;

    case Qt::Key_Plus:
    case Qt::Key_Equal: m_S *= (1.0f + sc); break;
    case Qt::Key_Minus:
    case Qt::Key_Underscore:
        m_S *= (1.0f - sc);
        m_S.setX(std::max(0.05f, m_S.x()));
        m_S.setY(std::max(0.05f, m_S.y()));
        m_S.setZ(std::max(0.05f, m_S.z()));
        break;

    case Qt::Key_Space: toggleAnim(); break;
    case Qt::Key_R: resetAll(); break;

    default: QOpenGLWidget::keyPressEvent(e); return;
    }

    update();
}

void GLView::mousePressEvent(QMouseEvent *e){
    m_lastPos = e->pos();
}

void GLView::mouseMoveEvent(QMouseEvent *e){
    QPoint d = e->pos() - m_lastPos;
    m_lastPos = e->pos();

    if (e->buttons() & Qt::LeftButton) {
        m_Rdeg.setY(m_Rdeg.y() + d.x() * 0.5f);
        m_Rdeg.setX(m_Rdeg.x() + d.y() * 0.5f);
        update();
    } else if (e->buttons() & Qt::RightButton) {
        m_T += QVector3D(d.x(), -d.y(), 0) * (1.0f / 200.0f);
        update();
    }
}

void GLView::wheelEvent(QWheelEvent *e){
    float steps = e->angleDelta().y() / 120.0f;
    float s = 1.0f + 0.1f * steps;

    m_S *= s;
    m_S.setX(std::max(0.05f, m_S.x()));
    m_S.setY(std::max(0.05f, m_S.y()));
    m_S.setZ(std::max(0.05f, m_S.z()));

    update();
}
