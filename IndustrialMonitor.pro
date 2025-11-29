QT += core gui network sql widgets opengl printsupport

CONFIG += c++17

TARGET = IndustrialMonitor
TEMPLATE = app

# QCustomPlot 配置
INCLUDEPATH += $$PWD/thirdparty/QCustomPlot
HEADERS += $$PWD/thirdparty/QCustomPlot/qcustomplot.h
SOURCES += $$PWD/thirdparty/QCustomPlot/qcustomplot.cpp

# 源代码文件
SOURCES += \
    src/main.cpp \
    src/loginwindow.cpp \
    src/mainwindow.cpp \
    src/lowercomputer.cpp \
    src/database.cpp \
    src/webserver.cpp\
    src/lowercomputerwindow.cpp

HEADERS += \
    include/loginwindow.h \
    include/mainwindow.h \
    include/lowercomputer.h \
    include/database.h \
    include/webserver.h\
    include/lowercomputerwindow.h

# 编译输出目录
DESTDIR = $$PWD/bin
OBJECTS_DIR = $$PWD/build/obj
MOC_DIR = $$PWD/build/moc
RCC_DIR = $$PWD/build/rcc
UI_DIR = $$PWD/build/ui

# 包含路径
INCLUDEPATH += $$PWD/include

# 编译器设置
win32 {
    LIBS += -lws2_32 -lopengl32
}

# 调试版本设置
CONFIG(debug, debug|release) {
    TARGET = IndustrialMonitor_debug
    DEFINES += DEBUG
}

# 发布版本设置
CONFIG(release, debug|release) {
    TARGET = IndustrialMonitor
    DEFINES += QT_NO_DEBUG_OUTPUT
}
