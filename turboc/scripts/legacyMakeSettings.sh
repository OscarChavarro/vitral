# Settings shared by compileWithMake.sh and runTests.sh, the scripts of the
# build with GNU make only. Read with "." from the root of the turboc port,
# with the arguments of the calling script as positional parameters (make
# arguments such as CXX=... or IRIX_ABI=...). It sets:
#   MAKE_COMMAND  GNU make: "make" on Linux, "gmake" where make is the
#                 system one (IRIX)
#   JOBS          one job per CPU
#   FEATURES      the image formats of the libraries found (i.e. libjpeg 6a
#                 from Debian and libpng 1.2 built in /usr/local on Debian
#                 1.1); "WITH_JPEG= WITH_PNG=" on the command line turns
#                 them off
# and checks the compiler and the ABI against the ones of the last build,
# kept in buildmk.config: when they change, it cleans everything first, so
# that the objects of different compilers or ABIs are never mixed.

MAKE_COMMAND=make
if ! make --version 2>/dev/null | grep GNU > /dev/null; then
    if type gmake > /dev/null 2>&1; then
        MAKE_COMMAND=gmake
    fi
fi
# No nproc on IRIX and Tru64
JOBS=`nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || true`
if [ -z "$JOBS" ]; then
    JOBS=1
fi

FEATURES=
if [ -f /usr/include/jpeglib.h ] || [ -f /usr/local/include/jpeglib.h ]; then
    FEATURES="$FEATURES WITH_JPEG=1"
fi
if [ -f /usr/include/png.h ] || [ -f /usr/local/include/png.h ]; then
    FEATURES="$FEATURES WITH_PNG=1"
fi

CONFIG_CXX="${CXX:-g++}"
CONFIG_ABI="${IRIX_ABI:-}"
for argument in "$@"; do
    case "$argument" in
        CXX=*) CONFIG_CXX=`echo "$argument" | sed 's/^CXX=//'` ;;
        IRIX_ABI=*) CONFIG_ABI=`echo "$argument" | sed 's/^IRIX_ABI=//'` ;;
    esac
done
CONFIG="CXX=$CONFIG_CXX IRIX_ABI=$CONFIG_ABI"
LAST_CONFIG=
if [ -f buildmk.config ]; then
    LAST_CONFIG=`cat buildmk.config`
fi
if [ -n "$LAST_CONFIG" ] && [ "$LAST_CONFIG" != "$CONFIG" ]; then
    echo "=== New configuration ($CONFIG), was ($LAST_CONFIG): clean"
    $MAKE_COMMAND clean > /dev/null
fi
echo "$CONFIG" > buildmk.config
