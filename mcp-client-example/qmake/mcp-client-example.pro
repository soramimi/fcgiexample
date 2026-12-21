QMAKE_PROJECT_DEPTH = 0

DESTDIR = $$PWD/../../_bin/

TARGET = mcp-client-example
TEMPLATE = app
CONFIG += console c++20
CONFIG -= app_bundle
CONFIG -= qt

DEFINES += NOMINMAX

INCLUDEPATH += $$PWD/../src
INCLUDEPATH += $$PWD/../src/common

win32:INCLUDEPATH += C:/vcpkg/installed/x64-windows/include
win32:LIBS += -LC:/vcpkg/installed/x64-windows/lib

# OpenSSL

linux {
    static_link_openssl {
        LIBS += $$OPENSSL_LIB_DIR/libssl.a $$OPENSSL_LIB_DIR/libcrypto.a -ldl
    } else {
        LIBS += -lssl -lcrypto
    }
}
haiku:LIBS += -lssl -lcrypto -lnetwork
macx:INCLUDEPATH += /opt/homebrew/include
macx:LIBS += /opt/homebrew/lib/libssl.a /opt/homebrew/lib/libcrypto.a
win32:LIBS += -llibcrypto -llibssl


SOURCES += \
        ../src/inet/httpstatus.cpp \
        ../src/inet/inetclient.cpp \
        ../src/inet/inetresolver.cpp \
        ../src/inet/webclient.cpp \
        ../src/main.cpp

HEADERS += \
	../src/common/base64.h \
	../src/common/jstream.h \
	../src/inet/httpstatus.h \
	../src/inet/inetclient.h \
	../src/inet/inetresolver.h \
	../src/inet/webclient.h

DISTFILES += \
	../src/inet/httpstatus.txt
