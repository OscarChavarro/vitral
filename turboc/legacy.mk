# Settings shared by the Makefiles of the turboc port for legacy toolchains
# without CMake (i.e. GNU make 3.75 and gcc 2.7.2 on Debian 1.1). Each
# Makefile sets VITRAL_DIR (this folder, relative to it) before including it.
#
# Options (on the make command line):
#   WITH_POSIX_THREADS=1 WITH_JPEG=1 WITH_PNG=1 WITH_ZLIB=1 WITH_FREETYPE=1
# and, also from the environment:
#   X11_DIR=<prefix>  X11 prefix (default /usr/X11R6)
#   GL_DIR=<prefix>   prefix of an OpenGL implementation outside the system
#                     folders, i.e. GL_DIR=/usr/local/src/Mesa-3.0 (the
#                     default of scripts/findLegacyGlDir.sh, used by
#                     scripts/compileWithMake.sh)
#   CXX=<compiler>    the C++ compiler, g++ by default (i.e. CXX=CC, the
#                     MIPSpro compiler of IRIX)
#   IRIX_ABI=<abi>    on IRIX, the ABI of the build: n32 (the default) or 64

# g++ unless the command line or the environment give another compiler
ifeq ($(origin CXX),default)
CXX = g++
endif
AR = ar
RANLIB = ranlib
OPTIMIZATION = -O2
WARNINGS = -Wall
EXTRA_CXXFLAGS =
EXTRA_LIBS =
# Flags of every link command (i.e. the ABI on IRIX)
LEGACY_LDFLAGS =

# gcc 2.x needs exception handling to be enabled explicitly, and gcc 2.7.2
# only catches an exception by a base class (i.e. `catch (const Exception&)`)
# with RTTI, which needs <typeinfo> in every file (Gcc2TypeInfo.h; the code
# itself does not use RTTI). gcc 2.7.2 also crashes when inlining functions
# with exception cleanups, and with optimizations its exception tables refer
# to deleted labels (undefined .Lnnn references when linking), so it builds
# without optimizations
GXX_VERSION := $(shell $(CXX) -dumpversion)
ifeq ($(firstword $(subst ., ,$(GXX_VERSION))),2)
OPTIMIZATION = -O0
LEGACY_CXXFLAGS = -fhandle-exceptions -frtti -fno-inline \
    -include $(VITRAL_DIR)/base/src/main/vsdk/toolkit/common/Gcc2TypeInfo.h
else
LEGACY_CXXFLAGS =
endif
# Alpha traps on infinities, NaNs and denormals unless the code is compiled
# for IEEE semantics: the raytracer divides by the zero components of a ray
# direction, as other processors allow
ifeq ($(shell uname -m),alpha)
LEGACY_CXXFLAGS += -mieee
endif
# IEEE 754 floating point everywhere, as the CMakeLists of the port and of
# cpp: no fast-math (no reassociation, no finite-math or reciprocal
# shortcuts) and no fused multiply-add contraction, so results do not depend
# on how the compiler rewrites an expression. Only for gcc 4.6 and later,
# which know -ffp-contract (gcc 2.7.2 and 4.1 do not; they never enable
# fast-math by default, and their i386 and Alpha targets have no fused
# multiply-add)
GXX_MAJOR := $(firstword $(subst ., ,$(GXX_VERSION)))
GXX_MINOR := $(word 2,$(subst ., ,$(GXX_VERSION)))
ifeq ($(shell [ "$(GXX_MAJOR)" -gt 4 ] 2>/dev/null || { [ "$(GXX_MAJOR)" -eq 4 ] && [ "0$(GXX_MINOR)" -ge 6 ]; } 2>/dev/null && echo yes),yes)
LEGACY_CXXFLAGS += -fno-fast-math -ffp-contract=off
endif

# Optional features of the base library, with the libraries they need
DEFINES =
SYSTEM_LIBS =
ifdef WITH_JPEG
DEFINES += -DVITRAL_WITH_JPEG
SYSTEM_LIBS += -ljpeg
endif
ifdef WITH_PNG
DEFINES += -DVITRAL_WITH_PNG
SYSTEM_LIBS += -lpng -lz
endif
# gzip-compressed files (GzipPersistenceElement)
ifdef WITH_ZLIB
DEFINES += -DVITRAL_WITH_ZLIB
ifndef WITH_PNG
SYSTEM_LIBS += -lz
endif
endif
ifdef WITH_FREETYPE
DEFINES += -DVITRAL_WITH_FREETYPE -I/usr/include/freetype2
SYSTEM_LIBS += -lfreetype
endif
# The same thread configuration for the libraries and the programs, as the
# layout of the classes that hold mutexes depends on it
ifdef WITH_POSIX_THREADS
DEFINES += -DVITRAL_WITH_POSIX_THREADS
SYSTEM_LIBS += -lpthread
else
# Single threaded replacement of pthreads (see java/lang/PosixThreads.h)
DEFINES += -DVITRAL_WITHOUT_PTHREADS
endif
SYSTEM_LIBS += -lm

