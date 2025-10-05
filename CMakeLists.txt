# Минимальная требуемая версия CMake
cmake_minimum_required(VERSION 3.16)

# Имя проекта и указание языка (C++)
project(AffineLabQtGL LANGUAGES CXX)

# Установка стандарта C++17
set(CMAKE_CXX_STANDARD 17)
# Требование соблюдения стандарта
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Включение автоматической генерации MOC файлов для Qt
set(CMAKE_AUTOMOC ON)

# Поиск и подключение компонентов Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets Gui)

# Создание исполняемого файла с указанием исходных файлов
add_executable(AffineLabQtGL
    main.cpp
    glview.cpp
    glview.h
)

# Подключение библиотек Qt к целевому исполняемому файлу
target_link_libraries(AffineLabQtGL
    PRIVATE
      Qt6::Widgets      # Виджеты Qt
      Qt6::OpenGLWidgets # Виджеты OpenGL
      Qt6::Gui          # Графический интерфейс
)
