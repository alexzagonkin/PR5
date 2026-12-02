QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    uavsimulator.cpp \
    mavlinkmanager.cpp \
    fleetregistry.cpp \
    flightlogger.cpp \
    customchart.cpp

HEADERS += \
    mainwindow.h \
    mavlinkparser.h \
    uavsimulator.h \
    mavlinkmanager.h \
    fleetregistry.h \
    flightlogger.h \
    customchart.h