BASE_INCLUDES = -I$(VITRAL_DIR)/base/src -I$(VITRAL_DIR)/base/src/main
# The archives of the base library (see base/Makefile), as prerequisites,
# and as linked: a group, as they refer to each other
BASE_LIBRARY = $(VITRAL_DIR)/base/build/libvitral_base.a \
    $(VITRAL_DIR)/base/build/libvitral_base_geometry.a \
    $(VITRAL_DIR)/base/build/libvitral_base_geometricProcessing.a \
    $(VITRAL_DIR)/base/build/libvitral_base_io.a \
    $(VITRAL_DIR)/base/build/libvitral_base_render.a
BASE_LINK = -Wl,--start-group $(BASE_LIBRARY) -Wl,--end-group
# macOS: its ld has no --start-group, but it resolves the mutual references
# of the archives by itself. Its SDK marks sprintf and OpenGL/GLUT as
# deprecated, and the port keeps them (Turbo C++ 3.0 has no snprintf)
ifeq ($(shell uname -s),Darwin)
BASE_LINK = $(BASE_LIBRARY)
WARNINGS += -Wno-deprecated-declarations
endif
# clang: its -Wall warns on overloaded virtual functions only partially
# overridden, as the Java style overload sets of the port do on purpose
# (Turbo C++ 3.0 has no using declarations to bring the base overloads back),
# and on string literals given as the String (char*) arguments of Xt
ifneq ($(shell $(CXX) --version 2>&1 | grep -i clang),)
WARNINGS += -Wno-overloaded-virtual -Wno-writable-strings
endif
# Tru64 UNIX (OSF1): its ld has no --start-group, so the archives are listed
# repeatedly to resolve their mutual references, and nanosleep is in librt.
# /usr/local/lib goes first: /usr/shlib/libjpeg.so is the private one of Java.
# The libraries of /usr/local/lib were built with the system cc, whose code
# calls the _Ots* routines of libots without listing it: g++ links it here
ifeq ($(shell uname -s),OSF1)
BASE_LINK = -L/usr/local/lib $(BASE_LIBRARY) $(BASE_LIBRARY) $(BASE_LIBRARY)
SYSTEM_LIBS += -lrt -lots
# Its X11 and Motif are in the system folders (/usr/include, /usr/lib)
ifndef X11_DIR
X11_DIR = /usr
endif
endif

# IRIX (uname IRIX64 or IRIX): gcc or the MIPSpro compiler (CXX=CC), for the
# n32 or the 64 ABI (IRIX_ABI). Its ld has no --start-group either, and has
# no ranlib (ar writes the symbol table). The libraries of each ABI are in
# /usr/lib32 (n32) or /usr/lib64 (/usr/lib holds the ones of the old o32 ABI)
ifneq ($(filter IRIX IRIX64,$(shell uname -s)),)
ifndef IRIX_ABI
IRIX_ABI = n32
endif
ifeq ($(IRIX_ABI),64)
IRIX_LIBDIR = /usr/lib64
else
IRIX_LIBDIR = /usr/lib32
endif
ifneq ($(shell $(CXX) -version 2>&1 | grep MIPSpro),)
# MIPSpro: -n32 or -64. Templates are instantiated in each object that uses
# them (-ptused, weak symbols), so that plain ar archives hold them (the
# default prelinker instantiation needs CC -ar). The C library stays in the
# global namespace, as the port uses it (in its default namespace std mode,
# the IRIX 6.5.30 headers fail when <math.h> comes before <stdio.h>, or
# <stdio.h> before <stdarg.h>). Its default warnings replace -Wall, which it
# does not know, but for two that gcc -Wall does not give either: 1682 (an
# overloaded virtual function only partially overridden, as the Java style
# overload sets of the port do on purpose; Turbo C++ 3.0 has no using
# declarations to bring the base overloads back) and 1552 (a variable set but
# never used: MIPSpro ignores the "(void)variable;" that tells gcc a value is
# computed only for parity with Java)
IRIX_ABI_FLAGS = -$(IRIX_ABI)
WARNINGS = -woff 1682,1552
LEGACY_CXXFLAGS += -ptused -LANG:libc_in_namespace_std=off
else
IRIX_ABI_FLAGS = -mabi=$(IRIX_ABI)
endif
LEGACY_CXXFLAGS += $(IRIX_ABI_FLAGS)
LEGACY_LDFLAGS += $(IRIX_ABI_FLAGS)
RANLIB = true
BASE_LINK = $(BASE_LIBRARY) $(BASE_LIBRARY) $(BASE_LIBRARY)
SYSTEM_LIBS += -L$(IRIX_LIBDIR)
# X11, Motif and OpenGL are in /usr/include and in the folder of the ABI
ifndef X11_DIR
X11_DIR = /usr
endif
ifndef X11_LIBDIR
X11_LIBDIR = $(IRIX_LIBDIR)
endif
# Its Motif 1.2.4 XmStrDefs.h declares the SGI keypad strings with _XmConst
# outside the XMSTRINGDEFINES conditional, while only the other branch
# defines it: it is given empty here, as that branch does
X11_PLATFORM_DEFINES = -D_XmConst=
endif

