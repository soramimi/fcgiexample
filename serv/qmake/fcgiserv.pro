TARGET = fcgiserv
TEMPLATE = app
CONFIG += console c++17
CONFIG -= app_bundle
CONFIG -= qt

OBJECTS_DIR = $$PWD/build/fcgiserv-obj

DESTDIR = $$PWD/../../_bin

INCLUDEPATH += $$PWD/../../

unix:LIBS += -lpthread

SOURCES += \
	../../misc/ChaCha20.cpp \
	../../misc/uuid.cpp \
	../base64.cpp \
	../httpserver.cpp \
	../httpstatus.cpp \
	../mcp.cpp \
	../misc.cpp \
	../event.cpp \
	../FcgiProcess.cpp \
	../sha1.c \
	../debug.cpp \
	../main.cpp

HEADERS += \
	../../misc/ChaCha20.h \
	../../misc/fmt.h \
	../../misc/joinpath.h \
	../../misc/jstream.h \
	../../misc/strformat.h \
	../../misc/toi.h \
	../../misc/uuid.h \
	../base64.h \
	../httpserver.h \
	../httpstatus.h \
	../mcp.h \
	../misc.h \
	../sha1.h \
	../socket.h \
	../event.h \
	../mutex.h \
	../FcgiProcess.h \
	../debug.h
