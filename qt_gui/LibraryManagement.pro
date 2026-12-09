QT += core gui widgets
CONFIG += c++11
TEMPLATE = app
TARGET = LibraryManagement

INCLUDEPATH += ..

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    ../Resource.cpp \
    ../Book.cpp \
    ../Magazine.cpp \
    ../ElectronicResource.cpp \
    ../User.cpp \
    ../BorrowRecord.cpp \
    ../Library.cpp \
    ../LibraryStorage.cpp

HEADERS += \
    mainwindow.h \
    ../Resource.h \
    ../Book.h \
    ../Magazine.h \
    ../ElectronicResource.h \
    ../User.h \
    ../BorrowRecord.h \
    ../Library.h \
    ../LibraryStorage.h \
    ../CollectionUtils.h

FORMS += mainwindow.ui

win32:QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
