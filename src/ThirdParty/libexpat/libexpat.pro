# URL: https://github.com/libexpat/libexpat
# License: MIT License - https://github.com/libexpat/libexpat/blob/master/expat/COPYING

TEMPLATE = lib
CONFIG += staticlib
TARGET = tp_libexpat

#QT -= core gui

CONFIG -= warn_on
CONFIG += exceptions_off rtti_off warn_off

THIRDPARTY_LIBEXPAT_PATH = $${PWD}/expat-2.11.0
THIRDPARTY_LIBEXPAT_CONFIG_PATH = $${PWD}/config

include(../../Features.pri)
include(../CommonSettings.pri)
include(../zlib/zlib.pri)

*g++*|*clang*|*llvm*|*xcode* {
    greaterThan(QT_MAJOR_VERSION, 6) {
        CONFIG += libexpat_c11
    }
    equals(QT_MAJOR_VERSION, 6) : greaterThan(QT_MINOR_VERSION, 5) {
        CONFIG += libexpat_c11
    }
    libexpat_c11 {
        QMAKE_CFLAGS += -std=gnu11
    } else {
        QMAKE_CFLAGS += -std=gnu99
    }
}

INCLUDEPATH = $${THIRDPARTY_LIBEXPAT_CONFIG_PATH} $${THIRDPARTY_LIBEXPAT_PATH}/lib $${INCLUDEPATH}

DEFINES += XML_POOR_ENTROPY XML_STATIC

# find ./lib -name '*.c' | grep -v '/random_' | LANG=C sort | sed 's|^\.|    $${THIRDPARTY_LIBEXPAT_PATH}| ; s|$| \\|'
SOURCES += \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xcs.c \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xmlparse.c \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xmlrole.c \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xmltok.c \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xmltok_impl.c \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xmltok_ns.c \

# find ./lib -name '*.h' | LANG=C sort | sed 's|^\.|    $${THIRDPARTY_LIBEXPAT_PATH}| ; s|$| \\|'
HEADERS += \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/ascii.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/asciitab.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/entities.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/expat.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/expat_external.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/fallthrough.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/hash_table.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/iasciitab.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/internal.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/latin1tab.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/memory_sanitizer.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/nametab.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/random_arc4random.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/random_arc4random_buf.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/random_dev_urandom.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/random_getentropy.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/random_getrandom.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/random_rand_s.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/siphash.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/utf8tab.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/winconfig.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xcs.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xmlrole.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xmltok.h \
    $${THIRDPARTY_LIBEXPAT_PATH}/lib/xmltok_impl.h \
    $${THIRDPARTY_LIBEXPAT_CONFIG_PATH}/expat_config.h

TR_EXCLUDE += $${THIRDPARTY_LIBEXPAT_PATH}/* $${THIRDPARTY_LIBEXPAT_CONFIG_PATH}/*

