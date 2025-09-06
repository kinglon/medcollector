QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    Utility/DumpUtil.cpp \
    Utility/IcrCriticalSection.cpp \
    Utility/ImCharset.cpp \
    Utility/ImPath.cpp \
    Utility/LogBuffer.cpp \
    Utility/LogUtil.cpp \
    Utility/SyncHttpClient.cpp \
    Utility/qcompressor.cpp \
    collectorcontroller.cpp \
    exportgoodscontroller.cpp \
    filehttpclient.cpp \
    gettextdialog.cpp \
    goodsdialog.cpp \
    goodshttpclient.cpp \
    goodswindow.cpp \
    importshopcontroller.cpp \
    loginwindow.cpp \
    main.cpp \
    mainwindow.cpp \
    modifypassworddialog.cpp \
    myprogressdialog.cpp \
    pathutil.cpp \
    productdialog.cpp \
    productmanager.cpp \
    settingdialog.cpp \
    settingmanager.cpp \
    shophttpclient.cpp \
    uiutil.cpp

HEADERS += \
    Utility/DumpUtil.h \
    Utility/IcrCriticalSection.h \
    Utility/ImCharset.h \
    Utility/ImPath.h \
    Utility/LogBuffer.h \
    Utility/LogMacro.h \
    Utility/LogUtil.h \
    Utility/SyncHttpClient.h \
    Utility/qcompressor.h \
    collectorcontroller.h \
    exportgoodscontroller.h \
    filehttpclient.h \
    gettextdialog.h \
    goodsdialog.h \
    goodshttpclient.h \
    goodswindow.h \
    importshopcontroller.h \
    loginwindow.h \
    mainwindow.h \
    modifypassworddialog.h \
    myprogressdialog.h \
    pathutil.h \
    productdialog.h \
    productmanager.h \
    settingdialog.h \
    settingmanager.h \
    shophttpclient.h \
    uiutil.h

FORMS += \
    gettextdialog.ui \
    goodsdialog.ui \
    goodswindow.ui \
    mainwindow.ui \
    loginwindow.ui \
    modifypassworddialog.ui \
    productdialog.ui \
    settingdialog.ui

# Enable PDB generation
QMAKE_CFLAGS_RELEASE += /Zi
QMAKE_CXXFLAGS_RELEASE += /Zi
QMAKE_LFLAGS_RELEASE += /DEBUG

# Enable log context
DEFINES += QT_MESSAGELOGCONTEXT

RESOURCES += \
    resource.qrc

# QXlsx
include(../QXlsx/QXlsx.pri)
INCLUDEPATH += ../QXlsx/header/
