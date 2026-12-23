# URL: http://wvware.sourceforge.net/libwmf.html + https://github.com/caolanm/libwmf + https://github.com/ArtifexSoftware/urw-base35-fonts
# License: GNU GPL v2 - https://www.gnu.org/licenses/old-licenses/gpl-2.0.html

TEMPLATE = lib
CONFIG += staticlib
TARGET = tp_libwmf

QT += core gui

CONFIG -= warn_on
CONFIG += exceptions_off rtti_off warn_off

THIRDPARTY_LIBWMF_PATH = $${PWD}/libwmf-1e088a3
THIRDPARTY_LIBWMF_CONFIG_PATH = $${PWD}/config

include(../../Features.pri)
include(../CommonSettings.pri)
include(../FreeType/FreeType.pri)
include(../libjpeg/libjpeg.pri)
include(../libpng/libpng.pri)
include(../zlib/zlib.pri)
include(../libexpat/libexpat.pri)

INCLUDEPATH = \
    $${THIRDPARTY_LIBWMF_CONFIG_PATH} \
    $${THIRDPARTY_LIBWMF_PATH}/include \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa \
    $${THIRDPARTY_LIBWMF_PATH}/src \
    $${INCLUDEPATH}

DEFINES += LIBWMF_STATIC
DEFINES += HAVE_CONFIG_H
DEFINES += HAVE_LIBFREETYPE
DEFINES += HAVE_LIBPNG
DEFINES += HAVE_LIBJPEG
win32 {
    DEFINES += MSWIN32
} else {
    DEFINES += HAVE_UNISTD_H
}
!disable_libexpat {
    DEFINES += HAVE_EXPAT
}

SOURCES += \
    $${THIRDPARTY_LIBWMF_CONFIG_PATH}/fontsprovider/fontsprovider.cpp

HEADERS += \
    $${THIRDPARTY_LIBWMF_CONFIG_PATH}/fontsprovider/fontsprovider.h

# find ./src -name '*.c' | egrep -v "(/src/convert/|/src/extra/trio/|/src/io-|$(egrep -R '^main ' src/extra/gd | sed 's|:.*||' | xargs | sed 's/ /|/g'))" | LANG=C sort | sed 's|^\.|    $${THIRDPARTY_LIBWMF_PATH}| ; s|$| \\|'
SOURCES += \
    $${THIRDPARTY_LIBWMF_PATH}/src/api.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/bbuf.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_clip.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_gd.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_gd2.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_io.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_io_dp.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_io_file.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_io_ss.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_jpeg.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_png.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_ss.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_wbmp.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfontg.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfontl.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfontmb.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfonts.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfontt.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdft.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdhelpers.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdtables.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdxpm.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/font.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/eps.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/fig.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/foreign.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/ipa.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/plot.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/svg.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/template.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/x.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/xgd.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/meta.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/player.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/recorder.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/stream.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/wmf.c \
    $${THIRDPARTY_LIBWMF_PATH}/src/xml.c \

# find ./src -name '*.h' | LANG=C sort | sed 's|^\.|    $${THIRDPARTY_LIBWMF_PATH}| ; s|$| \\|'
HEADERS += \
    $${THIRDPARTY_LIBWMF_PATH}/src/api.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/bbuf.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_clip.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gd_io.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdcache.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfontg.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfontl.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfontmb.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfonts.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdfontt.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/gdhelpers.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/jisx0208.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/gd/wbmp.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/trio/strio.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/trio/trio.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/extra/trio/triop.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/font.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusMonoPS-Bold.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusMonoPS-Bold.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusMonoPS-BoldItalic.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusMonoPS-BoldItalic.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusMonoPS-Italic.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusMonoPS-Italic.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusMonoPS-Regular.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusMonoPS-Regular.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusRoman-Bold.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusRoman-Bold.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusRoman-BoldItalic.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusRoman-BoldItalic.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusRoman-Italic.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusRoman-Italic.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusRoman-Regular.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusRoman-Regular.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusSans-Bold.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusSans-Bold.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusSans-BoldItalic.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusSans-BoldItalic.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusSans-Italic.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusSans-Italic.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusSans-Regular.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/NimbusSans-Regular.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/StandardSymbolsPS.afm.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/StandardSymbolsPS.t1.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/fonts/fontmap.in.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/eps.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/eps/bmp.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/eps/device.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/eps/draw.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/eps/region.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/fig.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/fig/bmp.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/fig/color.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/fig/device.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/fig/draw.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/fig/font.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/fig/region.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/ipa.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/ipa/bmp.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/ipa/clamp.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/ipa/glyph.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/plot.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/plot/bmp.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/plot/device.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/plot/draw.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/plot/region.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/svg.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/svg/bmp.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/svg/device.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/svg/draw.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/svg/region.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/template.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/x.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/x/bmp.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/x/color.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/x/device.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/x/draw.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/x/font.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/x/region.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/xgd.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/xgd/bmp.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/xgd/device.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/xgd/draw.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/xgd/font.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/ipa/xgd/region.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/metadefs.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/player.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/player/clip.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/player/color.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/player/coord.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/player/dc.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/player/defaults.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/player/meta.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/player/record.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/player/region.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/recorder.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/stream.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/wmfdefs.h \
    $${THIRDPARTY_LIBWMF_PATH}/src/xml.h \
    $${THIRDPARTY_LIBWMF_CONFIG_PATH}/wmfconfig.h

TR_EXCLUDE += $${THIRDPARTY_LIBWMF_PATH}/* $${THIRDPARTY_LIBWMF_CONFIG_PATH}/*

