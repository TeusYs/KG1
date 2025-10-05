#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QVector>
#include <QVector3D>
#include <QTimer>
#include <QKeyEvent>
#include <QEvent>

class GLView : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    explicit GLView(QWidget* parent = nullptr);
    ~GLView() override;

    void moveUp() { keyPressEvent(new QKeyEvent(QEvent::KeyPress, Qt::Key_Up, Qt::NoModifier)); }
    void moveDown() { keyPressEvent(new QKeyEvent(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier)); }
    void moveLeft() { keyPressEvent(new QKeyEvent(QEvent::KeyPress, Qt::Key_Left, Qt::NoModifier)); }
    void moveRight() { keyPressEvent(new QKeyEvent(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier)); }

    void rotateX() { keyPressEvent(new QKeyEvent(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier)); }
    void rotateY() { keyPressEvent(new QKeyEvent(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier)); }

    void scaleUp() { keyPressEvent(new QKeyEvent(QEvent::KeyPress, Qt::Key_Plus, Qt::NoModifier)); }
    void scaleDown() { keyPressEvent(new QKeyEvent(QEvent::KeyPress, Qt::Key_Minus, Qt::NoModifier)); }

    void resetAll();
    void toggleAnim();

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void keyPressEvent(QKeyEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;

private:
    GLuint m_vao = 0, m_vbo = 0, m_ebo = 0;
    QOpenGLShaderProgram m_prog;

    QVector<QVector3D> m_vertices;
    QVector<unsigned int> m_edgesIdx;

    QVector3D m_T {0,0,0};
    QVector3D m_Rdeg {0,0,0};
    QVector3D m_S {1,1,1};

    float m_nearZ = 0.1f, m_farZ = 3000.0f;

    QTimer m_timer;
    bool m_anim = false;
    QVector3D m_S_target {1.8f, 1.2f, 0.8f};
    QVector3D m_S_vel {0,0,0};

    QPoint m_lastPos;

    // Методы для создания матриц
    void getIdentityMatrix(float result[16]) const;
    void getModelMatrix(float result[16]) const;
    void getViewMatrix(float result[16]) const;
    void getProjectionMatrix(float result[16]) const;

    // Вспомогательные методы
    void getTranslationMatrix(float result[16], const QVector3D& translation) const;
    void getRotationMatrix(float result[16], const QVector3D& rotationDegrees) const;
    void getScaleMatrix(float result[16], const QVector3D& scale) const;
    void getCabinetProjectionMatrix(float result[16]) const;
    void multiplyMatrices(float result[16], const float a[16], const float b[16]) const;

    void tick(float dt);
};
