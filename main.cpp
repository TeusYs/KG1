#include <QApplication>
#include <QSurfaceFormat>
#include <QWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "glview.h"
#include <QLabel>
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // Запросим современный профиль OpenGL Core 3.3
    QSurfaceFormat fmt;
    fmt.setRenderableType(QSurfaceFormat::OpenGL);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setVersion(3, 3);
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    fmt.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    QSurfaceFormat::setDefaultFormat(fmt);

    QWidget window;
    window.setWindowTitle("ЛР1 (Qt + QOpenGLWidget): аффинные преобразования и проекции");

    // Создадим виджет GLView
    GLView* glView = new GLView();

    // Создадим панель с кнопками
    QWidget* buttonPanel = new QWidget();
    QVBoxLayout* mainButtonLayout = new QVBoxLayout(buttonPanel);
    mainButtonLayout->setAlignment(Qt::AlignTop);

    // Группа для кнопок перемещения
    QWidget* moveGroup = new QWidget();
    QVBoxLayout* moveLayout = new QVBoxLayout(moveGroup);

    QLabel* moveLabel = new QLabel("Перемещение:");
    moveLabel->setAlignment(Qt::AlignCenter);

    QPushButton* moveUpButton = new QPushButton("Up");
    QPushButton* moveDownButton = new QPushButton("Down");
    QPushButton* moveLeftButton = new QPushButton("Left");
    QPushButton* moveRightButton = new QPushButton("Right");

    moveUpButton->setFixedSize(60, 30);
    moveDownButton->setFixedSize(60, 30);
    moveLeftButton->setFixedSize(60, 30);
    moveRightButton->setFixedSize(60, 30);

    moveLayout->addWidget(moveLabel);
    QHBoxLayout* moveHorizontalLayout1 = new QHBoxLayout();
    moveHorizontalLayout1->addWidget(moveUpButton);
    moveHorizontalLayout1->addWidget(moveDownButton);
    moveLayout->addLayout(moveHorizontalLayout1);

    QHBoxLayout* moveHorizontalLayout = new QHBoxLayout();
    moveHorizontalLayout->addWidget(moveLeftButton);
    moveHorizontalLayout->addWidget(moveRightButton);
    moveLayout->addLayout(moveHorizontalLayout);
    moveGroup->setLayout(moveLayout);


    // Группа для кнопок вращения
    QWidget* rotateGroup = new QWidget();
    QVBoxLayout* rotateLayout = new QVBoxLayout(rotateGroup);

    QLabel* rotateLabel = new QLabel("Вращение:");
    rotateLabel->setAlignment(Qt::AlignCenter);

    QPushButton* rotateXButton = new QPushButton("Rotate X+");
    QPushButton* rotateYButton = new QPushButton("Rotate Y+");

    rotateXButton->setFixedSize(60, 30);
    rotateYButton->setFixedSize(60, 30);

    rotateLayout->addWidget(rotateLabel);
    QHBoxLayout* rotateHorizontalLayout = new QHBoxLayout();
    rotateHorizontalLayout->addWidget(rotateXButton);
    rotateHorizontalLayout->addWidget(rotateYButton);
    rotateLayout->addLayout(rotateHorizontalLayout);
    rotateGroup->setLayout(rotateLayout);

    // Группа для кнопок масштабирования
    QWidget* scaleGroup = new QWidget();
    QVBoxLayout* scaleLayout = new QVBoxLayout(scaleGroup);

    QLabel* scaleLabel = new QLabel("Масштабирование:");
    scaleLabel->setAlignment(Qt::AlignCenter);

    QPushButton* scaleUpButton = new QPushButton("Scale +");
    QPushButton* scaleDownButton = new QPushButton("Scale -");

    scaleUpButton->setFixedSize(60, 30);
    scaleDownButton->setFixedSize(60, 30);

    scaleLayout->addWidget(scaleLabel);
    QHBoxLayout* scaleHorizontalLayout = new QHBoxLayout();
    scaleHorizontalLayout->addWidget(scaleUpButton);
    scaleHorizontalLayout->addWidget(scaleDownButton);
    scaleLayout->addLayout(scaleHorizontalLayout);
    scaleGroup->setLayout(scaleLayout);

    // Группа для кнопок действия
    QWidget* actionGroup = new QWidget();
    QVBoxLayout* actionLayout = new QVBoxLayout(actionGroup);

    QLabel* actionLabel = new QLabel("Действия:");
    actionLabel->setAlignment(Qt::AlignCenter);

    QPushButton* resetButton = new QPushButton("Reset");
    QPushButton* animButton = new QPushButton("Anim");

    resetButton->setFixedSize(60, 30);
    animButton->setFixedSize(60, 30);

    actionLayout->addWidget(actionLabel);
    QHBoxLayout* actionHorizontalLayout = new QHBoxLayout();
    actionHorizontalLayout->addWidget(resetButton);
    actionHorizontalLayout->addWidget(animButton);
    actionLayout->addLayout(actionHorizontalLayout);
    actionGroup->setLayout(actionLayout);

    // Добавим все группы на основную панель
    mainButtonLayout->addWidget(moveGroup);
    mainButtonLayout->addWidget(rotateGroup);
    mainButtonLayout->addWidget(scaleGroup);
    mainButtonLayout->addWidget(actionGroup);

    // Layout для окна, разделение на GLView и панель
    QHBoxLayout* mainLayout = new QHBoxLayout(&window);
    buttonPanel->setFixedWidth(150); // Сделаем панель уже
    mainLayout->addWidget(buttonPanel);
    mainLayout->addWidget(glView);

    window.resize(1200, 800);
    window.show();

    // Связываем кнопки с действиями
    QObject::connect(resetButton, &QPushButton::clicked, glView, &GLView::resetAll);
    QObject::connect(animButton, &QPushButton::clicked, glView, &GLView::toggleAnim);
    QObject::connect(moveUpButton, &QPushButton::clicked, glView, &GLView::moveUp);
    QObject::connect(moveDownButton, &QPushButton::clicked, glView, &GLView::moveDown);
    QObject::connect(moveLeftButton, &QPushButton::clicked, glView, &GLView::moveLeft);
    QObject::connect(moveRightButton, &QPushButton::clicked, glView, &GLView::moveRight);
    QObject::connect(rotateXButton, &QPushButton::clicked, glView, &GLView::rotateX);
    QObject::connect(rotateYButton, &QPushButton::clicked, glView, &GLView::rotateY);
    QObject::connect(scaleUpButton, &QPushButton::clicked, glView, &GLView::scaleUp);
    QObject::connect(scaleDownButton, &QPushButton::clicked, glView, &GLView::scaleDown);

    return app.exec();
}

