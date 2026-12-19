#!/bin/sh
# Builds the turboc port with GNU make only, for legacy systems without CMake
# (i.e. Debian 1.1 with gcc 2.7.2 and GNU make 3.75):
#   - the base library (base/build/libvitral_base.a) and the testsuite
#     programs that need no window system, testsuite/OfflineExamples
#     (AlgebraicExpressionExample, ImageOfflineExample, PolygonTriangulation,
#     Rasterizer2DExample, RaytracingOfflineExample, WireframeOfflineExample)
#   - when OpenGL is found (<GL/gl.h> in /usr/include, /usr/X11R6/include or
#     $GL_DIR/include, see findLegacyGlDir.sh), the opengl1, xlib, xt and xaw
#     libraries and the Athena variant of
#     testsuite/ApplicationCases/SceneEditorApplication
#   - when Motif is found as well (<Xm/Xm.h>, i.e. LessTif), the xm library
#     and the Motif variant of the scene editor
#   - when GLUT is found as well (<GL/glut.h>), the glut library and the
#     programs of testsuite/OpenGL1Examples (CameraExample, ImageExample,
#     MeshExample, PolygonClippingExample) and testsuite/_APITests
#     (_OpenGL1HelloWorld, _OpenGL1PbufferExample)
# Each executable goes to the build/ folder of its project, so it can be run
# from its folder with ./run.sh (./runXawOpenGL1.sh for the scene editor).
# The VGA examples need CMake: compile.sh builds them. The unit tests of the
# base library (base/src/test) are not built here: runTests.sh builds and
# runs them.
#
# The build is incremental, but the Makefiles do not track header
# dependencies: run "compileWithMake.sh clean" after changing headers.
#
# Usage: compileWithMake.sh [make arguments, e.g. WITH_POSIX_THREADS=1 or clean]
#   GL_DIR=<prefix> (environment) OpenGL outside the system folders, i.e.
#   GL_DIR=$HOME/mesa/usr for Mesa unpacked there; by default, the newest
#   Mesa built in /usr/local/src (i.e. /usr/local/src/Mesa-3.0)
#   CXX=<compiler> and, on IRIX, IRIX_ABI=n32|64 (environment or arguments)
#   select the compiler and the ABI (see legacy.mk), i.e. on IRIX
#   "CXX=CC IRIX_ABI=64 compileWithMake.sh" builds with MIPSpro for the 64 ABI
#
# The compiler and the ABI of the last build are kept in buildmk.config: when
# they change, the build starts with a clean, so that the objects of
# different compilers or ABIs are never mixed (see legacyMakeSettings.sh).
# Give them in the environment when the programs are run with run.sh (which
# calls this script without arguments), i.e. "CXX=CC IRIX_ABI=64 sh runAll.sh".
set -e

ROOT_DIR=`dirname "$0"`
ROOT_DIR=`cd "$ROOT_DIR/.." && pwd`
cd "$ROOT_DIR"

. "$ROOT_DIR/scripts/legacyMakeSettings.sh"

if [ "$1" = "clean" ]; then
    $MAKE_COMMAND "$@"
    rm -f buildmk.config
    exit 0
fi

GL_DIR=`sh "$ROOT_DIR/scripts/findLegacyGlDir.sh"`
export GL_DIR
TARGETS=all
if [ -n "$GL_DIR" ] || [ -f /usr/include/GL/gl.h ] || \
   [ -f /usr/X11R6/include/GL/gl.h ]; then
    TARGETS="$TARGETS scene-editor"
    if [ -f /usr/X11R6/include/Xm/Xm.h ] || [ -f /usr/include/Xm/Xm.h ]; then
        TARGETS="$TARGETS scene-editor-motif"
    fi
    if [ -f "$GL_DIR/include/GL/glut.h" ] || [ -f /usr/include/GL/glut.h ] || \
       [ -f /usr/X11R6/include/GL/glut.h ]; then
        TARGETS="$TARGETS glut-examples"
    fi
    if [ -n "$GL_DIR" ]; then
        echo "=== OpenGL from $GL_DIR"
    fi
fi
echo "=== Building with $MAKE_COMMAND: $TARGETS$FEATURES $*"
$MAKE_COMMAND -j "$JOBS" $TARGETS $FEATURES "$@"

if [ -f base/build/libvitral_base.a ]; then
    echo "=== Libraries:"
    for library in base/build/libvitral_base*.a \
                   dos/build/libvitral_dos.a opengl1/build/libvitral_opengl1.a \
                   xlib/build/libvitral_xlib.a \
                   xt/build/libvitral_xt.a xaw/build/libvitral_xaw.a \
                   xm/build/libvitral_xm.a glut/build/libvitral_glut.a; do
        if [ -f "$library" ]; then
            echo "$library"
        fi
    done
    echo "=== Testsuite programs (run them with ./run.sh from their folders):"
    for program in testsuite/OfflineExamples/*/build/* \
                   testsuite/OpenGL1Examples/*/build/* \
                   testsuite/_APITests/*/build/* \
                   testsuite/ApplicationCases/SceneEditorApplication/build/*/*; do
        if [ -f "$program" ]; then
            echo "$program"
        fi
    done
fi