# X11 (the Xt layer, its Athena widget set and the scene editor). The `String`
# type of Xt is renamed `XtString` around its headers (see XtIntrinsics.h).
# X11_LIBDIR is the folder of its libraries, $(X11_DIR)/lib by default
ifndef X11_DIR
X11_DIR = /usr/X11R6
endif
ifndef X11_LIBDIR
X11_LIBDIR = $(X11_DIR)/lib
endif
X11_INCLUDES = -I$(X11_DIR)/include
X11_DEFINES = -DXTSTRINGDEFINES -DXMSTRINGDEFINES
X11_DEFINES += $(X11_PLATFORM_DEFINES)
X11_LIBS = -L$(X11_LIBDIR) -lXt -lXext -lX11
# Xlib with its own locale implementation (X_LOCALE, i.e. XFree86 3.2 over
# libc 5): the GUI selects its locale with _Xsetlocale (see XtTextEncoding)
ifneq ($(shell grep -l _Xsetlocale $(X11_LIBDIR)/libX11.so 2>/dev/null),)
X11_DEFINES += -DVITRAL_X_LOCALE
endif

# OpenGL and GLU: Mesa up to 3.0 names its libraries MesaGL and MesaGLU
# (shared, or static as the osf1 target of Mesa 3.0 builds them)
ifneq ($(GL_DIR),)
GL_INCLUDES = -I$(GL_DIR)/include
GL_LDFLAGS = -L$(GL_DIR)/lib
else
GL_INCLUDES =
GL_LDFLAGS =
endif
ifneq ($(wildcard $(GL_DIR)/lib/libMesaGL.so /usr/lib/libMesaGL.so \
    /usr/local/lib/libMesaGL.so $(X11_LIBDIR)/libMesaGL.so \
    $(GL_DIR)/lib/libMesaGL.a),)
GL_LIBS = $(GL_LDFLAGS) -lMesaGLU -lMesaGL
else
GL_LIBS = $(GL_LDFLAGS) -lGLU -lGL
endif

# GLUT (OpenGL1Examples and _APITests); the GLUT of Mesa 3.0 does not name
# the X libraries it needs
GLUT_LIBS = $(GL_LDFLAGS) -lglut -L$(X11_LIBDIR) -lXmu -lXi -lXext -lX11

# Mesa offscreen rendering (OSMesa, for _OpenGL1PbufferExample): part of
# libMesaGL up to Mesa 3.0, libOSMesa in later versions. OSMESA_LIBS is
# empty when it is missing.
OSMESA_LIBS =
ifneq ($(wildcard $(GL_DIR)/include/GL/osmesa.h /usr/include/GL/osmesa.h \
    /usr/local/include/GL/osmesa.h),)
ifneq ($(shell grep -l OSMesaCreateContext $(GL_DIR)/lib/libMesaGL.so \
    /usr/local/lib/libMesaGL.so /usr/lib/libMesaGL.so 2>/dev/null),)
OSMESA_LIBS = $(GL_LIBS) -L$(X11_LIBDIR) -lXext -lX11
endif
ifneq ($(wildcard $(GL_DIR)/lib/libOSMesa.so /usr/lib/libOSMesa.so \
    /usr/local/lib/libOSMesa.so /usr/lib/*/libOSMesa.so),)
OSMESA_LIBS = $(GL_LDFLAGS) -lOSMesa
endif
endif
