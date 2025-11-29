# QCustomPlot 配置
# 正确的配置（因为 pri 文件已经在 QCustomPlot 目录内）：
INCLUDEPATH += $$PWD
SOURCES += $$PWD/qcustomplot.cpp
HEADERS += $$PWD/qcustomplot.h

# 对于 Qt6
QT += openglwidgets

win32 {
    LIBS += -lopengl32
}