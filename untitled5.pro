QT       += core gui widgets printsupport
CONFIG   += c++17

# Desactivar OpenGL en QCustomPlot (ya lo teníamos)
DEFINES += QCP_NO_OPENGL

# Solución al "file too big / too many sections" de MinGW
QMAKE_CXXFLAGS += -Wa,-mbig-obj

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    qcustomplot.cpp

HEADERS += \
    mainwindow.h \
    qcustomplot.h

FORMS += \
    mainwindow.ui

    INCLUDEPATH += C:/qcp_2025
    LIBS       += -LC:/qcp_2025
    LIBS       += -lmuParserDLL
