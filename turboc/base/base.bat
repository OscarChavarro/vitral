@echo off
if not exist BUILD\NUL md BUILD
if not exist BUILDTC\NUL md BUILDTC

echo [1/885] Compiling SRC\MAIN\V\T\COMMON\VSDK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VSDK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\VSDK.CPP >> TC.RSP
if exist BUILDTC\VSDK.OBJ del BUILDTC\VSDK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VSDK.OBJ goto error

echo [2/885] Compiling SRC\MAIN\V\T\COMMON\CPP98SUP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CPP98SUP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CPP98SUP.CPP >> TC.RSP
if exist BUILDTC\CPP98SUP.OBJ del BUILDTC\CPP98SUP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CPP98SUP.OBJ goto error

echo [3/885] Compiling SRC\MAIN\V\T\COMMON\SYSTPROP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SYSTPROP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\SYSTPROP.CPP >> TC.RSP
if exist BUILDTC\SYSTPROP.OBJ del BUILDTC\SYSTPROP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SYSTPROP.OBJ goto error

echo [4/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLDIAGNO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLDIAGNO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CLDIAGNO.CPP >> TC.RSP
if exist BUILDTC\CLDIAGNO.OBJ del BUILDTC\CLDIAGNO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLDIAGNO.OBJ goto error

echo [5/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLVALPAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLVALPAR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CLVALPAR.CPP >> TC.RSP
if exist BUILDTC\CLVALPAR.OBJ del BUILDTC\CLVALPAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLVALPAR.OBJ goto error

echo [6/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLOPTION.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLOPTION.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CLOPTION.CPP >> TC.RSP
if exist BUILDTC\CLOPTION.OBJ del BUILDTC\CLOPTION.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLOPTION.OBJ goto error

echo [7/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\FLAGOPT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FLAGOPT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\FLAGOPT.CPP >> TC.RSP
if exist BUILDTC\FLAGOPT.OBJ del BUILDTC\FLAGOPT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FLAGOPT.OBJ goto error

echo [8/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\INTEGEOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INTEGEOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\INTEGEOP.CPP >> TC.RSP
if exist BUILDTC\INTEGEOP.OBJ del BUILDTC\INTEGEOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INTEGEOP.OBJ goto error

echo [9/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\LONGOPT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LONGOPT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\LONGOPT.CPP >> TC.RSP
if exist BUILDTC\LONGOPT.OBJ del BUILDTC\LONGOPT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LONGOPT.OBJ goto error

echo [10/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\DOUBLEOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOUBLEOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\DOUBLEOP.CPP >> TC.RSP
if exist BUILDTC\DOUBLEOP.OBJ del BUILDTC\DOUBLEOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOUBLEOP.OBJ goto error

echo [11/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\STRINGOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STRINGOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\STRINGOP.CPP >> TC.RSP
if exist BUILDTC\STRINGOP.OBJ del BUILDTC\STRINGOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STRINGOP.OBJ goto error

echo [12/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\FILLISOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILLISOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\FILLISOP.CPP >> TC.RSP
if exist BUILDTC\FILLISOP.OBJ del BUILDTC\FILLISOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILLISOP.OBJ goto error

echo [13/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\FILEOPT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILEOPT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\FILEOPT.CPP >> TC.RSP
if exist BUILDTC\FILEOPT.OBJ del BUILDTC\FILEOPT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILEOPT.OBJ goto error

echo [14/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CHOICEOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CHOICEOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CHOICEOP.CPP >> TC.RSP
if exist BUILDTC\CHOICEOP.OBJ del BUILDTC\CHOICEOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CHOICEOP.OBJ goto error

echo [15/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CHOLISOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CHOLISOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CHOLISOP.CPP >> TC.RSP
if exist BUILDTC\CHOLISOP.OBJ del BUILDTC\CHOLISOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CHOLISOP.OBJ goto error

echo [16/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLCHOTAB.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLCHOTAB.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CLCHOTAB.CPP >> TC.RSP
if exist BUILDTC\CLCHOTAB.OBJ del BUILDTC\CLCHOTAB.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLCHOTAB.OBJ goto error

echo [17/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\VEC2DDOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VEC2DDOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\VEC2DDOP.CPP >> TC.RSP
if exist BUILDTC\VEC2DDOP.OBJ del BUILDTC\VEC2DDOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VEC2DDOP.OBJ goto error

echo [18/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\VEC3DDOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VEC3DDOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\VEC3DDOP.CPP >> TC.RSP
if exist BUILDTC\VEC3DDOP.OBJ del BUILDTC\VEC3DDOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VEC3DDOP.OBJ goto error

echo [19/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\COLRGBOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COLRGBOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\COLRGBOP.CPP >> TC.RSP
if exist BUILDTC\COLRGBOP.OBJ del BUILDTC\COLRGBOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COLRGBOP.OBJ goto error

echo [20/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLOPTGRP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLOPTGRP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CLOPTGRP.CPP >> TC.RSP
if exist BUILDTC\CLOPTGRP.OBJ del BUILDTC\CLOPTGRP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLOPTGRP.OBJ goto error

echo [21/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLPARRES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLPARRES.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CLPARRES.CPP >> TC.RSP
if exist BUILDTC\CLPARRES.OBJ del BUILDTC\CLPARRES.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLPARRES.OBJ goto error

echo [22/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLSTDOPT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLSTDOPT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CLSTDOPT.CPP >> TC.RSP
if exist BUILDTC\CLSTDOPT.OBJ del BUILDTC\CLSTDOPT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLSTDOPT.OBJ goto error

echo [23/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLPARSER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLPARSER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CLPARSER.CPP >> TC.RSP
if exist BUILDTC\CLPARSER.OBJ del BUILDTC\CLPARSER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLPARSER.OBJ goto error

echo [24/885] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLHELPFO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLHELPFO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\CMDLNOPT\CLHELPFO.CPP >> TC.RSP
if exist BUILDTC\CLHELPFO.OBJ del BUILDTC\CLHELPFO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLHELPFO.OBJ goto error

echo [25/885] Compiling SRC\MAIN\V\T\GUI\WINGEOM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WINGEOM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WINGEOM.CPP >> TC.RSP
if exist BUILDTC\WINGEOM.OBJ del BUILDTC\WINGEOM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WINGEOM.OBJ goto error

echo [26/885] Compiling SRC\MAIN\V\T\GUI\WINGEOOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WINGEOOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WINGEOOP.CPP >> TC.RSP
if exist BUILDTC\WINGEOOP.OBJ del BUILDTC\WINGEOOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WINGEOOP.OBJ goto error

echo [27/885] Compiling SRC\MAIN\V\T\GUI\WINSYSOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WINSYSOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WINSYSOP.CPP >> TC.RSP
if exist BUILDTC\WINSYSOP.OBJ del BUILDTC\WINSYSOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WINSYSOP.OBJ goto error

echo [28/885] Compiling SRC\MAIN\V\T\COMMON\ENTITY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ENTITY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\ENTITY.CPP >> TC.RSP
if exist BUILDTC\ENTITY.OBJ del BUILDTC\ENTITY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ENTITY.OBJ goto error

echo [29/885] Compiling SRC\MAIN\V\T\COMMON\ENTCONAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ENTCONAC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\ENTCONAC.CPP >> TC.RSP
if exist BUILDTC\ENTCONAC.OBJ del BUILDTC\ENTCONAC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ENTCONAC.OBJ goto error

echo [30/885] Compiling SRC\MAIN\V\T\GUI\EDITOR\CONTSPEC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CONTSPEC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\EDITOR\CONTSPEC.CPP >> TC.RSP
if exist BUILDTC\CONTSPEC.OBJ del BUILDTC\CONTSPEC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CONTSPEC.OBJ goto error

echo [31/885] Compiling SRC\MAIN\V\T\GUI\EDITOR\GENEEDIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GENEEDIT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\EDITOR\GENEEDIT.CPP >> TC.RSP
if exist BUILDTC\GENEEDIT.OBJ del BUILDTC\GENEEDIT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GENEEDIT.OBJ goto error

echo [32/885] Compiling SRC\MAIN\V\T\COMMON\LOGGING\LOGFILE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LOGFILE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\LOGGING\LOGFILE.CPP >> TC.RSP
if exist BUILDTC\LOGFILE.OBJ del BUILDTC\LOGFILE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LOGFILE.OBJ goto error

echo [33/885] Compiling SRC\MAIN\V\T\COMMON\LOGGING\LOGGER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LOGGER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\LOGGING\LOGGER.CPP >> TC.RSP
if exist BUILDTC\LOGGER.OBJ del BUILDTC\LOGGER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LOGGER.OBJ goto error

echo [34/885] Compiling SRC\MAIN\V\T\COMMON\STATISTI\RAYTSTAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYTSTAT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\STATISTI\RAYTSTAT.CPP >> TC.RSP
if exist BUILDTC\RAYTSTAT.OBJ del BUILDTC\RAYTSTAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYTSTAT.OBJ goto error

echo [35/885] Compiling SRC\MAIN\V\T\COMMON\STATISTI\RAYTCNTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYTCNTR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\STATISTI\RAYTCNTR.CPP >> TC.RSP
if exist BUILDTC\RAYTCNTR.OBJ del BUILDTC\RAYTCNTR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYTCNTR.OBJ goto error

echo [36/885] Compiling SRC\MAIN\V\T\COMMON\STATISTI\RENRAYST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RENRAYST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\STATISTI\RENRAYST.CPP >> TC.RSP
if exist BUILDTC\RENRAYST.OBJ del BUILDTC\RENRAYST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RENRAYST.OBJ goto error

echo [37/885] Compiling SRC\MAIN\V\T\COMMON\MEMOMANA\ARRAALLO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ARRAALLO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\MEMOMANA\ARRAALLO.CPP >> TC.RSP
if exist BUILDTC\ARRAALLO.OBJ del BUILDTC\ARRAALLO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ARRAALLO.OBJ goto error

echo [38/885] Compiling SRC\MAIN\V\T\COMMON\MEMOMANA\HEAPARAL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HEAPARAL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\MEMOMANA\HEAPARAL.CPP >> TC.RSP
if exist BUILDTC\HEAPARAL.OBJ del BUILDTC\HEAPARAL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HEAPARAL.OBJ goto error

echo [39/885] Compiling SRC\MAIN\V\T\COMMON\STATISTI\SOLTEXST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOLTEXST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\STATISTI\SOLTEXST.CPP >> TC.RSP
if exist BUILDTC\SOLTEXST.OBJ del BUILDTC\SOLTEXST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOLTEXST.OBJ goto error

echo [40/885] Compiling SRC\MAIN\V\T\COMMON\STATISTI\GEOMSTAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GEOMSTAT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\STATISTI\GEOMSTAT.CPP >> TC.RSP
if exist BUILDTC\GEOMSTAT.OBJ del BUILDTC\GEOMSTAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GEOMSTAT.OBJ goto error

echo [41/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\COLORRGB.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COLORRGB.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\COLORRGB.CPP >> TC.RSP
if exist BUILDTC\COLORRGB.OBJ del BUILDTC\COLORRGB.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COLORRGB.OBJ goto error

echo [42/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\CIE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CIE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\CIE.CPP >> TC.RSP
if exist BUILDTC\CIE.OBJ del BUILDTC\CIE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CIE.OBJ goto error

echo [43/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\PASTCOLO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PASTCOLO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\PASTCOLO.CPP >> TC.RSP
if exist BUILDTC\PASTCOLO.OBJ del BUILDTC\PASTCOLO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PASTCOLO.OBJ goto error

echo [44/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\TONEMAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TONEMAP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\TONEMAP.CPP >> TC.RSP
if exist BUILDTC\TONEMAP.OBJ del BUILDTC\TONEMAP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TONEMAP.OBJ goto error

echo [45/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\TMCONTXT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TMCONTXT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\TMCONTXT.CPP >> TC.RSP
if exist BUILDTC\TMCONTXT.OBJ del BUILDTC\TMCONTXT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TMCONTXT.OBJ goto error

echo [46/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\WARDTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WARDTM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\WARDTM.CPP >> TC.RSP
if exist BUILDTC\WARDTM.OBJ del BUILDTC\WARDTM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WARDTM.OBJ goto error

echo [47/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\TUMRUSTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TUMRUSTM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\TUMRUSTM.CPP >> TC.RSP
if exist BUILDTC\TUMRUSTM.OBJ del BUILDTC\TUMRUSTM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TUMRUSTM.OBJ goto error

echo [48/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\RTUMRUTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RTUMRUTM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\RTUMRUTM.CPP >> TC.RSP
if exist BUILDTC\RTUMRUTM.OBJ del BUILDTC\RTUMRUTM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RTUMRUTM.OBJ goto error

echo [49/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\FERWERTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FERWERTM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\FERWERTM.CPP >> TC.RSP
if exist BUILDTC\FERWERTM.OBJ del BUILDTC\FERWERTM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FERWERTM.OBJ goto error

echo [50/885] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\LIGHTNTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LIGHTNTM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\LIGHTNTM.CPP >> TC.RSP
if exist BUILDTC\LIGHTNTM.OBJ del BUILDTC\LIGHTNTM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LIGHTNTM.OBJ goto error

echo [51/885] Compiling SRC\MAIN\V\T\COMMON\LINEALGE\COMPLEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COMPLEX.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\LINEALGE\COMPLEX.CPP >> TC.RSP
if exist BUILDTC\COMPLEX.OBJ del BUILDTC\COMPLEX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COMPLEX.OBJ goto error

echo [52/885] Compiling SRC\MAIN\V\T\COMMON\LINEALGE\MATRINXM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MATRINXM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\LINEALGE\MATRINXM.CPP >> TC.RSP
if exist BUILDTC\MATRINXM.OBJ del BUILDTC\MATRINXM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MATRINXM.OBJ goto error

echo [53/885] Compiling SRC\MAIN\V\T\COMMON\LINEALGE\MATR4X4D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MATR4X4D.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\LINEALGE\MATR4X4D.CPP >> TC.RSP
if exist BUILDTC\MATR4X4D.OBJ del BUILDTC\MATR4X4D.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MATR4X4D.OBJ goto error

echo [54/885] Compiling SRC\MAIN\V\T\COMMON\LINEALGE\MATR4X4F.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MATR4X4F.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\LINEALGE\MATR4X4F.CPP >> TC.RSP
if exist BUILDTC\MATR4X4F.OBJ del BUILDTC\MATR4X4F.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MATR4X4F.OBJ goto error

echo [55/885] Compiling SRC\MAIN\V\T\COMMON\LINEALGE\ALGEPRIM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ALGEPRIM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\LINEALGE\ALGEPRIM.CPP >> TC.RSP
if exist BUILDTC\ALGEPRIM.OBJ del BUILDTC\ALGEPRIM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ALGEPRIM.OBJ goto error

echo [56/885] Compiling SRC\MAIN\V\T\COMMON\LINEALGE\COORSYST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COORSYST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\LINEALGE\COORSYST.CPP >> TC.RSP
if exist BUILDTC\COORSYST.OBJ del BUILDTC\COORSYST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COORSYST.OBJ goto error

echo [57/885] Compiling SRC\MAIN\V\T\COMMON\LINEALGE\PROCESSI\LINALGEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LINALGEN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\LINEALGE\PROCESSI\LINALGEN.CPP >> TC.RSP
if exist BUILDTC\LINALGEN.OBJ del BUILDTC\LINALGEN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LINALGEN.OBJ goto error

echo [58/885] Compiling SRC\MAIN\V\T\PROCESSI\COMPGEOM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COMPGEOM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PROCESSI\COMPGEOM.CPP >> TC.RSP
if exist BUILDTC\COMPGEOM.OBJ del BUILDTC\COMPGEOM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COMPGEOM.OBJ goto error

echo [59/885] Compiling SRC\MAIN\V\T\NUMEANAL\CUBARULE\CUBARULE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CUBARULE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\CUBARULE\CUBARULE.CPP >> TC.RSP
if exist BUILDTC\CUBARULE.OBJ del BUILDTC\CUBARULE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CUBARULE.OBJ goto error

echo [60/885] Compiling SRC\MAIN\V\T\NUMEANAL\CUBARULE\BOXCUBRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BOXCUBRU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\CUBARULE\BOXCUBRU.CPP >> TC.RSP
if exist BUILDTC\BOXCUBRU.OBJ del BUILDTC\BOXCUBRU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BOXCUBRU.OBJ goto error

echo [61/885] Compiling SRC\MAIN\V\T\NUMEANAL\CUBARULE\QUACUBRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\QUACUBRU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\CUBARULE\QUACUBRU.CPP >> TC.RSP
if exist BUILDTC\QUACUBRU.OBJ del BUILDTC\QUACUBRU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUACUBRU.OBJ goto error

echo [62/885] Compiling SRC\MAIN\V\T\NUMEANAL\CUBARULE\TRICUBRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRICUBRU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\CUBARULE\TRICUBRU.CPP >> TC.RSP
if exist BUILDTC\TRICUBRU.OBJ del BUILDTC\TRICUBRU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRICUBRU.OBJ goto error

echo [63/885] Compiling SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\FAURE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FAURE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\FAURE.CPP >> TC.RSP
if exist BUILDTC\FAURE.OBJ del BUILDTC\FAURE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FAURE.OBJ goto error

echo [64/885] Compiling SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\HALTON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HALTON.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\HALTON.CPP >> TC.RSP
if exist BUILDTC\HALTON.OBJ del BUILDTC\HALTON.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HALTON.OBJ goto error

echo [65/885] Compiling SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\NIEDER31.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NIEDER31.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\NIEDER31.CPP >> TC.RSP
if exist BUILDTC\NIEDER31.OBJ del BUILDTC\NIEDER31.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NIEDER31.OBJ goto error

echo [66/885] Compiling SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\SCRAHALT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCRAHALT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\SCRAHALT.CPP >> TC.RSP
if exist BUILDTC\SCRAHALT.OBJ del BUILDTC\SCRAHALT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCRAHALT.OBJ goto error

echo [67/885] Compiling SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\SOBOL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOBOL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\LOWDISEQ\SOBOL.CPP >> TC.RSP
if exist BUILDTC\SOBOL.OBJ del BUILDTC\SOBOL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOBOL.OBJ goto error

echo [68/885] Compiling SRC\MAIN\V\T\NUMEANAL\MONTCARL\STRSAM2D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STRSAM2D.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\MONTCARL\STRSAM2D.CPP >> TC.RSP
if exist BUILDTC\STRSAM2D.OBJ del BUILDTC\STRSAM2D.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STRSAM2D.OBJ goto error

echo [69/885] Compiling SRC\MAIN\V\T\NUMEANAL\PSRANUGE\RAND48.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAND48.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\PSRANUGE\RAND48.CPP >> TC.RSP
if exist BUILDTC\RAND48.OBJ del BUILDTC\RAND48.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAND48.OBJ goto error

echo [70/885] Compiling SRC\MAIN\V\T\NUMEANAL\PSRANUGE\SPMI64SE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SPMI64SE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\PSRANUGE\SPMI64SE.CPP >> TC.RSP
if exist BUILDTC\SPMI64SE.OBJ del BUILDTC\SPMI64SE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SPMI64SE.OBJ goto error

echo [71/885] Compiling SRC\MAIN\V\T\NUMEANAL\LOOUPTAB\LOUPTAC1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LOUPTAC1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\LOOUPTAB\LOUPTAC1.CPP >> TC.RSP
if exist BUILDTC\LOUPTAC1.OBJ del BUILDTC\LOUPTAC1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LOUPTAC1.OBJ goto error

echo [72/885] Compiling SRC\MAIN\V\T\NUMEANAL\LOOUPTAB\LOUPTASI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LOUPTASI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\LOOUPTAB\LOUPTASI.CPP >> TC.RSP
if exist BUILDTC\LOUPTASI.OBJ del BUILDTC\LOUPTASI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LOUPTASI.OBJ goto error

echo [73/885] Compiling SRC\MAIN\V\T\NUMEANAL\POLYNOMI\POLYSOLV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLYSOLV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\POLYNOMI\POLYSOLV.CPP >> TC.RSP
if exist BUILDTC\POLYSOLV.OBJ del BUILDTC\POLYSOLV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLYSOLV.OBJ goto error

echo [74/885] Compiling SRC\MAIN\V\T\NUMEANAL\POLYNOMI\CUBISOLV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CUBISOLV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\POLYNOMI\CUBISOLV.CPP >> TC.RSP
if exist BUILDTC\CUBISOLV.OBJ del BUILDTC\CUBISOLV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CUBISOLV.OBJ goto error

echo [75/885] Compiling SRC\MAIN\V\T\NUMEANAL\POLYNOMI\QUADSOLV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\QUADSOLV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\POLYNOMI\QUADSOLV.CPP >> TC.RSP
if exist BUILDTC\QUADSOLV.OBJ del BUILDTC\QUADSOLV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUADSOLV.OBJ goto error

echo [76/885] Compiling SRC\MAIN\V\T\NUMEANAL\POLYNOMI\QUARSOLV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\QUARSOLV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\POLYNOMI\QUARSOLV.CPP >> TC.RSP
if exist BUILDTC\QUARSOLV.OBJ del BUILDTC\QUARSOLV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUARSOLV.OBJ goto error

echo [77/885] Compiling SRC\MAIN\JACKSON\DATABIND\JSONNODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\JSONNODE.OBJ >> TC.RSP
echo SRC\MAIN\JACKSON\DATABIND\JSONNODE.CPP >> TC.RSP
if exist BUILDTC\JSONNODE.OBJ del BUILDTC\JSONNODE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\JSONNODE.OBJ goto error

echo [78/885] Compiling SRC\MAIN\JACKSON\DATABIND\OBJEMAPP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OBJEMAPP.OBJ >> TC.RSP
echo SRC\MAIN\JACKSON\DATABIND\OBJEMAPP.CPP >> TC.RSP
if exist BUILDTC\OBJEMAPP.OBJ del BUILDTC\OBJEMAPP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OBJEMAPP.OBJ goto error

echo [79/885] Compiling SRC\MAIN\JAVA\LANG\OBJECT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OBJECT.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\OBJECT.CPP >> TC.RSP
if exist BUILDTC\OBJECT.OBJ del BUILDTC\OBJECT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OBJECT.OBJ goto error

echo [80/885] Compiling SRC\MAIN\JAVA\LANG\MATH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MATH.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\MATH.CPP >> TC.RSP
if exist BUILDTC\MATH.OBJ del BUILDTC\MATH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MATH.OBJ goto error

echo [81/885] Compiling SRC\MAIN\JAVA\LANG\INTECONS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INTECONS.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\INTECONS.CPP >> TC.RSP
if exist BUILDTC\INTECONS.OBJ del BUILDTC\INTECONS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INTECONS.OBJ goto error

echo [82/885] Compiling SRC\MAIN\JAVA\LANG\STRING.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STRING.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\STRING.CPP >> TC.RSP
if exist BUILDTC\STRING.OBJ del BUILDTC\STRING.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STRING.OBJ goto error

echo [83/885] Compiling SRC\MAIN\JAVA\LANG\SYSTEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SYSTEM.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\SYSTEM.CPP >> TC.RSP
if exist BUILDTC\SYSTEM.OBJ del BUILDTC\SYSTEM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SYSTEM.OBJ goto error

echo [84/885] Compiling SRC\MAIN\JAVA\LANG\CHARACTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CHARACTE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\CHARACTE.CPP >> TC.RSP
if exist BUILDTC\CHARACTE.OBJ del BUILDTC\CHARACTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CHARACTE.OBJ goto error

echo [85/885] Compiling SRC\MAIN\JAVA\LANG\FLOAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FLOAT.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\FLOAT.CPP >> TC.RSP
if exist BUILDTC\FLOAT.OBJ del BUILDTC\FLOAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FLOAT.OBJ goto error

echo [86/885] Compiling SRC\MAIN\JAVA\LANG\DOUBLE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOUBLE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\DOUBLE.CPP >> TC.RSP
if exist BUILDTC\DOUBLE.OBJ del BUILDTC\DOUBLE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOUBLE.OBJ goto error

echo [87/885] Compiling SRC\MAIN\JAVA\LANG\STRIBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STRIBUIL.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\STRIBUIL.CPP >> TC.RSP
if exist BUILDTC\STRIBUIL.OBJ del BUILDTC\STRIBUIL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STRIBUIL.OBJ goto error

echo [88/885] Compiling SRC\MAIN\JAVA\LANG\PROCBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PROCBUIL.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\PROCBUIL.CPP >> TC.RSP
if exist BUILDTC\PROCBUIL.OBJ del BUILDTC\PROCBUIL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PROCBUIL.OBJ goto error

echo [89/885] Compiling SRC\MAIN\JAVA\LANG\THREAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\THREAD.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\THREAD.CPP >> TC.RSP
if exist BUILDTC\THREAD.OBJ del BUILDTC\THREAD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\THREAD.OBJ goto error

echo [90/885] Compiling SRC\MAIN\JAVA\IO\INPUSTRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INPUSTRE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\INPUSTRE.CPP >> TC.RSP
if exist BUILDTC\INPUSTRE.OBJ del BUILDTC\INPUSTRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INPUSTRE.OBJ goto error

echo [91/885] Compiling SRC\MAIN\JAVA\IO\OUTPSTRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OUTPSTRE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\OUTPSTRE.CPP >> TC.RSP
if exist BUILDTC\OUTPSTRE.OBJ del BUILDTC\OUTPSTRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OUTPSTRE.OBJ goto error

echo [92/885] Compiling SRC\MAIN\JAVA\IO\FILE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\FILE.CPP >> TC.RSP
if exist BUILDTC\FILE.OBJ del BUILDTC\FILE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILE.OBJ goto error

echo [93/885] Compiling SRC\MAIN\JAVA\IO\FILINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILINPST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\FILINPST.CPP >> TC.RSP
if exist BUILDTC\FILINPST.OBJ del BUILDTC\FILINPST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILINPST.OBJ goto error

echo [94/885] Compiling SRC\MAIN\JAVA\IO\FILOUTST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILOUTST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\FILOUTST.CPP >> TC.RSP
if exist BUILDTC\FILOUTST.OBJ del BUILDTC\FILOUTST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILOUTST.OBJ goto error

echo [95/885] Compiling SRC\MAIN\JAVA\IO\RANACCFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RANACCFI.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\RANACCFI.CPP >> TC.RSP
if exist BUILDTC\RANACCFI.OBJ del BUILDTC\RANACCFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RANACCFI.OBJ goto error

echo [96/885] Compiling SRC\MAIN\JAVA\IO\BYARINST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BYARINST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\BYARINST.CPP >> TC.RSP
if exist BUILDTC\BYARINST.OBJ del BUILDTC\BYARINST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BYARINST.OBJ goto error

echo [97/885] Compiling SRC\MAIN\JAVA\IO\BYAROUST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BYAROUST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\BYAROUST.CPP >> TC.RSP
if exist BUILDTC\BYAROUST.OBJ del BUILDTC\BYAROUST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BYAROUST.OBJ goto error

echo [98/885] Compiling SRC\MAIN\JAVA\IO\BUFINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BUFINPST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\BUFINPST.CPP >> TC.RSP
if exist BUILDTC\BUFINPST.OBJ del BUILDTC\BUFINPST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BUFINPST.OBJ goto error

echo [99/885] Compiling SRC\MAIN\JAVA\IO\BUFOUTST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BUFOUTST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\BUFOUTST.CPP >> TC.RSP
if exist BUILDTC\BUFOUTST.OBJ del BUILDTC\BUFOUTST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BUFOUTST.OBJ goto error

echo [100/885] Compiling SRC\MAIN\JAVA\IO\PRINSTRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRINSTRE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\PRINSTRE.CPP >> TC.RSP
if exist BUILDTC\PRINSTRE.OBJ del BUILDTC\PRINSTRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRINSTRE.OBJ goto error

echo [101/885] Compiling SRC\MAIN\JAVA\IO\BUFFREAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BUFFREAD.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\BUFFREAD.CPP >> TC.RSP
if exist BUILDTC\BUFFREAD.OBJ del BUILDTC\BUFFREAD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BUFFREAD.OBJ goto error

echo [102/885] Compiling SRC\MAIN\JAVA\IO\PRINWRIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRINWRIT.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\PRINWRIT.CPP >> TC.RSP
if exist BUILDTC\PRINWRIT.OBJ del BUILDTC\PRINWRIT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRINWRIT.OBJ goto error

echo [103/885] Compiling SRC\MAIN\JAVA\IO\READER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\READER.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\READER.CPP >> TC.RSP
if exist BUILDTC\READER.OBJ del BUILDTC\READER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\READER.OBJ goto error

echo [104/885] Compiling SRC\MAIN\JAVA\IO\INPSTRRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INPSTRRE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\INPSTRRE.CPP >> TC.RSP
if exist BUILDTC\INPSTRRE.OBJ del BUILDTC\INPSTRRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INPSTRRE.OBJ goto error

echo [105/885] Compiling SRC\MAIN\JAVA\IO\FILEREAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILEREAD.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\FILEREAD.CPP >> TC.RSP
if exist BUILDTC\FILEREAD.OBJ del BUILDTC\FILEREAD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILEREAD.OBJ goto error

echo [106/885] Compiling SRC\MAIN\JAVA\IO\STRETOKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STRETOKE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\STRETOKE.CPP >> TC.RSP
if exist BUILDTC\STRETOKE.OBJ del BUILDTC\STRETOKE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STRETOKE.OBJ goto error

echo [107/885] Compiling SRC\MAIN\JAVA\NIO\FILE\FILES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILES.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NIO\FILE\FILES.CPP >> TC.RSP
if exist BUILDTC\FILES.OBJ del BUILDTC\FILES.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILES.OBJ goto error

echo [108/885] Compiling SRC\MAIN\JAVA\NIO\FILE\PATH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PATH.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NIO\FILE\PATH.CPP >> TC.RSP
if exist BUILDTC\PATH.OBJ del BUILDTC\PATH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PATH.OBJ goto error

echo [109/885] Compiling SRC\MAIN\JAVA\NIO\BUFFER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BUFFER.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NIO\BUFFER.CPP >> TC.RSP
if exist BUILDTC\BUFFER.OBJ del BUILDTC\BUFFER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BUFFER.OBJ goto error

echo [110/885] Compiling SRC\MAIN\JAVA\NIO\BYTEBUFF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BYTEBUFF.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NIO\BYTEBUFF.CPP >> TC.RSP
if exist BUILDTC\BYTEBUFF.OBJ del BUILDTC\BYTEBUFF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BYTEBUFF.OBJ goto error

echo [111/885] Compiling SRC\MAIN\JAVA\NIO\CHANNELS\FILECHAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILECHAN.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NIO\CHANNELS\FILECHAN.CPP >> TC.RSP
if exist BUILDTC\FILECHAN.OBJ del BUILDTC\FILECHAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILECHAN.OBJ goto error

echo [112/885] Compiling SRC\MAIN\JAVA\SECURITY\MESSDIGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MESSDIGE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\SECURITY\MESSDIGE.CPP >> TC.RSP
if exist BUILDTC\MESSDIGE.OBJ del BUILDTC\MESSDIGE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MESSDIGE.OBJ goto error

echo [113/885] Compiling SRC\MAIN\JAVA\SECURITY\SHA1MEDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHA1MEDI.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\SECURITY\SHA1MEDI.CPP >> TC.RSP
if exist BUILDTC\SHA1MEDI.OBJ del BUILDTC\SHA1MEDI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHA1MEDI.OBJ goto error

echo [114/885] Compiling SRC\MAIN\JAVA\UTIL\FORMATTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FORMATTE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\FORMATTE.CPP >> TC.RSP
if exist BUILDTC\FORMATTE.OBJ del BUILDTC\FORMATTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FORMATTE.OBJ goto error

echo [115/885] Compiling SRC\MAIN\JAVA\UTIL\_CFORMAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CFORMAT.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\_CFORMAT.CPP >> TC.RSP
if exist BUILDTC\_CFORMAT.OBJ del BUILDTC\_CFORMAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CFORMAT.OBJ goto error

echo [116/885] Compiling SRC\MAIN\JAVA\UTIL\STRITOKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STRITOKE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\STRITOKE.CPP >> TC.RSP
if exist BUILDTC\STRITOKE.OBJ del BUILDTC\STRITOKE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STRITOKE.OBJ goto error

echo [117/885] Compiling SRC\MAIN\JAVA\UTIL\CONCURRE\EXECUTOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\EXECUTOR.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\CONCURRE\EXECUTOR.CPP >> TC.RSP
if exist BUILDTC\EXECUTOR.OBJ del BUILDTC\EXECUTOR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\EXECUTOR.OBJ goto error

echo [118/885] Compiling SRC\MAIN\V\T\GUI\KEYEVENT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\KEYEVENT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\KEYEVENT.CPP >> TC.RSP
if exist BUILDTC\KEYEVENT.OBJ del BUILDTC\KEYEVENT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\KEYEVENT.OBJ goto error

echo [119/885] Compiling SRC\MAIN\V\T\GUI\MOUSEVEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MOUSEVEN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MOUSEVEN.CPP >> TC.RSP
if exist BUILDTC\MOUSEVEN.OBJ del BUILDTC\MOUSEVEN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MOUSEVEN.OBJ goto error

echo [120/885] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FRAMEBUF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FRAMEBUF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FRAMEBUF\FRAMEBUF.CPP >> TC.RSP
if exist BUILDTC\FRAMEBUF.OBJ del BUILDTC\FRAMEBUF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FRAMEBUF.OBJ goto error

echo [121/885] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBTHEME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FBTHEME.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FRAMEBUF\FBTHEME.CPP >> TC.RSP
if exist BUILDTC\FBTHEME.OBJ del BUILDTC\FBTHEME.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FBTHEME.OBJ goto error

echo [122/885] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBPAINT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FBPAINT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FRAMEBUF\FBPAINT.CPP >> TC.RSP
if exist BUILDTC\FBPAINT.OBJ del BUILDTC\FBPAINT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FBPAINT.OBJ goto error

echo [123/885] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBSNAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FBSNAP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FRAMEBUF\FBSNAP.CPP >> TC.RSP
if exist BUILDTC\FBSNAP.OBJ del BUILDTC\FBSNAP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FBSNAP.OBJ goto error

echo [124/885] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBMENBAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FBMENBAR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FRAMEBUF\FBMENBAR.CPP >> TC.RSP
if exist BUILDTC\FBMENBAR.OBJ del BUILDTC\FBMENBAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FBMENBAR.OBJ goto error

echo [125/885] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBMENRD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FBMENRD.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FRAMEBUF\FBMENRD.CPP >> TC.RSP
if exist BUILDTC\FBMENRD.OBJ del BUILDTC\FBMENRD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FBMENRD.OBJ goto error

echo [126/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\LIGIOMBI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LIGIOMBI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\LIGIOMBI.CPP >> TC.RSP
if exist BUILDTC\LIGIOMBI.OBJ del BUILDTC\LIGIOMBI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LIGIOMBI.OBJ goto error

echo [127/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\INFPLAGI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INFPLAGI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\INFPLAGI.CPP >> TC.RSP
if exist BUILDTC\INFPLAGI.OBJ del BUILDTC\INFPLAGI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INFPLAGI.OBJ goto error

echo [128/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\RAYGIZMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYGIZMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\RAYGIZMO.CPP >> TC.RSP
if exist BUILDTC\RAYGIZMO.OBJ del BUILDTC\RAYGIZMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYGIZMO.OBJ goto error

echo [129/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\RAGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAGIINTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\RAGIINTE.CPP >> TC.RSP
if exist BUILDTC\RAGIINTE.OBJ del BUILDTC\RAGIINTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAGIINTE.OBJ goto error

echo [130/885] Compiling SRC\MAIN\V\T\GUI\TANGINTE\TANINTEV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TANINTEV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\TANGINTE\TANINTEV.CPP >> TC.RSP
if exist BUILDTC\TANINTEV.OBJ del BUILDTC\TANINTEV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TANINTEV.OBJ goto error

echo [131/885] Compiling SRC\MAIN\V\T\GUI\TANGINTE\TIE2IPGM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TIE2IPGM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\TANGINTE\TIE2IPGM.CPP >> TC.RSP
if exist BUILDTC\TIE2IPGM.OBJ del BUILDTC\TIE2IPGM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TIE2IPGM.OBJ goto error

echo [132/885] Compiling SRC\MAIN\V\T\GUI\TANGINTE\TAIE2RGM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TAIE2RGM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\TANGINTE\TAIE2RGM.CPP >> TC.RSP
if exist BUILDTC\TAIE2RGM.OBJ del BUILDTC\TAIE2RGM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TAIE2RGM.OBJ goto error

echo [133/885] Compiling SRC\MAIN\V\T\GUI\RENCONCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RENCONCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\RENCONCO.CPP >> TC.RSP
if exist BUILDTC\RENCONCO.OBJ del BUILDTC\RENCONCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RENCONCO.OBJ goto error

echo [134/885] Compiling SRC\MAIN\V\T\GUI\HUDICON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HUDICON.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\HUDICON.CPP >> TC.RSP
if exist BUILDTC\HUDICON.OBJ del BUILDTC\HUDICON.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HUDICON.OBJ goto error

echo [135/885] Compiling SRC\MAIN\V\T\GUI\TEVICONF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TEVICONF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\TEVICONF.CPP >> TC.RSP
if exist BUILDTC\TEVICONF.OBJ del BUILDTC\TEVICONF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TEVICONF.OBJ goto error

echo [136/885] Compiling SRC\MAIN\V\T\GUI\VIEWWIND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIEWWIND.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWWIND.CPP >> TC.RSP
if exist BUILDTC\VIEWWIND.OBJ del BUILDTC\VIEWWIND.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIEWWIND.OBJ goto error

echo [137/885] Compiling SRC\MAIN\V\T\GUI\VIWISEMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIWISEMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIWISEMA.CPP >> TC.RSP
if exist BUILDTC\VIWISEMA.OBJ del BUILDTC\VIWISEMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIWISEMA.OBJ goto error

echo [138/885] Compiling SRC\MAIN\V\T\GUI\VISUANAL\PEWHWIDG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PEWHWIDG.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VISUANAL\PEWHWIDG.CPP >> TC.RSP
if exist BUILDTC\PEWHWIDG.OBJ del BUILDTC\PEWHWIDG.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PEWHWIDG.OBJ goto error

echo [139/885] Compiling SRC\MAIN\V\T\GUI\VISUANAL\PEWHWICO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PEWHWICO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VISUANAL\PEWHWICO.CPP >> TC.RSP
if exist BUILDTC\PEWHWICO.OBJ del BUILDTC\PEWHWICO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PEWHWICO.OBJ goto error

echo [140/885] Compiling SRC\MAIN\V\T\GUI\VISUANAL\VIDOVARI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIDOVARI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VISUANAL\VIDOVARI.CPP >> TC.RSP
if exist BUILDTC\VIDOVARI.OBJ del BUILDTC\VIDOVARI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIDOVARI.OBJ goto error

echo [141/885] Compiling SRC\MAIN\V\T\GUI\VISUANAL\VIVARSET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIVARSET.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VISUANAL\VIVARSET.CPP >> TC.RSP
if exist BUILDTC\VIVARSET.OBJ del BUILDTC\VIVARSET.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIVARSET.OBJ goto error

echo [142/885] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PROMONCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PROMONCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FEEDBACK\PROMONCO.CPP >> TC.RSP
if exist BUILDTC\PROMONCO.OBJ del BUILDTC\PROMONCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PROMONCO.OBJ goto error

echo [143/885] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PRMOCOLF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRMOCOLF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FEEDBACK\PRMOCOLF.CPP >> TC.RSP
if exist BUILDTC\PRMOCOLF.OBJ del BUILDTC\PRMOCOLF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRMOCOLF.OBJ goto error

echo [144/885] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PRMOINRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRMOINRA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FEEDBACK\PRMOINRA.CPP >> TC.RSP
if exist BUILDTC\PRMOINRA.OBJ del BUILDTC\PRMOINRA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRMOINRA.OBJ goto error

echo [145/885] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PARALLEL\PAPRMOPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PAPRMOPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FEEDBACK\PARALLEL\PAPRMOPR.CPP >> TC.RSP
if exist BUILDTC\PAPRMOPR.OBJ del BUILDTC\PAPRMOPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PAPRMOPR.OBJ goto error

echo [146/885] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PARALLEL\PAPRMOC1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PAPRMOC1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FEEDBACK\PARALLEL\PAPRMOC1.CPP >> TC.RSP
if exist BUILDTC\PAPRMOC1.OBJ del BUILDTC\PAPRMOC1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PAPRMOC1.OBJ goto error

echo [147/885] Compiling SRC\MAIN\V\T\ENVI\CAMERA\CAMERA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAMERA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\CAMERA\CAMERA.CPP >> TC.RSP
if exist BUILDTC\CAMERA.OBJ del BUILDTC\CAMERA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMERA.OBJ goto error

echo [148/885] Compiling SRC\MAIN\V\T\ENVI\CAMERA\CAMRAYSA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAMRAYSA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\CAMERA\CAMRAYSA.CPP >> TC.RSP
if exist BUILDTC\CAMRAYSA.OBJ del BUILDTC\CAMRAYSA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMRAYSA.OBJ goto error

echo [149/885] Compiling SRC\MAIN\V\T\ENVI\BACKGROU\SIMPBACK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SIMPBACK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\BACKGROU\SIMPBACK.CPP >> TC.RSP
if exist BUILDTC\SIMPBACK.OBJ del BUILDTC\SIMPBACK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SIMPBACK.OBJ goto error

echo [150/885] Compiling SRC\MAIN\V\T\ENVI\LIGHT\LIGHT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LIGHT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\LIGHT\LIGHT.CPP >> TC.RSP
if exist BUILDTC\LIGHT.OBJ del BUILDTC\LIGHT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LIGHT.OBJ goto error

echo [151/885] Compiling SRC\MAIN\V\T\ENVI\LIGHT\AMBILIGH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AMBILIGH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\LIGHT\AMBILIGH.CPP >> TC.RSP
if exist BUILDTC\AMBILIGH.OBJ del BUILDTC\AMBILIGH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AMBILIGH.OBJ goto error

echo [152/885] Compiling SRC\MAIN\V\T\ENVI\LIGHT\DIRELIGH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DIRELIGH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\LIGHT\DIRELIGH.CPP >> TC.RSP
if exist BUILDTC\DIRELIGH.OBJ del BUILDTC\DIRELIGH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DIRELIGH.OBJ goto error

echo [153/885] Compiling SRC\MAIN\V\T\ENVI\LIGHT\POINLIGH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POINLIGH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\LIGHT\POINLIGH.CPP >> TC.RSP
if exist BUILDTC\POINLIGH.OBJ del BUILDTC\POINLIGH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POINLIGH.OBJ goto error

echo [154/885] Compiling SRC\MAIN\V\T\ENVI\LIGHT\SPOTLIGH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SPOTLIGH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\LIGHT\SPOTLIGH.CPP >> TC.RSP
if exist BUILDTC\SPOTLIGH.OBJ del BUILDTC\SPOTLIGH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SPOTLIGH.OBJ goto error

echo [155/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\SIMPSCEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SIMPSCEN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\SIMPSCEN.CPP >> TC.RSP
if exist BUILDTC\SIMPSCEN.OBJ del BUILDTC\SIMPSCEN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SIMPSCEN.OBJ goto error

echo [156/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\SIMSCESN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SIMSCESN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\SIMSCESN.CPP >> TC.RSP
if exist BUILDTC\SIMSCESN.OBJ del BUILDTC\SIMSCESN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SIMSCESN.OBJ goto error

echo [157/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\SIMBODGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SIMBODGR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\SIMBODGR.CPP >> TC.RSP
if exist BUILDTC\SIMBODGR.OBJ del BUILDTC\SIMBODGR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SIMBODGR.OBJ goto error

echo [158/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\SIMPBODY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SIMPBODY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\SIMPBODY.CPP >> TC.RSP
if exist BUILDTC\SIMPBODY.OBJ del BUILDTC\SIMPBODY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SIMPBODY.OBJ goto error

echo [159/885] Compiling SRC\MAIN\V\T\PROCESSI\STOPWATC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STOPWATC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PROCESSI\STOPWATC.CPP >> TC.RSP
if exist BUILDTC\STOPWATC.OBJ del BUILDTC\STOPWATC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STOPWATC.OBJ goto error

echo [160/885] Compiling SRC\MAIN\V\T\COMMON\SYMBALGE\ALGEEXPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ALGEEXPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\SYMBALGE\ALGEEXPR.CPP >> TC.RSP
if exist BUILDTC\ALGEEXPR.OBJ del BUILDTC\ALGEEXPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ALGEEXPR.OBJ goto error

echo [161/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYPICIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYPICIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYPICIN.CPP >> TC.RSP
if exist BUILDTC\RAYPICIN.OBJ del BUILDTC\RAYPICIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYPICIN.OBJ goto error

echo [162/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYPICVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYPICVO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYPICVO.CPP >> TC.RSP
if exist BUILDTC\RAYPICVO.OBJ del BUILDTC\RAYPICVO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYPICVO.OBJ goto error

echo [163/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAY.CPP >> TC.RSP
if exist BUILDTC\RAY.OBJ del BUILDTC\RAY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAY.OBJ goto error

echo [164/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYHIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYHIT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYHIT.CPP >> TC.RSP
if exist BUILDTC\RAYHIT.OBJ del BUILDTC\RAYHIT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYHIT.OBJ goto error

echo [165/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\PLANFACE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PLANFACE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\PLANFACE.CPP >> TC.RSP
if exist BUILDTC\PLANFACE.OBJ del BUILDTC\PLANFACE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PLANFACE.OBJ goto error

echo [166/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\PRIRAYTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRIRAYTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\PRIRAYTE.CPP >> TC.RSP
if exist BUILDTC\PRIRAYTE.OBJ del BUILDTC\PRIRAYTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRIRAYTE.OBJ goto error

echo [167/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\SPATINDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SPATINDE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\SPATINDE.CPP >> TC.RSP
if exist BUILDTC\SPATINDE.OBJ del BUILDTC\SPATINDE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SPATINDE.OBJ goto error

echo [168/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\SPINWORK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SPINWORK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\SPINWORK.CPP >> TC.RSP
if exist BUILDTC\SPINWORK.OBJ del BUILDTC\SPINWORK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SPINWORK.OBJ goto error

echo [169/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\LINSPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LINSPAIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\LINSPAIN.CPP >> TC.RSP
if exist BUILDTC\LINSPAIN.OBJ del BUILDTC\LINSPAIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LINSPAIN.OBJ goto error

echo [170/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BISASPIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISASPIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BISASPIN.CPP >> TC.RSP
if exist BUILDTC\BISASPIN.OBJ del BUILDTC\BISASPIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISASPIN.OBJ goto error

echo [171/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\SPAGRTRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SPAGRTRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\SPAGRTRE.CPP >> TC.RSP
if exist BUILDTC\SPAGRTRE.OBJ del BUILDTC\SPAGRTRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SPAGRTRE.OBJ goto error

echo [172/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\GRSPAIND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GRSPAIND.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\GRSPAIND.CPP >> TC.RSP
if exist BUILDTC\GRSPAIND.OBJ del BUILDTC\GRSPAIND.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GRSPAIND.OBJ goto error

echo [173/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\TRIANGLE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRIANGLE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\TRIANGLE.CPP >> TC.RSP
if exist BUILDTC\TRIANGLE.OBJ del BUILDTC\TRIANGLE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRIANGLE.OBJ goto error

echo [174/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\VERTEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VERTEX.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\VERTEX.CPP >> TC.RSP
if exist BUILDTC\VERTEX.OBJ del BUILDTC\VERTEX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VERTEX.OBJ goto error

echo [175/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\VERTEX2D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VERTEX2D.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\VERTEX2D.CPP >> TC.RSP
if exist BUILDTC\VERTEX2D.OBJ del BUILDTC\VERTEX2D.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VERTEX2D.OBJ goto error

echo [176/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\CURVE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CURVE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\CURVE\CURVE.CPP >> TC.RSP
if exist BUILDTC\CURVE.OBJ del BUILDTC\CURVE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CURVE.OBJ goto error

echo [177/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\PARACURV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PARACURV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\CURVE\PARACURV.CPP >> TC.RSP
if exist BUILDTC\PARACURV.OBJ del BUILDTC\PARACURV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PARACURV.OBJ goto error

echo [178/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\POLYSET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLYSET.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\CURVE\POLYSET.CPP >> TC.RSP
if exist BUILDTC\POLYSET.OBJ del BUILDTC\POLYSET.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLYSET.OBJ goto error

echo [179/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEOMETRY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GEOMETRY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEOMETRY.CPP >> TC.RSP
if exist BUILDTC\GEOMETRY.OBJ del BUILDTC\GEOMETRY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GEOMETRY.OBJ goto error

echo [180/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\SURFACE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SURFACE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\SURFACE.CPP >> TC.RSP
if exist BUILDTC\SURFACE.OBJ del BUILDTC\SURFACE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SURFACE.OBJ goto error

echo [181/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\HALFSPAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HALFSPAC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\HALFSPAC.CPP >> TC.RSP
if exist BUILDTC\HALFSPAC.OBJ del BUILDTC\HALFSPAC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HALFSPAC.OBJ goto error

echo [182/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\INFIPLAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INFIPLAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\INFIPLAN.CPP >> TC.RSP
if exist BUILDTC\INFIPLAN.OBJ del BUILDTC\INFIPLAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INFIPLAN.OBJ goto error

echo [183/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\FUNEXPSU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FUNEXPSU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\FUNEXPSU.CPP >> TC.RSP
if exist BUILDTC\FUNEXPSU.OBJ del BUILDTC\FUNEXPSU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FUNEXPSU.OBJ goto error

echo [184/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\MD2MESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MD2MESH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\MD2MESH.CPP >> TC.RSP
if exist BUILDTC\MD2MESH.OBJ del BUILDTC\MD2MESH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MD2MESH.OBJ goto error

echo [185/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\PABICUPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PABICUPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\PABICUPA.CPP >> TC.RSP
if exist BUILDTC\PABICUPA.OBJ del BUILDTC\PABICUPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PABICUPA.OBJ goto error

echo [186/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\_PABICPI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PABICPI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\_PABICPI.CPP >> TC.RSP
if exist BUILDTC\_PABICPI.OBJ del BUILDTC\_PABICPI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PABICPI.OBJ goto error

echo [187/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\ELEGRISU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ELEGRISU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\ELEGRISU.CPP >> TC.RSP
if exist BUILDTC\ELEGRISU.OBJ del BUILDTC\ELEGRISU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ELEGRISU.OBJ goto error

echo [188/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\EXTRSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\EXTRSURF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\EXTRSURF.CPP >> TC.RSP
if exist BUILDTC\EXTRSURF.OBJ del BUILDTC\EXTRSURF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\EXTRSURF.OBJ goto error

echo [189/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLGSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLGSURF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLGSURF.CPP >> TC.RSP
if exist BUILDTC\POLGSURF.OBJ del BUILDTC\POLGSURF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLGSURF.OBJ goto error

echo [190/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLYMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLYMESH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLYMESH.CPP >> TC.RSP
if exist BUILDTC\POLYMESH.OBJ del BUILDTC\POLYMESH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLYMESH.OBJ goto error

echo [191/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\TRISTRME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRISTRME.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\TRISTRME.CPP >> TC.RSP
if exist BUILDTC\TRISTRME.OBJ del BUILDTC\TRISTRME.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRISTRME.OBJ goto error

echo [192/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\TRIAMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRIAMESH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\TRIAMESH.CPP >> TC.RSP
if exist BUILDTC\TRIAMESH.OBJ del BUILDTC\TRIAMESH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRIAMESH.OBJ goto error

echo [193/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\QUADMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\QUADMESH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\QUADMESH.CPP >> TC.RSP
if exist BUILDTC\QUADMESH.OBJ del BUILDTC\QUADMESH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUADMESH.OBJ goto error

echo [194/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\TRIMESGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRIMESGR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\TRIMESGR.CPP >> TC.RSP
if exist BUILDTC\TRIMESGR.OBJ del BUILDTC\TRIMESGR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRIMESGR.OBJ goto error

echo [195/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\VOXELIZA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VOXELIZA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\VOXELIZA.CPP >> TC.RSP
if exist BUILDTC\VOXELIZA.OBJ del BUILDTC\VOXELIZA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VOXELIZA.OBJ goto error

echo [196/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\TRIMESVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRIMESVO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\TRIMESVO.CPP >> TC.RSP
if exist BUILDTC\TRIMESVO.OBJ del BUILDTC\TRIMESVO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRIMESVO.OBJ goto error

echo [197/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\TRMEGRVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRMEGRVO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\TRMEGRVO.CPP >> TC.RSP
if exist BUILDTC\TRMEGRVO.OBJ del BUILDTC\TRMEGRVO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRMEGRVO.OBJ goto error

echo [198/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\FUEXSUVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FUEXSUVO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\FUEXSUVO.CPP >> TC.RSP
if exist BUILDTC\FUEXSUVO.OBJ del BUILDTC\FUEXSUVO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FUEXSUVO.OBJ goto error

echo [199/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\SURRAYIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SURRAYIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\SURRAYIN.CPP >> TC.RSP
if exist BUILDTC\SURRAYIN.OBJ del BUILDTC\SURRAYIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SURRAYIN.OBJ goto error

echo [200/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\CONPOLCL\CONWINCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CONWINCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\CONPOLCL\CONWINCL.CPP >> TC.RSP
if exist BUILDTC\CONWINCL.OBJ del BUILDTC\CONWINCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CONWINCL.OBJ goto error

echo [201/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\GEOMTRIA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GEOMTRIA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\GEOMTRIA.CPP >> TC.RSP
if exist BUILDTC\GEOMTRIA.OBJ del BUILDTC\GEOMTRIA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GEOMTRIA.OBJ goto error

echo [202/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\GEOCALEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GEOCALEX.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\GEOCALEX.CPP >> TC.RSP
if exist BUILDTC\GEOCALEX.OBJ del BUILDTC\GEOCALEX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GEOCALEX.OBJ goto error

echo [203/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\POLTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLTRIAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\POLTRIAN.CPP >> TC.RSP
if exist BUILDTC\POLTRIAN.OBJ del BUILDTC\POLTRIAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLTRIAN.OBJ goto error

echo [204/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\TRICONST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRICONST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\TRICONST.CPP >> TC.RSP
if exist BUILDTC\TRICONST.OBJ del BUILDTC\TRICONST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRICONST.OBJ goto error

echo [205/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CH\_FILREFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_FILREFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CH\_FILREFI.CPP >> TC.RSP
if exist BUILDTC\_FILREFI.OBJ del BUILDTC\_FILREFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_FILREFI.OBJ goto error

echo [206/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_BOUEXTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_BOUEXTR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_BOUEXTR.CPP >> TC.RSP
if exist BUILDTC\_BOUEXTR.OBJ del BUILDTC\_BOUEXTR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_BOUEXTR.OBJ goto error

echo [207/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CONMESH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONMESH.CPP >> TC.RSP
if exist BUILDTC\_CONMESH.OBJ del BUILDTC\_CONMESH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CONMESH.OBJ goto error

echo [208/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONMETR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CONMETR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONMETR.CPP >> TC.RSP
if exist BUILDTC\_CONMETR.OBJ del BUILDTC\_CONMETR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CONMETR.OBJ goto error

echo [209/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONARRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CONARRA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONARRA.CPP >> TC.RSP
if exist BUILDTC\_CONARRA.OBJ del BUILDTC\_CONARRA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CONARRA.OBJ goto error

echo [210/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONFATR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CONFATR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONFATR.CPP >> TC.RSP
if exist BUILDTC\_CONFATR.OBJ del BUILDTC\_CONFATR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CONFATR.OBJ goto error

echo [211/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_TRIBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRIBUIL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_TRIBUIL.CPP >> TC.RSP
if exist BUILDTC\_TRIBUIL.OBJ del BUILDTC\_TRIBUIL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRIBUIL.OBJ goto error

echo [212/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_CODETR2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CODETR2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_CODETR2.CPP >> TC.RSP
if exist BUILDTC\_CODETR2.OBJ del BUILDTC\_CODETR2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CODETR2.OBJ goto error

echo [213/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_CONTRI2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CONTRI2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_CONTRI2.CPP >> TC.RSP
if exist BUILDTC\_CONTRI2.OBJ del BUILDTC\_CONTRI2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CONTRI2.OBJ goto error

echo [214/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_COTRPL2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_COTRPL2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_COTRPL2.CPP >> TC.RSP
if exist BUILDTC\_COTRPL2.OBJ del BUILDTC\_COTRPL2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_COTRPL2.OBJ goto error

echo [215/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_MARDOTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_MARDOTR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_MARDOTR.CPP >> TC.RSP
if exist BUILDTC\_MARDOTR.OBJ del BUILDTC\_MARDOTR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_MARDOTR.OBJ goto error

echo [216/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_TRIANG2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRIANG2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_TRIANG2.CPP >> TC.RSP
if exist BUILDTC\_TRIANG2.OBJ del BUILDTC\_TRIANG2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRIANG2.OBJ goto error

echo [217/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\I\_TRLIFC2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRLIFC2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\I\_TRLIFC2.CPP >> TC.RSP
if exist BUILDTC\_TRLIFC2.OBJ del BUILDTC\_TRLIFC2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRLIFC2.OBJ goto error

echo [218/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_ENSULBA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_ENSULBA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_ENSULBA.CPP >> TC.RSP
if exist BUILDTC\_ENSULBA.OBJ del BUILDTC\_ENSULBA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_ENSULBA.OBJ goto error

echo [219/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_ENSULCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_ENSULCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_ENSULCL.CPP >> TC.RSP
if exist BUILDTC\_ENSULCL.OBJ del BUILDTC\_ENSULCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_ENSULCL.OBJ goto error

echo [220/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_SUBCLUS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_SUBCLUS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_SUBCLUS.CPP >> TC.RSP
if exist BUILDTC\_SUBCLUS.OBJ del BUILDTC\_SUBCLUS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_SUBCLUS.OBJ goto error

echo [221/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_TRICON2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRICON2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_TRICON2.CPP >> TC.RSP
if exist BUILDTC\_TRICON2.OBJ del BUILDTC\_TRICON2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRICON2.OBJ goto error

echo [222/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\HF\_DELHOFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_DELHOFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\HF\_DELHOFI.CPP >> TC.RSP
if exist BUILDTC\_DELHOFI.OBJ del BUILDTC\_DELHOFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_DELHOFI.OBJ goto error

echo [223/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANBOX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PLANBOX.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANBOX.CPP >> TC.RSP
if exist BUILDTC\_PLANBOX.OBJ del BUILDTC\_PLANBOX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PLANBOX.OBJ goto error

echo [224/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANCON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PLANCON.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANCON.CPP >> TC.RSP
if exist BUILDTC\_PLANCON.OBJ del BUILDTC\_PLANCON.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PLANCON.OBJ goto error

echo [225/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANLIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PLANLIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANLIN.CPP >> TC.RSP
if exist BUILDTC\_PLANLIN.OBJ del BUILDTC\_PLANLIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PLANLIN.OBJ goto error

echo [226/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANPRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PLANPRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANPRE.CPP >> TC.RSP
if exist BUILDTC\_PLANPRE.OBJ del BUILDTC\_PLANPRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PLANPRE.OBJ goto error

echo [227/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANSEG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PLANSEG.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANSEG.CPP >> TC.RSP
if exist BUILDTC\_PLANSEG.OBJ del BUILDTC\_PLANSEG.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PLANSEG.OBJ goto error

echo [228/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANTRI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PLANTRI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANTRI.CPP >> TC.RSP
if exist BUILDTC\_PLANTRI.OBJ del BUILDTC\_PLANTRI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PLANTRI.OBJ goto error

echo [229/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\LOC\_POINLOC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POINLOC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\LOC\_POINLOC.CPP >> TC.RSP
if exist BUILDTC\_POINLOC.OBJ del BUILDTC\_POINLOC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POINLOC.OBJ goto error

echo [230/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRIDAS2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRIDAS2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRIDAS2.CPP >> TC.RSP
if exist BUILDTC\_TRIDAS2.OBJ del BUILDTC\_TRIDAS2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRIDAS2.OBJ goto error

echo [231/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRDSCI2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRDSCI2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRDSCI2.CPP >> TC.RSP
if exist BUILDTC\_TRDSCI2.OBJ del BUILDTC\_TRDSCI2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRDSCI2.OBJ goto error

echo [232/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRDSFB2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRDSFB2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRDSFB2.CPP >> TC.RSP
if exist BUILDTC\_TRDSFB2.OBJ del BUILDTC\_TRDSFB2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRDSFB2.OBJ goto error

echo [233/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRDSIT2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRDSIT2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRDSIT2.CPP >> TC.RSP
if exist BUILDTC\_TRDSIT2.OBJ del BUILDTC\_TRDSIT2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRDSIT2.OBJ goto error

echo [234/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRIUTI2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRIUTI2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRIUTI2.CPP >> TC.RSP
if exist BUILDTC\_TRIUTI2.OBJ del BUILDTC\_TRIUTI2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRIUTI2.OBJ goto error

echo [235/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\OPTTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OPTTRIAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\OPTTRIAN.CPP >> TC.RSP
if exist BUILDTC\OPTTRIAN.OBJ del BUILDTC\OPTTRIAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OPTTRIAN.OBJ goto error

echo [236/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_BOUVODI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_BOUVODI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_BOUVODI.CPP >> TC.RSP
if exist BUILDTC\_BOUVODI.OBJ del BUILDTC\_BOUVODI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_BOUVODI.OBJ goto error

echo [237/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_CENRELO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CENRELO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_CENRELO.CPP >> TC.RSP
if exist BUILDTC\_CENRELO.OBJ del BUILDTC\_CENRELO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CENRELO.OBJ goto error

echo [238/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_LLOYITE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_LLOYITE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_LLOYITE.CPP >> TC.RSP
if exist BUILDTC\_LLOYITE.OBJ del BUILDTC\_LLOYITE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_LLOYITE.OBJ goto error

echo [239/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_LLOYMET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_LLOYMET.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_LLOYMET.CPP >> TC.RSP
if exist BUILDTC\_LLOYMET.OBJ del BUILDTC\_LLOYMET.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_LLOYMET.OBJ goto error

echo [240/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_MESSIFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_MESSIFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_MESSIFI.CPP >> TC.RSP
if exist BUILDTC\_MESSIFI.OBJ del BUILDTC\_MESSIFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_MESSIFI.OBJ goto error

echo [241/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CONFO\CONTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CONTRIAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CONFO\CONTRIAN.CPP >> TC.RSP
if exist BUILDTC\CONTRIAN.OBJ del BUILDTC\CONTRIAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CONTRIAN.OBJ goto error

echo [242/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CONFO\_CIRTECR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CIRTECR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CONFO\_CIRTECR.CPP >> TC.RSP
if exist BUILDTC\_CIRTECR.OBJ del BUILDTC\_CIRTECR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CIRTECR.OBJ goto error

echo [243/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELAU\DELTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DELTRIAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELAU\DELTRIAN.CPP >> TC.RSP
if exist BUILDTC\DELTRIAN.OBJ del BUILDTC\DELTRIAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DELTRIAN.OBJ goto error

echo [244/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\REFTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\REFTRIAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\REFTRIAN.CPP >> TC.RSP
if exist BUILDTC\REFTRIAN.OBJ del BUILDTC\REFTRIAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\REFTRIAN.OBJ goto error

echo [245/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_BADTRQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_BADTRQU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_BADTRQU.CPP >> TC.RSP
if exist BUILDTC\_BADTRQU.OBJ del BUILDTC\_BADTRQU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_BADTRQU.OBJ goto error

echo [246/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_BADTRLE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_BADTRLE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_BADTRLE.CPP >> TC.RSP
if exist BUILDTC\_BADTRLE.OBJ del BUILDTC\_BADTRLE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_BADTRLE.OBJ goto error

echo [247/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_DEMSCR2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_DEMSCR2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_DEMSCR2.CPP >> TC.RSP
if exist BUILDTC\_DEMSCR2.OBJ del BUILDTC\_DEMSCR2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_DEMSCR2.OBJ goto error

echo [248/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_DELTERM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_DELTERM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_DELTERM.CPP >> TC.RSP
if exist BUILDTC\_DELTERM.OBJ del BUILDTC\_DELTERM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_DELTERM.OBJ goto error

echo [249/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_ENSULVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_ENSULVI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_ENSULVI.CPP >> TC.RSP
if exist BUILDTC\_ENSULVI.OBJ del BUILDTC\_ENSULVI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_ENSULVI.OBJ goto error

echo [250/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\EARCL\EARCLTRI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\EARCLTRI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\EARCL\EARCLTRI.CPP >> TC.RSP
if exist BUILDTC\EARCLTRI.OBJ del BUILDTC\EARCLTRI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\EARCLTRI.OBJ goto error

echo [251/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\GABRI\GABTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GABTRIAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\GABRI\GABTRIAN.CPP >> TC.RSP
if exist BUILDTC\GABTRIAN.OBJ del BUILDTC\GABTRIAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GABTRIAN.OBJ goto error

echo [252/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\MONDECTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MONDECTR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\MONDECTR.CPP >> TC.RSP
if exist BUILDTC\MONDECTR.OBJ del BUILDTC\MONDECTR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MONDECTR.OBJ goto error

echo [253/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_CONSTRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CONSTRU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_CONSTRU.CPP >> TC.RSP
if exist BUILDTC\_CONSTRU.OBJ del BUILDTC\_CONSTRU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CONSTRU.OBJ goto error

echo [254/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_INCSEIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_INCSEIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_INCSEIN.CPP >> TC.RSP
if exist BUILDTC\_INCSEIN.OBJ del BUILDTC\_INCSEIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_INCSEIN.OBJ goto error

echo [255/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_INSBASC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_INSBASC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_INSBASC.CPP >> TC.RSP
if exist BUILDTC\_INSBASC.OBJ del BUILDTC\_INSBASC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_INSBASC.OBJ goto error

echo [256/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_MONOTON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_MONOTON.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_MONOTON.CPP >> TC.RSP
if exist BUILDTC\_MONOTON.OBJ del BUILDTC\_MONOTON.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_MONOTON.OBJ goto error

echo [257/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_RANSEOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_RANSEOR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_RANSEOR.CPP >> TC.RSP
if exist BUILDTC\_RANSEOR.OBJ del BUILDTC\_RANSEOR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_RANSEOR.OBJ goto error

echo [258/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_SEGTABU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_SEGTABU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_SEGTABU.CPP >> TC.RSP
if exist BUILDTC\_SEGTABU.OBJ del BUILDTC\_SEGTABU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_SEGTABU.OBJ goto error

echo [259/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_TRIATRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRIATRA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_TRIATRA.CPP >> TC.RSP
if exist BUILDTC\_TRIATRA.OBJ del BUILDTC\_TRIATRA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRIATRA.OBJ goto error

echo [260/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_TRTRQUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_TRTRQUN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_TRTRQUN.CPP >> TC.RSP
if exist BUILDTC\_TRTRQUN.OBJ del BUILDTC\_TRTRQUN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_TRTRQUN.OBJ goto error

echo [261/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLYCLIP\_POL2DWA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POL2DWA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLYCLIP\_POL2DWA.CPP >> TC.RSP
if exist BUILDTC\_POL2DWA.OBJ del BUILDTC\_POL2DWA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POL2DWA.OBJ goto error

echo [262/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLYCLIP\POLTOPME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLTOPME.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLYCLIP\POLTOPME.CPP >> TC.RSP
if exist BUILDTC\POLTOPME.OBJ del BUILDTC\POLTOPME.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLTOPME.OBJ goto error

echo [263/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLYCLIP\WEATPOCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WEATPOCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\POLYCLIP\WEATPOCL.CPP >> TC.RSP
if exist BUILDTC\WEATPOCL.OBJ del BUILDTC\WEATPOCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WEATPOCL.OBJ goto error

echo [264/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLYGON\_POL2DCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POL2DCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLYGON\_POL2DCO.CPP >> TC.RSP
if exist BUILDTC\_POL2DCO.OBJ del BUILDTC\_POL2DCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POL2DCO.OBJ goto error

echo [265/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLYGON\POLYGO2D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLYGO2D.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLYGON\POLYGO2D.CPP >> TC.RSP
if exist BUILDTC\POLYGO2D.OBJ del BUILDTC\POLYGO2D.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLYGO2D.OBJ goto error

echo [266/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\VOLUME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VOLUME.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\VOLUME.CPP >> TC.RSP
if exist BUILDTC\VOLUME.OBJ del BUILDTC\VOLUME.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VOLUME.OBJ goto error

echo [267/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\SOLID.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOLID.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\SOLID.CPP >> TC.RSP
if exist BUILDTC\SOLID.OBJ del BUILDTC\SOLID.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOLID.OBJ goto error

echo [268/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\SPHERE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SPHERE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\SPHERE.CPP >> TC.RSP
if exist BUILDTC\SPHERE.OBJ del BUILDTC\SPHERE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SPHERE.OBJ goto error

echo [269/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\BOX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BOX.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\BOX.CPP >> TC.RSP
if exist BUILDTC\BOX.OBJ del BUILDTC\BOX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BOX.OBJ goto error

echo [270/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\CONE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CONE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\CONE.CPP >> TC.RSP
if exist BUILDTC\CONE.OBJ del BUILDTC\CONE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CONE.OBJ goto error

echo [271/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\ARROW.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ARROW.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\ARROW.CPP >> TC.RSP
if exist BUILDTC\ARROW.OBJ del BUILDTC\ARROW.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ARROW.OBJ goto error

echo [272/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\TORUS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TORUS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\TORUS.CPP >> TC.RSP
if exist BUILDTC\TORUS.OBJ del BUILDTC\TORUS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TORUS.OBJ goto error

echo [273/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\TUBE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TUBE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\TUBE.CPP >> TC.RSP
if exist BUILDTC\TUBE.OBJ del BUILDTC\TUBE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TUBE.OBJ goto error

echo [274/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\PRISM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRISM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\PRISM.CPP >> TC.RSP
if exist BUILDTC\PRISM.OBJ del BUILDTC\PRISM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRISM.OBJ goto error

echo [275/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\VOXEVOLU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VOXEVOLU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\VOXEVOLU.CPP >> TC.RSP
if exist BUILDTC\VOXEVOLU.OBJ del BUILDTC\VOXEVOLU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VOXEVOLU.OBJ goto error

echo [276/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POLBOUSO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLBOUSO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POLBOUSO.CPP >> TC.RSP
if exist BUILDTC\POLBOUSO.OBJ del BUILDTC\POLBOUSO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLBOUSO.OBJ goto error

echo [277/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOEO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOEO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOEO.CPP >> TC.RSP
if exist BUILDTC\POBOSOEO.OBJ del BUILDTC\POBOSOEO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOEO.OBJ goto error

echo [278/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSONP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSONP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSONP.CPP >> TC.RSP
if exist BUILDTC\POBOSONP.OBJ del BUILDTC\POBOSONP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSONP.OBJ goto error

echo [279/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOPR.CPP >> TC.RSP
if exist BUILDTC\POBOSOPR.OBJ del BUILDTC\POBOSOPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOPR.OBJ goto error

echo [280/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOGV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOGV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOGV.CPP >> TC.RSP
if exist BUILDTC\POBOSOGV.OBJ del BUILDTC\POBOSOGV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOGV.OBJ goto error

echo [281/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOVE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOVE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOVE.CPP >> TC.RSP
if exist BUILDTC\POBOSOVE.OBJ del BUILDTC\POBOSOVE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOVE.OBJ goto error

echo [282/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOTE.CPP >> TC.RSP
if exist BUILDTC\POBOSOTE.OBJ del BUILDTC\POBOSOTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOTE.OBJ goto error

echo [283/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOFG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOFG.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOFG.CPP >> TC.RSP
if exist BUILDTC\POBOSOFG.OBJ del BUILDTC\POBOSOFG.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOFG.OBJ goto error

echo [284/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSORE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSORE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSORE.CPP >> TC.RSP
if exist BUILDTC\POBOSORE.OBJ del BUILDTC\POBOSORE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSORE.OBJ goto error

echo [285/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\_POBOSTV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSTV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\_POBOSTV.CPP >> TC.RSP
if exist BUILDTC\_POBOSTV.OBJ del BUILDTC\_POBOSTV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSTV.OBJ goto error

echo [286/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\_POBSBTP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBSBTP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\_POBSBTP.CPP >> TC.RSP
if exist BUILDTC\_POBSBTP.OBJ del BUILDTC\_POBSBTP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBSBTP.OBJ goto error

echo [287/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\_POBOSVS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSVS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\_POBOSVS.CPP >> TC.RSP
if exist BUILDTC\_POBOSVS.OBJ del BUILDTC\_POBOSVS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSVS.OBJ goto error

echo [288/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOTS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOTS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOTS.CPP >> TC.RSP
if exist BUILDTC\POBOSOTS.OBJ del BUILDTC\POBOSOTS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOTS.OBJ goto error

echo [289/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSOE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSOE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSOE.CPP >> TC.RSP
if exist BUILDTC\_POBOSOE.OBJ del BUILDTC\_POBOSOE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSOE.OBJ goto error

echo [290/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSHE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSHE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSHE.CPP >> TC.RSP
if exist BUILDTC\_POBOSHE.OBJ del BUILDTC\_POBOSHE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSHE.OBJ goto error

echo [291/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSOL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSOL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSOL.CPP >> TC.RSP
if exist BUILDTC\_POBOSOL.OBJ del BUILDTC\_POBOSOL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSOL.OBJ goto error

echo [292/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSOF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSOF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSOF.CPP >> TC.RSP
if exist BUILDTC\_POBOSOF.OBJ del BUILDTC\_POBOSOF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSOF.OBJ goto error

echo [293/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBSNTS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBSNTS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBSNTS.CPP >> TC.RSP
if exist BUILDTC\_POBSNTS.OBJ del BUILDTC\_POBSNTS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBSNTS.OBJ goto error

echo [294/885] Compiling SRC\MAIN\V\T\GUI\CAMCONAQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAMCONAQ.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CAMCONAQ.CPP >> TC.RSP
if exist BUILDTC\CAMCONAQ.OBJ del BUILDTC\CAMCONAQ.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMCONAQ.OBJ goto error

echo [295/885] Compiling SRC\MAIN\V\T\GUI\CAMCONOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAMCONOR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CAMCONOR.CPP >> TC.RSP
if exist BUILDTC\CAMCONOR.OBJ del BUILDTC\CAMCONOR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMCONOR.OBJ goto error

echo [296/885] Compiling SRC\MAIN\V\T\GUI\CAMCONBL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAMCONBL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CAMCONBL.CPP >> TC.RSP
if exist BUILDTC\CAMCONBL.OBJ del BUILDTC\CAMCONBL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMCONBL.OBJ goto error

echo [297/885] Compiling SRC\MAIN\V\T\GUI\CACOGOEA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CACOGOEA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CACOGOEA.CPP >> TC.RSP
if exist BUILDTC\CACOGOEA.OBJ del BUILDTC\CACOGOEA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CACOGOEA.OBJ goto error

echo [298/885] Compiling SRC\MAIN\V\T\RENDER\TRACWORK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRACWORK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\TRACWORK.CPP >> TC.RSP
if exist BUILDTC\TRACWORK.OBJ del BUILDTC\TRACWORK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRACWORK.OBJ goto error

echo [299/885] Compiling SRC\MAIN\V\T\RENDER\SPHPOLCA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SPHPOLCA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SPHPOLCA.CPP >> TC.RSP
if exist BUILDTC\SPHPOLCA.OBJ del BUILDTC\SPHPOLCA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SPHPOLCA.OBJ goto error

echo [300/885] Compiling SRC\MAIN\V\T\RENDER\FRAMEBUF\FRGI2DDR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FRGI2DDR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\FRAMEBUF\FRGI2DDR.CPP >> TC.RSP
if exist BUILDTC\FRGI2DDR.OBJ del BUILDTC\FRGI2DDR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FRGI2DDR.OBJ goto error

echo [301/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\GIZ2DDRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GIZ2DDRL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\GIZ2DDRL.CPP >> TC.RSP
if exist BUILDTC\GIZ2DDRL.OBJ del BUILDTC\GIZ2DDRL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GIZ2DDRL.OBJ goto error

echo [302/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\GIZ2DPRO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GIZ2DPRO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\GIZ2DPRO.CPP >> TC.RSP
if exist BUILDTC\GIZ2DPRO.OBJ del BUILDTC\GIZ2DPRO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GIZ2DPRO.OBJ goto error

echo [303/885] Compiling SRC\MAIN\V\T\RENDER\HOMCLIPP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HOMCLIPP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\HOMCLIPP.CPP >> TC.RSP
if exist BUILDTC\HOMCLIPP.OBJ del BUILDTC\HOMCLIPP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HOMCLIPP.OBJ goto error

echo [304/885] Compiling SRC\MAIN\V\T\RENDER\THLINTES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\THLINTES.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\THLINTES.CPP >> TC.RSP
if exist BUILDTC\THLINTES.OBJ del BUILDTC\THLINTES.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\THLINTES.OBJ goto error

echo [305/885] Compiling SRC\MAIN\V\T\RENDER\CLSPLIPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLSPLIPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\CLSPLIPR.CPP >> TC.RSP
if exist BUILDTC\CLSPLIPR.OBJ del BUILDTC\CLSPLIPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLSPLIPR.OBJ goto error

echo [306/885] Compiling SRC\MAIN\V\T\RENDER\CUAROPBU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CUAROPBU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\CUAROPBU.CPP >> TC.RSP
if exist BUILDTC\CUAROPBU.OBJ del BUILDTC\CUAROPBU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CUAROPBU.OBJ goto error

echo [307/885] Compiling SRC\MAIN\V\T\RENDER\LABIMCAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LABIMCAC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\LABIMCAC.CPP >> TC.RSP
if exist BUILDTC\LABIMCAC.OBJ del BUILDTC\LABIMCAC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LABIMCAC.OBJ goto error

echo [308/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\GIZ3DDRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GIZ3DDRL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\GIZ3DDRL.CPP >> TC.RSP
if exist BUILDTC\GIZ3DDRL.OBJ del BUILDTC\GIZ3DDRL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GIZ3DDRL.OBJ goto error

echo [309/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\TRGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRGI3DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\TRGI3DPA.CPP >> TC.RSP
if exist BUILDTC\TRGI3DPA.OBJ del BUILDTC\TRGI3DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRGI3DPA.OBJ goto error

echo [310/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\LIGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LIGI3DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\LIGI3DPA.CPP >> TC.RSP
if exist BUILDTC\LIGI3DPA.OBJ del BUILDTC\LIGI3DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LIGI3DPA.OBJ goto error

echo [311/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\ROGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ROGI3DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\ROGI3DPA.CPP >> TC.RSP
if exist BUILDTC\ROGI3DPA.OBJ del BUILDTC\ROGI3DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ROGI3DPA.OBJ goto error

echo [312/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\SCGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCGI3DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\SCGI3DPA.CPP >> TC.RSP
if exist BUILDTC\SCGI3DPA.OBJ del BUILDTC\SCGI3DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCGI3DPA.OBJ goto error

echo [313/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\RFGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RFGI3DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\RFGI3DPA.CPP >> TC.RSP
if exist BUILDTC\RFGI3DPA.OBJ del BUILDTC\RFGI3DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RFGI3DPA.OBJ goto error

echo [314/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\IPGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IPGI3DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\IPGI3DPA.CPP >> TC.RSP
if exist BUILDTC\IPGI3DPA.OBJ del BUILDTC\IPGI3DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IPGI3DPA.OBJ goto error

echo [315/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\CCGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CCGI3DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\CCGI3DPA.CPP >> TC.RSP
if exist BUILDTC\CCGI3DPA.OBJ del BUILDTC\CCGI3DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CCGI3DPA.OBJ goto error

echo [316/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\RFGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RFGI2DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\RFGI2DPA.CPP >> TC.RSP
if exist BUILDTC\RFGI2DPA.OBJ del BUILDTC\RFGI2DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RFGI2DPA.OBJ goto error

echo [317/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\INGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INGI2DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\INGI2DPA.CPP >> TC.RSP
if exist BUILDTC\INGI2DPA.OBJ del BUILDTC\INGI2DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INGI2DPA.OBJ goto error

echo [318/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\ROGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ROGI2DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\ROGI2DPA.CPP >> TC.RSP
if exist BUILDTC\ROGI2DPA.OBJ del BUILDTC\ROGI2DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ROGI2DPA.OBJ goto error

echo [319/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\CCGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CCGI2DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\CCGI2DPA.CPP >> TC.RSP
if exist BUILDTC\CCGI2DPA.OBJ del BUILDTC\CCGI2DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CCGI2DPA.OBJ goto error

echo [320/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\SCGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCGI2DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\SCGI2DPA.CPP >> TC.RSP
if exist BUILDTC\SCGI2DPA.OBJ del BUILDTC\SCGI2DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCGI2DPA.OBJ goto error

echo [321/885] Compiling SRC\MAIN\V\T\RENDER\GIZMO\TRGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRGI2DPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GIZMO\TRGI2DPA.CPP >> TC.RSP
if exist BUILDTC\TRGI2DPA.OBJ del BUILDTC\TRGI2DPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRGI2DPA.OBJ goto error

echo [322/885] Compiling SRC\MAIN\V\T\RENDER\VIEWPORT\VIDECPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIDECPAI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\VIEWPORT\VIDECPAI.CPP >> TC.RSP
if exist BUILDTC\VIDECPAI.OBJ del BUILDTC\VIDECPAI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIDECPAI.OBJ goto error

echo [323/885] Compiling SRC\MAIN\V\T\RENDER\FEEDBACK\PRMOPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRMOPAIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\FEEDBACK\PRMOPAIN.CPP >> TC.RSP
if exist BUILDTC\PRMOPAIN.OBJ del BUILDTC\PRMOPAIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRMOPAIN.OBJ goto error

echo [324/885] Compiling SRC\MAIN\V\T\RENDER\TRARBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRARBUIL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\TRARBUIL.CPP >> TC.RSP
if exist BUILDTC\TRARBUIL.OBJ del BUILDTC\TRARBUIL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRARBUIL.OBJ goto error

echo [325/885] Compiling SRC\MAIN\V\T\RENDER\CAVOPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAVOPAIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\CAVOPAIN.CPP >> TC.RSP
if exist BUILDTC\CAVOPAIN.OBJ del BUILDTC\CAVOPAIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAVOPAIN.OBJ goto error

echo [326/885] Compiling SRC\MAIN\V\T\RENDER\BOBOPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BOBOPAIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\BOBOPAIN.CPP >> TC.RSP
if exist BUILDTC\BOBOPAIN.OBJ del BUILDTC\BOBOPAIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BOBOPAIN.OBJ goto error

echo [327/885] Compiling SRC\MAIN\V\T\RENDER\MAAXPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MAAXPAIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\MAAXPAIN.CPP >> TC.RSP
if exist BUILDTC\MAAXPAIN.OBJ del BUILDTC\MAAXPAIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MAAXPAIN.OBJ goto error

echo [328/885] Compiling SRC\MAIN\V\T\RENDER\SELECORN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SELECORN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SELECORN.CPP >> TC.RSP
if exist BUILDTC\SELECORN.OBJ del BUILDTC\SELECORN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SELECORN.OBJ goto error

echo [329/885] Compiling SRC\MAIN\V\T\RENDER\VISUANAL\PEWHWIPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PEWHWIPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\VISUANAL\PEWHWIPA.CPP >> TC.RSP
if exist BUILDTC\PEWHWIPA.OBJ del BUILDTC\PEWHWIPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PEWHWIPA.OBJ goto error

echo [330/885] Compiling SRC\MAIN\V\T\RENDER\POBSDHPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBSDHPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\POBSDHPA.CPP >> TC.RSP
if exist BUILDTC\POBSDHPA.OBJ del BUILDTC\POBSDHPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBSDHPA.OBJ goto error

echo [331/885] Compiling SRC\MAIN\V\T\RENDER\MESHNOLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MESHNOLI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\MESHNOLI.CPP >> TC.RSP
if exist BUILDTC\MESHNOLI.OBJ del BUILDTC\MESHNOLI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MESHNOLI.OBJ goto error

echo [332/885] Compiling SRC\MAIN\V\T\RENDER\TORUSPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TORUSPAI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\TORUSPAI.CPP >> TC.RSP
if exist BUILDTC\TORUSPAI.OBJ del BUILDTC\TORUSPAI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TORUSPAI.OBJ goto error

echo [333/885] Compiling SRC\MAIN\V\T\RENDER\PACUPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PACUPAIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\PACUPAIN.CPP >> TC.RSP
if exist BUILDTC\PACUPAIN.OBJ del BUILDTC\PACUPAIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PACUPAIN.OBJ goto error

echo [334/885] Compiling SRC\MAIN\V\T\RENDER\POBSSHAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBSSHAD.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\POBSSHAD.CPP >> TC.RSP
if exist BUILDTC\POBSSHAD.OBJ del BUILDTC\POBSSHAD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBSSHAD.OBJ goto error

echo [335/885] Compiling SRC\MAIN\V\T\RENDER\LAIMCOMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LAIMCOMP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\LAIMCOMP.CPP >> TC.RSP
if exist BUILDTC\LAIMCOMP.OBJ del BUILDTC\LAIMCOMP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LAIMCOMP.OBJ goto error

echo [336/885] Compiling SRC\MAIN\V\T\RENDER\STEREO\STERCHAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STERCHAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\STEREO\STERCHAN.CPP >> TC.RSP
if exist BUILDTC\STERCHAN.OBJ del BUILDTC\STERCHAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STERCHAN.OBJ goto error

echo [337/885] Compiling SRC\MAIN\V\T\RENDER\STEREO\STEANAMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STEANAMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\STEREO\STEANAMO.CPP >> TC.RSP
if exist BUILDTC\STEANAMO.OBJ del BUILDTC\STEANAMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STEANAMO.OBJ goto error

echo [338/885] Compiling SRC\MAIN\V\T\RENDER\STEREO\STWISCHE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STWISCHE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\STEREO\STWISCHE.CPP >> TC.RSP
if exist BUILDTC\STWISCHE.OBJ del BUILDTC\STWISCHE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STWISCHE.OBJ goto error

echo [339/885] Compiling SRC\MAIN\V\T\RENDER\STEREO\AUSTPARA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AUSTPARA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\STEREO\AUSTPARA.CPP >> TC.RSP
if exist BUILDTC\AUSTPARA.OBJ del BUILDTC\AUSTPARA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AUSTPARA.OBJ goto error

echo [340/885] Compiling SRC\MAIN\V\T\RENDER\GEOTESSE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GEOTESSE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GEOTESSE.CPP >> TC.RSP
if exist BUILDTC\GEOTESSE.OBJ del BUILDTC\GEOTESSE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GEOTESSE.OBJ goto error

echo [341/885] Compiling SRC\MAIN\V\T\RENDER\POBSDPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBSDPAI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\POBSDPAI.CPP >> TC.RSP
if exist BUILDTC\POBSDPAI.OBJ del BUILDTC\POBSDPAI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBSDPAI.OBJ goto error

echo [342/885] Compiling SRC\MAIN\V\T\RENDER\PO2DPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PO2DPAIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\PO2DPAIN.CPP >> TC.RSP
if exist BUILDTC\PO2DPAIN.OBJ del BUILDTC\PO2DPAIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PO2DPAIN.OBJ goto error

echo [343/885] Compiling SRC\MAIN\V\T\RENDER\RGBCPPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGBCPPAI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RGBCPPAI.CPP >> TC.RSP
if exist BUILDTC\RGBCPPAI.OBJ del BUILDTC\RGBCPPAI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGBCPPAI.OBJ goto error

echo [344/885] Compiling SRC\MAIN\V\T\RENDER\MEPLBAPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MEPLBAPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\MEPLBAPA.CPP >> TC.RSP
if exist BUILDTC\MEPLBAPA.OBJ del BUILDTC\MEPLBAPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MEPLBAPA.OBJ goto error

echo [345/885] Compiling SRC\MAIN\V\T\RENDER\MD2FRBUI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MD2FRBUI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\MD2FRBUI.CPP >> TC.RSP
if exist BUILDTC\MD2FRBUI.OBJ del BUILDTC\MD2FRBUI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MD2FRBUI.OBJ goto error

echo [346/885] Compiling SRC\MAIN\V\T\FIXTURES\SICOSAMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SICOSAMP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\FIXTURES\SICOSAMP.CPP >> TC.RSP
if exist BUILDTC\SICOSAMP.OBJ del BUILDTC\SICOSAMP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SICOSAMP.OBJ goto error

echo [347/885] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\DEPBUFEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DEPBUFEN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RAYTRACI\DEPBUFEN.CPP >> TC.RSP
if exist BUILDTC\DEPBUFEN.OBJ del BUILDTC\DEPBUFEN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DEPBUFEN.OBJ goto error

echo [348/885] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\PARARAYT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PARARAYT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RAYTRACI\PARARAYT.CPP >> TC.RSP
if exist BUILDTC\PARARAYT.OBJ del BUILDTC\PARARAYT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PARARAYT.OBJ goto error

echo [349/885] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\RASTILAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RASTILAR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RAYTRACI\RASTILAR.CPP >> TC.RSP
if exist BUILDTC\RASTILAR.OBJ del BUILDTC\RASTILAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RASTILAR.OBJ goto error

echo [350/885] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\RASTILGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RASTILGE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RAYTRACI\RASTILGE.CPP >> TC.RSP
if exist BUILDTC\RASTILGE.OBJ del BUILDTC\RASTILGE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RASTILGE.OBJ goto error

echo [351/885] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\SIMPRAYT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SIMPRAYT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RAYTRACI\SIMPRAYT.CPP >> TC.RSP
if exist BUILDTC\SIMPRAYT.OBJ del BUILDTC\SIMPRAYT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SIMPRAYT.OBJ goto error

echo [352/885] Compiling SRC\MAIN\V\T\RENDER\AUTSTEGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AUTSTEGE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\AUTSTEGE.CPP >> TC.RSP
if exist BUILDTC\AUTSTEGE.OBJ del BUILDTC\AUTSTEGE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AUTSTEGE.OBJ goto error

echo [353/885] Compiling SRC\MAIN\V\T\RENDER\HIDDLINE\HIDLINRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HIDLINRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\HIDDLINE\HIDLINRE.CPP >> TC.RSP
if exist BUILDTC\HIDLINRE.OBJ del BUILDTC\HIDLINRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HIDLINRE.OBJ goto error

echo [354/885] Compiling SRC\MAIN\V\T\RENDER\HIDDSURF\HIDSURRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HIDSURRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\HIDDSURF\HIDSURRE.CPP >> TC.RSP
if exist BUILDTC\HIDSURRE.OBJ del BUILDTC\HIDSURRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HIDSURRE.OBJ goto error

echo [355/885] Compiling SRC\MAIN\V\T\RENDER\DITHERIN\COLRCUBE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COLRCUBE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DITHERIN\COLRCUBE.CPP >> TC.RSP
if exist BUILDTC\COLRCUBE.OBJ del BUILDTC\COLRCUBE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COLRCUBE.OBJ goto error

echo [356/885] Compiling SRC\MAIN\V\T\RENDER\DITHERIN\DITHERIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DITHERIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DITHERIN\DITHERIN.CPP >> TC.RSP
if exist BUILDTC\DITHERIN.OBJ del BUILDTC\DITHERIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DITHERIN.OBJ goto error

echo [357/885] Compiling SRC\MAIN\V\T\RENDER\RASTER\RASTER2D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RASTER2D.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RASTER\RASTER2D.CPP >> TC.RSP
if exist BUILDTC\RASTER2D.OBJ del BUILDTC\RASTER2D.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RASTER2D.OBJ goto error

echo [358/885] Compiling SRC\MAIN\V\T\RENDER\RASTER\VGATSDMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VGATSDMP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RASTER\VGATSDMP.CPP >> TC.RSP
if exist BUILDTC\VGATSDMP.OBJ del BUILDTC\VGATSDMP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VGATSDMP.OBJ goto error

echo [359/885] Compiling SRC\MAIN\V\T\RENDER\RASTER\POLSCACO\POLBOXCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLBOXCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RASTER\POLSCACO\POLBOXCL.CPP >> TC.RSP
if exist BUILDTC\POLBOXCL.OBJ del BUILDTC\POLBOXCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLBOXCL.OBJ goto error

echo [360/885] Compiling SRC\MAIN\V\T\RENDER\RASTER\POLSCACO\POLRASCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLRASCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RASTER\POLSCACO\POLRASCO.CPP >> TC.RSP
if exist BUILDTC\POLRASCO.OBJ del BUILDTC\POLRASCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLRASCO.OBJ goto error

echo [361/885] Compiling SRC\MAIN\V\T\RENDER\RASTER\POLSCACO\POLSCACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLSCACO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RASTER\POLSCACO\POLSCACO.CPP >> TC.RSP
if exist BUILDTC\POLSCACO.OBJ del BUILDTC\POLSCACO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLSCACO.OBJ goto error

echo [362/885] Compiling SRC\MAIN\V\T\RENDER\HIDDLINE\WIREREND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIREREND.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\HIDDLINE\WIREREND.CPP >> TC.RSP
if exist BUILDTC\WIREREND.OBJ del BUILDTC\WIREREND.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIREREND.OBJ goto error

echo [363/885] Compiling SRC\MAIN\V\T\RENDER\POBOSODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSODE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\POBOSODE.CPP >> TC.RSP
if exist BUILDTC\POBOSODE.OBJ del BUILDTC\POBOSODE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSODE.OBJ goto error

echo [364/885] Compiling SRC\MAIN\V\T\RENDER\SHADERS\CPTESACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CPTESACO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SHADERS\CPTESACO.CPP >> TC.RSP
if exist BUILDTC\CPTESACO.OBJ del BUILDTC\CPTESACO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CPTESACO.OBJ goto error

echo [365/885] Compiling SRC\MAIN\V\T\RENDER\SHADERS\LIGHSHAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LIGHSHAD.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SHADERS\LIGHSHAD.CPP >> TC.RSP
if exist BUILDTC\LIGHSHAD.OBJ del BUILDTC\LIGHSHAD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LIGHSHAD.OBJ goto error

echo [366/885] Compiling SRC\MAIN\V\T\RENDER\SHADERS\CONSSHAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CONSSHAD.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SHADERS\CONSSHAD.CPP >> TC.RSP
if exist BUILDTC\CONSSHAD.OBJ del BUILDTC\CONSSHAD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CONSSHAD.OBJ goto error

echo [367/885] Compiling SRC\MAIN\V\T\RENDER\SHADERS\CONTEXSH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CONTEXSH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SHADERS\CONTEXSH.CPP >> TC.RSP
if exist BUILDTC\CONTEXSH.OBJ del BUILDTC\CONTEXSH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CONTEXSH.OBJ goto error

echo [368/885] Compiling SRC\MAIN\V\T\RENDER\SHADERS\COOTORSH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COOTORSH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SHADERS\COOTORSH.CPP >> TC.RSP
if exist BUILDTC\COOTORSH.OBJ del BUILDTC\COOTORSH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COOTORSH.OBJ goto error

echo [369/885] Compiling SRC\MAIN\V\T\RENDER\SHADERS\SHADSELE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHADSELE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SHADERS\SHADSELE.CPP >> TC.RSP
if exist BUILDTC\SHADSELE.OBJ del BUILDTC\SHADSELE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHADSELE.OBJ goto error

echo [370/885] Compiling SRC\MAIN\V\T\RENDER\ILLUMINA\CONAMBPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CONAMBPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\ILLUMINA\CONAMBPR.CPP >> TC.RSP
if exist BUILDTC\CONAMBPR.OBJ del BUILDTC\CONAMBPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CONAMBPR.OBJ goto error

echo [371/885] Compiling SRC\MAIN\V\T\RENDER\ILLUMINA\INDILLCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INDILLCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\ILLUMINA\INDILLCO.CPP >> TC.RSP
if exist BUILDTC\INDILLCO.OBJ del BUILDTC\INDILLCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INDILLCO.OBJ goto error

echo [372/885] Compiling SRC\MAIN\V\T\RENDER\ILLUMINA\INDILLSE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INDILLSE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\ILLUMINA\INDILLSE.CPP >> TC.RSP
if exist BUILDTC\INDILLSE.OBJ del BUILDTC\INDILLSE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INDILLSE.OBJ goto error

echo [373/885] Compiling SRC\MAIN\V\T\RENDER\ILLUMINA\NOINILPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NOINILPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\ILLUMINA\NOINILPR.CPP >> TC.RSP
if exist BUILDTC\NOINILPR.OBJ del BUILDTC\NOINILPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NOINILPR.OBJ goto error

echo [374/885] Compiling SRC\MAIN\V\T\IO\FPERSELM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FPERSELM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\FPERSELM.CPP >> TC.RSP
if exist BUILDTC\FPERSELM.OBJ del BUILDTC\FPERSELM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FPERSELM.OBJ goto error

echo [375/885] Compiling SRC\MAIN\V\T\IO\PERSELEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PERSELEM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\PERSELEM.CPP >> TC.RSP
if exist BUILDTC\PERSELEM.OBJ del BUILDTC\PERSELEM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PERSELEM.OBJ goto error

echo [376/885] Compiling SRC\MAIN\V\T\IO\PERSLABL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PERSLABL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\PERSLABL.CPP >> TC.RSP
if exist BUILDTC\PERSLABL.OBJ del BUILDTC\PERSLABL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PERSLABL.OBJ goto error

echo [377/885] Compiling SRC\MAIN\V\T\IO\PEREVENT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PEREVENT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\PEREVENT.CPP >> TC.RSP
if exist BUILDTC\PEREVENT.OBJ del BUILDTC\PEREVENT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PEREVENT.OBJ goto error

echo [378/885] Compiling SRC\MAIN\V\T\IO\PEREVSNK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PEREVSNK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\PEREVSNK.CPP >> TC.RSP
if exist BUILDTC\PEREVSNK.OBJ del BUILDTC\PEREVSNK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PEREVSNK.OBJ goto error

echo [379/885] Compiling SRC\MAIN\V\T\IO\MONPEREL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MONPEREL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\MONPEREL.CPP >> TC.RSP
if exist BUILDTC\MONPEREL.OBJ del BUILDTC\MONPEREL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MONPEREL.OBJ goto error

echo [380/885] Compiling SRC\MAIN\V\T\IO\RBPEVSNK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RBPEVSNK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\RBPEVSNK.CPP >> TC.RSP
if exist BUILDTC\RBPEVSNK.OBJ del BUILDTC\RBPEVSNK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RBPEVSNK.OBJ goto error

echo [381/885] Compiling SRC\MAIN\V\T\IO\FILELOCA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILELOCA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\FILELOCA.CPP >> TC.RSP
if exist BUILDTC\FILELOCA.OBJ del BUILDTC\FILELOCA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILELOCA.OBJ goto error

echo [382/885] Compiling SRC\MAIN\V\T\IO\GZIPEREL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GZIPEREL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GZIPEREL.CPP >> TC.RSP
if exist BUILDTC\GZIPEREL.OBJ del BUILDTC\GZIPEREL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GZIPEREL.OBJ goto error

echo [383/885] Compiling SRC\MAIN\V\T\IO\WRAPPER\FILUNCWR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILUNCWR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\WRAPPER\FILUNCWR.CPP >> TC.RSP
if exist BUILDTC\FILUNCWR.OBJ del BUILDTC\FILUNCWR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILUNCWR.OBJ goto error

echo [384/885] Compiling SRC\MAIN\V\T\IO\WRAPPER\PIPINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIPINPST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\WRAPPER\PIPINPST.CPP >> TC.RSP
if exist BUILDTC\PIPINPST.OBJ del BUILDTC\PIPINPST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIPINPST.OBJ goto error

echo [385/885] Compiling SRC\MAIN\V\T\IO\WRAPPER\PIPOUTST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIPOUTST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\WRAPPER\PIPOUTST.CPP >> TC.RSP
if exist BUILDTC\PIPOUTST.OBJ del BUILDTC\PIPOUTST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIPOUTST.OBJ goto error

echo [386/885] Compiling SRC\MAIN\V\T\IO\WRAPPER\MAT2X2PR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MAT2X2PR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\WRAPPER\MAT2X2PR.CPP >> TC.RSP
if exist BUILDTC\MAT2X2PR.OBJ del BUILDTC\MAT2X2PR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MAT2X2PR.OBJ goto error

echo [387/885] Compiling SRC\MAIN\V\T\IO\WRAPPER\VEC3DPRI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VEC3DPRI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\WRAPPER\VEC3DPRI.CPP >> TC.RSP
if exist BUILDTC\VEC3DPRI.OBJ del BUILDTC\VEC3DPRI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VEC3DPRI.OBJ goto error

echo [388/885] Compiling SRC\MAIN\V\T\IO\GUI\DIALPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DIALPERS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GUI\DIALPERS.CPP >> TC.RSP
if exist BUILDTC\DIALPERS.OBJ del BUILDTC\DIALPERS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DIALPERS.OBJ goto error

echo [389/885] Compiling SRC\MAIN\V\T\IO\GUI\GUIPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUIPERS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GUI\GUIPERS.CPP >> TC.RSP
if exist BUILDTC\GUIPERS.OBJ del BUILDTC\GUIPERS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUIPERS.OBJ goto error

echo [390/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\ENVIPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ENVIPERS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\ENVIPERS.CPP >> TC.RSP
if exist BUILDTC\ENVIPERS.OBJ del BUILDTC\ENVIPERS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ENVIPERS.OBJ goto error

echo [391/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\WRITEOBJ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRITEOBJ.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\OBJ\WRITEOBJ.CPP >> TC.RSP
if exist BUILDTC\WRITEOBJ.OBJ del BUILDTC\WRITEOBJ.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRITEOBJ.OBJ goto error

echo [392/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\GTS\WRITEGTS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRITEGTS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\GTS\WRITEGTS.CPP >> TC.RSP
if exist BUILDTC\WRITEGTS.OBJ del BUILDTC\WRITEGTS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRITEGTS.OBJ goto error

echo [393/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VTK\WRITEVTK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRITEVTK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VTK\WRITEVTK.CPP >> TC.RSP
if exist BUILDTC\WRITEVTK.OBJ del BUILDTC\WRITEVTK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRITEVTK.OBJ goto error

echo [394/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\READEOBJ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\READEOBJ.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\OBJ\READEOBJ.CPP >> TC.RSP
if exist BUILDTC\READEOBJ.OBJ del BUILDTC\READEOBJ.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\READEOBJ.OBJ goto error

echo [395/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PLY\READEPLY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\READEPLY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\PLY\READEPLY.CPP >> TC.RSP
if exist BUILDTC\READEPLY.OBJ del BUILDTC\READEPLY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\READEPLY.OBJ goto error

echo [396/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PLY\REAPLYRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\REAPLYRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\PLY\REAPLYRE.CPP >> TC.RSP
if exist BUILDTC\REAPLYRE.OBJ del BUILDTC\REAPLYRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\REAPLYRE.OBJ goto error

echo [397/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJLIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_ROBJLIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJLIN.CPP >> TC.RSP
if exist BUILDTC\_ROBJLIN.OBJ del BUILDTC\_ROBJLIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_ROBJLIN.OBJ goto error

echo [398/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJMAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_ROBJMAT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJMAT.CPP >> TC.RSP
if exist BUILDTC\_ROBJMAT.OBJ del BUILDTC\_ROBJMAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_ROBJMAT.OBJ goto error

echo [399/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJMES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_ROBJMES.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJMES.CPP >> TC.RSP
if exist BUILDTC\_ROBJMES.OBJ del BUILDTC\_ROBJMES.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_ROBJMES.OBJ goto error

echo [400/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJVER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_ROBJVER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJVER.CPP >> TC.RSP
if exist BUILDTC\_ROBJVER.OBJ del BUILDTC\_ROBJVER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_ROBJVER.OBJ goto error

echo [401/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PLY\_RPLYHEA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_RPLYHEA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\PLY\_RPLYHEA.CPP >> TC.RSP
if exist BUILDTC\_RPLYHEA.OBJ del BUILDTC\_RPLYHEA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_RPLYHEA.OBJ goto error

echo [402/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PLY\_RPLYREC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_RPLYREC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\PLY\_RPLYREC.CPP >> TC.RSP
if exist BUILDTC\_RPLYREC.OBJ del BUILDTC\_RPLYREC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_RPLYREC.OBJ goto error

echo [403/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MD2PERSI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MD2PERSI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MD2PERSI.CPP >> TC.RSP
if exist BUILDTC\MD2PERSI.OBJ del BUILDTC\MD2PERSI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MD2PERSI.OBJ goto error

echo [404/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\READ3DS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\READ3DS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\READ3DS.CPP >> TC.RSP
if exist BUILDTC\READ3DS.OBJ del BUILDTC\READ3DS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\READ3DS.OBJ goto error

echo [405/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSCHK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_R3DSCHK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSCHK.CPP >> TC.RSP
if exist BUILDTC\_R3DSCHK.OBJ del BUILDTC\_R3DSCHK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_R3DSCHK.OBJ goto error

echo [406/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSMAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_R3DSMAT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSMAT.CPP >> TC.RSP
if exist BUILDTC\_R3DSMAT.OBJ del BUILDTC\_R3DSMAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_R3DSMAT.OBJ goto error

echo [407/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSMAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_R3DSMAP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSMAP.CPP >> TC.RSP
if exist BUILDTC\_R3DSMAP.OBJ del BUILDTC\_R3DSMAP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_R3DSMAP.OBJ goto error

echo [408/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSMSH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_R3DSMSH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSMSH.CPP >> TC.RSP
if exist BUILDTC\_R3DSMSH.OBJ del BUILDTC\_R3DSMSH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_R3DSMSH.OBJ goto error

echo [409/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MIT\REAMITSC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\REAMITSC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MIT\REAMITSC.CPP >> TC.RSP
if exist BUILDTC\REAMITSC.OBJ del BUILDTC\REAMITSC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\REAMITSC.OBJ goto error

echo [410/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFCOLOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFCOLOR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFCOLOR.CPP >> TC.RSP
if exist BUILDTC\MGFCOLOR.OBJ del BUILDTC\MGFCOLOR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFCOLOR.OBJ goto error

echo [411/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFERROR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFERROR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFERROR.CPP >> TC.RSP
if exist BUILDTC\MGFERROR.OBJ del BUILDTC\MGFERROR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFERROR.OBJ goto error

echo [412/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFIINRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFIINRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFIINRE.CPP >> TC.RSP
if exist BUILDTC\MGFIINRE.OBJ del BUILDTC\MGFIINRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFIINRE.OBJ goto error

echo [413/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFINCRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFINCRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFINCRE.CPP >> TC.RSP
if exist BUILDTC\MGFINCRE.OBJ del BUILDTC\MGFINCRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFINCRE.OBJ goto error

echo [414/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFMATER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATER.CPP >> TC.RSP
if exist BUILDTC\MGFMATER.OBJ del BUILDTC\MGFMATER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFMATER.OBJ goto error

echo [415/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFMATCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATCO.CPP >> TC.RSP
if exist BUILDTC\MGFMATCO.OBJ del BUILDTC\MGFMATCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFMATCO.OBJ goto error

echo [416/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATC1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFMATC1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATC1.CPP >> TC.RSP
if exist BUILDTC\MGFMATC1.OBJ del BUILDTC\MGFMATC1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFMATC1.OBJ goto error

echo [417/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFMATDE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATDE.CPP >> TC.RSP
if exist BUILDTC\MGFMATDE.OBJ del BUILDTC\MGFMATDE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFMATDE.OBJ goto error

echo [418/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFREADE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFREADE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFREADE.CPP >> TC.RSP
if exist BUILDTC\MGFREADE.OBJ del BUILDTC\MGFREADE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFREADE.OBJ goto error

echo [419/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFREACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFREACO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFREACO.CPP >> TC.RSP
if exist BUILDTC\MGFREACO.OBJ del BUILDTC\MGFREACO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFREACO.OBJ goto error

echo [420/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGBOFAEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGBOFAEM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGBOFAEM.CPP >> TC.RSP
if exist BUILDTC\MGBOFAEM.OBJ del BUILDTC\MGBOFAEM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGBOFAEM.OBJ goto error

echo [421/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGCOENSU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGCOENSU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGCOENSU.CPP >> TC.RSP
if exist BUILDTC\MGCOENSU.OBJ del BUILDTC\MGCOENSU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGCOENSU.OBJ goto error

echo [422/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFCOLRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFCOLRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFCOLRE.CPP >> TC.RSP
if exist BUILDTC\MGFCOLRE.OBJ del BUILDTC\MGFCOLRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFCOLRE.OBJ goto error

echo [423/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFENTIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFENTIT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFENTIT.CPP >> TC.RSP
if exist BUILDTC\MGFENTIT.OBJ del BUILDTC\MGFENTIT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFENTIT.OBJ goto error

echo [424/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFENTCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFENTCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFENTCO.CPP >> TC.RSP
if exist BUILDTC\MGFENTCO.OBJ del BUILDTC\MGFENTCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFENTCO.OBJ goto error

echo [425/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFGEOAS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFGEOAS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFGEOAS.CPP >> TC.RSP
if exist BUILDTC\MGFGEOAS.OBJ del BUILDTC\MGFGEOAS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFGEOAS.OBJ goto error

echo [426/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFINPUT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFINPUT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFINPUT.CPP >> TC.RSP
if exist BUILDTC\MGFINPUT.OBJ del BUILDTC\MGFINPUT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFINPUT.OBJ goto error

echo [427/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFINPST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFINPST.CPP >> TC.RSP
if exist BUILDTC\MGFINPST.OBJ del BUILDTC\MGFINPST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFINPST.OBJ goto error

echo [428/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATC2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFMATC2.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATC2.CPP >> TC.RSP
if exist BUILDTC\MGFMATC2.OBJ del BUILDTC\MGFMATC2.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFMATC2.OBJ goto error

echo [429/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGMAENSU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGMAENSU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGMAENSU.CPP >> TC.RSP
if exist BUILDTC\MGMAENSU.OBJ del BUILDTC\MGMAENSU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGMAENSU.OBJ goto error

echo [430/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFMATRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATRE.CPP >> TC.RSP
if exist BUILDTC\MGFMATRE.OBJ del BUILDTC\MGFMATRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFMATRE.OBJ goto error

echo [431/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATSE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFMATSE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATSE.CPP >> TC.RSP
if exist BUILDTC\MGFMATSE.OBJ del BUILDTC\MGFMATSE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFMATSE.OBJ goto error

echo [432/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFOBJCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFOBJCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFOBJCO.CPP >> TC.RSP
if exist BUILDTC\MGFOBJCO.OBJ del BUILDTC\MGFOBJCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFOBJCO.OBJ goto error

echo [433/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGOBNASU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGOBNASU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGOBNASU.CPP >> TC.RSP
if exist BUILDTC\MGOBNASU.OBJ del BUILDTC\MGOBNASU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGOBNASU.OBJ goto error

echo [434/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFREAST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFREAST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFREAST.CPP >> TC.RSP
if exist BUILDTC\MGFREAST.OBJ del BUILDTC\MGFREAST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFREAST.OBJ goto error

echo [435/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGSUNOMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGSUNOMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGSUNOMO.CPP >> TC.RSP
if exist BUILDTC\MGSUNOMO.OBJ del BUILDTC\MGSUNOMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGSUNOMO.OBJ goto error

echo [436/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTESMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFTESMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTESMA.CPP >> TC.RSP
if exist BUILDTC\MGFTESMA.OBJ del BUILDTC\MGFTESMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFTESMA.OBJ goto error

echo [437/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTOKVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFTOKVA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTOKVA.CPP >> TC.RSP
if exist BUILDTC\MGFTOKVA.OBJ del BUILDTC\MGFTOKVA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFTOKVA.OBJ goto error

echo [438/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRANS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFTRANS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRANS.CPP >> TC.RSP
if exist BUILDTC\MGFTRANS.OBJ del BUILDTC\MGFTRANS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFTRANS.OBJ goto error

echo [439/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRAAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFTRAAR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRAAR.CPP >> TC.RSP
if exist BUILDTC\MGFTRAAR.OBJ del BUILDTC\MGFTRAAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFTRAAR.OBJ goto error

echo [440/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGTRARDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGTRARDI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGTRARDI.CPP >> TC.RSP
if exist BUILDTC\MGTRARDI.OBJ del BUILDTC\MGTRARDI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGTRARDI.OBJ goto error

echo [441/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFTRACO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRACO.CPP >> TC.RSP
if exist BUILDTC\MGFTRACO.OBJ del BUILDTC\MGFTRACO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFTRACO.OBJ goto error

echo [442/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRAST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFTRAST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRAST.CPP >> TC.RSP
if exist BUILDTC\MGFTRAST.OBJ del BUILDTC\MGFTRAST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFTRAST.OBJ goto error

echo [443/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRASU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFTRASU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRASU.CPP >> TC.RSP
if exist BUILDTC\MGFTRASU.OBJ del BUILDTC\MGFTRASU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFTRASU.OBJ goto error

echo [444/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFVERCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFVERCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFVERCO.CPP >> TC.RSP
if exist BUILDTC\MGFVERCO.OBJ del BUILDTC\MGFVERCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFVERCO.OBJ goto error

echo [445/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGVEFAES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGVEFAES.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGVEFAES.CPP >> TC.RSP
if exist BUILDTC\MGVEFAES.OBJ del BUILDTC\MGVEFAES.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGVEFAES.OBJ goto error

echo [446/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFVERRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGFVERRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFVERRE.CPP >> TC.RSP
if exist BUILDTC\MGFVERRE.OBJ del BUILDTC\MGFVERRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGFVERRE.OBJ goto error

echo [447/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGVIPRTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MGVIPRTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGVIPRTE.CPP >> TC.RSP
if exist BUILDTC\MGVIPRTE.OBJ del BUILDTC\MGVIPRTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MGVIPRTE.OBJ goto error

echo [448/885] Compiling SRC\MAIN\V\T\IO\IMAGE\IMAGPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMAGPERS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\IMAGPERS.CPP >> TC.RSP
if exist BUILDTC\IMAGPERS.OBJ del BUILDTC\IMAGPERS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMAGPERS.OBJ goto error

echo [449/885] Compiling SRC\MAIN\V\T\IO\IMAGE\IMAGPRGB.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMAGPRGB.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\IMAGPRGB.CPP >> TC.RSP
if exist BUILDTC\IMAGPRGB.OBJ del BUILDTC\IMAGPRGB.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMAGPRGB.OBJ goto error

echo [450/885] Compiling SRC\MAIN\V\T\IO\IMAGE\IMAGPTAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMAGPTAR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\IMAGPTAR.CPP >> TC.RSP
if exist BUILDTC\IMAGPTAR.OBJ del BUILDTC\IMAGPTAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMAGPTAR.OBJ goto error

echo [451/885] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\TEXTUTIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TEXTUTIL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOLITEXT\TEXTUTIL.CPP >> TC.RSP
if exist BUILDTC\TEXTUTIL.OBJ del BUILDTC\TEXTUTIL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TEXTUTIL.OBJ goto error

echo [452/885] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\FROM2D\CORGIMHU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CORGIMHU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOLITEXT\FROM2D\CORGIMHU.CPP >> TC.RSP
if exist BUILDTC\CORGIMHU.OBJ del BUILDTC\CORGIMHU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CORGIMHU.OBJ goto error

echo [453/885] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\FROM2D\IMAGTEXT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMAGTEXT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOLITEXT\FROM2D\IMAGTEXT.CPP >> TC.RSP
if exist BUILDTC\IMAGTEXT.OBJ del BUILDTC\IMAGTEXT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMAGTEXT.OBJ goto error

echo [454/885] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\FROM2D\SOTECOMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOTECOMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOLITEXT\FROM2D\SOTECOMA.CPP >> TC.RSP
if exist BUILDTC\SOTECOMA.OBJ del BUILDTC\SOTECOMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOTECOMA.OBJ goto error

echo [455/885] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\PROCEDUR\BUMTEXFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BUMTEXFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOLITEXT\PROCEDUR\BUMTEXFI.CPP >> TC.RSP
if exist BUILDTC\BUMTEXFI.OBJ del BUILDTC\BUMTEXFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BUMTEXFI.OBJ goto error

echo [456/885] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\PROCEDUR\COLTEXFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COLTEXFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOLITEXT\PROCEDUR\COLTEXFI.CPP >> TC.RSP
if exist BUILDTC\COLTEXFI.OBJ del BUILDTC\COLTEXFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COLTEXFI.OBJ goto error

echo [457/885] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\PROCEDUR\PROCNOIS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PROCNOIS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOLITEXT\PROCEDUR\PROCNOIS.CPP >> TC.RSP
if exist BUILDTC\PROCNOIS.OBJ del BUILDTC\PROCNOIS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PROCNOIS.OBJ goto error

echo [458/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBPIXEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGBPIXEL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\RGBPIXEL.CPP >> TC.RSP
if exist BUILDTC\RGBPIXEL.OBJ del BUILDTC\RGBPIXEL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGBPIXEL.OBJ goto error

echo [459/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBAPIXE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGBAPIXE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\RGBAPIXE.CPP >> TC.RSP
if exist BUILDTC\RGBAPIXE.OBJ del BUILDTC\RGBAPIXE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGBAPIXE.OBJ goto error

echo [460/885] Compiling SRC\MAIN\V\T\MEDIA\SHAPDESC\SHAPDESC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHAPDESC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SHAPDESC\SHAPDESC.CPP >> TC.RSP
if exist BUILDTC\SHAPDESC.OBJ del BUILDTC\SHAPDESC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHAPDESC.OBJ goto error

echo [461/885] Compiling SRC\MAIN\V\T\MEDIA\PALETTE\RGBCOLP1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGBCOLP1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\PALETTE\RGBCOLP1.CPP >> TC.RSP
if exist BUILDTC\RGBCOLP1.OBJ del BUILDTC\RGBCOLP1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGBCOLP1.OBJ goto error

echo [462/885] Compiling SRC\MAIN\V\T\MEDIA\FONT\VGAFONT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VGAFONT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\FONT\VGAFONT.CPP >> TC.RSP
if exist BUILDTC\VGAFONT.OBJ del BUILDTC\VGAFONT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VGAFONT.OBJ goto error

echo [463/885] Compiling SRC\MAIN\V\T\MEDIA\PALETTE\RGBCOLPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGBCOLPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\PALETTE\RGBCOLPA.CPP >> TC.RSP
if exist BUILDTC\RGBCOLPA.OBJ del BUILDTC\RGBCOLPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGBCOLPA.OBJ goto error

echo [464/885] Compiling SRC\MAIN\V\T\MEDIA\PALETTE\RGPRCOPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGPRCOPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\PALETTE\RGPRCOPA.CPP >> TC.RSP
if exist BUILDTC\RGPRCOPA.OBJ del BUILDTC\RGPRCOPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGPRCOPA.OBJ goto error

echo [465/885] Compiling SRC\MAIN\V\T\MEDIA\PALETTE\GRASCAPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GRASCAPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\PALETTE\GRASCAPA.CPP >> TC.RSP
if exist BUILDTC\GRASCAPA.OBJ del BUILDTC\GRASCAPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GRASCAPA.OBJ goto error

echo [466/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\IMAGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMAGE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\IMAGE.CPP >> TC.RSP
if exist BUILDTC\IMAGE.OBJ del BUILDTC\IMAGE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMAGE.OBJ goto error

echo [467/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMAU1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGBIMAU1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMAU1.CPP >> TC.RSP
if exist BUILDTC\RGBIMAU1.OBJ del BUILDTC\RGBIMAU1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGBIMAU1.OBJ goto error

echo [468/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMFLU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGBIMFLU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMFLU.CPP >> TC.RSP
if exist BUILDTC\RGBIMFLU.OBJ del BUILDTC\RGBIMFLU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGBIMFLU.OBJ goto error

echo [469/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMAUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGBIMAUN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMAUN.CPP >> TC.RSP
if exist BUILDTC\RGBIMAUN.OBJ del BUILDTC\RGBIMAUN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGBIMAUN.OBJ goto error

echo [470/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGIMHDUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGIMHDUN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\RGIMHDUN.CPP >> TC.RSP
if exist BUILDTC\RGIMHDUN.OBJ del BUILDTC\RGIMHDUN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGIMHDUN.OBJ goto error

echo [471/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\INCOIMUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INCOIMUN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\INCOIMUN.CPP >> TC.RSP
if exist BUILDTC\INCOIMUN.OBJ del BUILDTC\INCOIMUN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INCOIMUN.OBJ goto error

echo [472/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\INCOIMHU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INCOIMHU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\INCOIMHU.CPP >> TC.RSP
if exist BUILDTC\INCOIMHU.OBJ del BUILDTC\INCOIMHU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INCOIMHU.OBJ goto error

echo [473/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGBIMACO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMACO.CPP >> TC.RSP
if exist BUILDTC\RGBIMACO.OBJ del BUILDTC\RGBIMACO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGBIMACO.OBJ goto error

echo [474/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\ZBUFFER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ZBUFFER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\ZBUFFER.CPP >> TC.RSP
if exist BUILDTC\ZBUFFER.OBJ del BUILDTC\ZBUFFER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ZBUFFER.OBJ goto error

echo [475/885] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\NORMAMAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NORMAMAP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\NORMAMAP.CPP >> TC.RSP
if exist BUILDTC\NORMAMAP.OBJ del BUILDTC\NORMAMAP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NORMAMAP.OBJ goto error

echo [476/885] Compiling SRC\MAIN\V\T\MEDIA\CALLIGRA\CAL2DBUF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAL2DBUF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\CALLIGRA\CAL2DBUF.CPP >> TC.RSP
if exist BUILDTC\CAL2DBUF.OBJ del BUILDTC\CAL2DBUF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAL2DBUF.OBJ goto error

echo [477/885] Compiling SRC\MAIN\V\T\MEDIA\CALLIGRA\CAL3DBUF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAL3DBUF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\CALLIGRA\CAL3DBUF.CPP >> TC.RSP
if exist BUILDTC\CAL3DBUF.OBJ del BUILDTC\CAL3DBUF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAL3DBUF.OBJ goto error

echo [478/885] Compiling SRC\MAIN\V\T\MEDIA\SHAPDESC\PRCOSHDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRCOSHDE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SHAPDESC\PRCOSHDE.CPP >> TC.RSP
if exist BUILDTC\PRCOSHDE.OBJ del BUILDTC\PRCOSHDE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRCOSHDE.OBJ goto error

echo [479/885] Compiling SRC\MAIN\V\T\MEDIA\SHAPDESC\FOUSHADE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FOUSHADE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SHAPDESC\FOUSHADE.CPP >> TC.RSP
if exist BUILDTC\FOUSHADE.OBJ del BUILDTC\FOUSHADE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FOUSHADE.OBJ goto error

echo [480/885] Compiling SRC\MAIN\V\T\MEDIA\SHAPDESC\GEOMMETA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GEOMMETA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SHAPDESC\GEOMMETA.CPP >> TC.RSP
if exist BUILDTC\GEOMMETA.OBJ del BUILDTC\GEOMMETA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GEOMMETA.OBJ goto error

echo [481/885] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\SIMPMATE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SIMPMATE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\MATERIAL\SIMPMATE.CPP >> TC.RSP
if exist BUILDTC\SIMPMATE.OBJ del BUILDTC\SIMPMATE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SIMPMATE.OBJ goto error

echo [482/885] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\MICFACMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MICFACMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\MATERIAL\MICFACMA.CPP >> TC.RSP
if exist BUILDTC\MICFACMA.OBJ del BUILDTC\MICFACMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MICFACMA.OBJ goto error

echo [483/885] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\SHADTYPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHADTYPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\MATERIAL\SHADTYPE.CPP >> TC.RSP
if exist BUILDTC\SHADTYPE.OBJ del BUILDTC\SHADTYPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHADTYPE.OBJ goto error

echo [484/885] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\INDILLMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INDILLMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\MATERIAL\INDILLMO.CPP >> TC.RSP
if exist BUILDTC\INDILLMO.OBJ del BUILDTC\INDILLMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INDILLMO.OBJ goto error

echo [485/885] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\RENDCONF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RENDCONF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\MATERIAL\RENDCONF.CPP >> TC.RSP
if exist BUILDTC\RENDCONF.OBJ del BUILDTC\RENDCONF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RENDCONF.OBJ goto error

echo [486/885] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\PHONLOBE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PHONLOBE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\MATERIAL\PHONLOBE.CPP >> TC.RSP
if exist BUILDTC\PHONLOBE.OBJ del BUILDTC\PHONLOBE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PHONLOBE.OBJ goto error

echo [487/885] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\PHONMATE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PHONMATE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\MATERIAL\PHONMATE.CPP >> TC.RSP
if exist BUILDTC\PHONMATE.OBJ del BUILDTC\PHONMATE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PHONMATE.OBJ goto error

echo [488/885] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\SCATFRAM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCATFRAM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\MATERIAL\SCATFRAM.CPP >> TC.RSP
if exist BUILDTC\SCATFRAM.OBJ del BUILDTC\SCATFRAM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCATFRAM.OBJ goto error

echo [489/885] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\TEXTURE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TEXTURE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\MATERIAL\TEXTURE.CPP >> TC.RSP
if exist BUILDTC\TEXTURE.OBJ del BUILDTC\TEXTURE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TEXTURE.OBJ goto error

echo [490/885] Compiling SRC\MAIN\V\T\PROCESSI\CURVMODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CURVMODE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PROCESSI\CURVMODE.CPP >> TC.RSP
if exist BUILDTC\CURVMODE.OBJ del BUILDTC\CURVMODE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CURVMODE.OBJ goto error

echo [491/885] Compiling SRC\MAIN\V\T\PROCESSI\IMAGPROC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMAGPROC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PROCESSI\IMAGPROC.CPP >> TC.RSP
if exist BUILDTC\IMAGPROC.OBJ del BUILDTC\IMAGPROC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMAGPROC.OBJ goto error

echo [492/885] Compiling SRC\MAIN\V\T\ENVI\BACKGROU\CUBEBACK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CUBEBACK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\BACKGROU\CUBEBACK.CPP >> TC.RSP
if exist BUILDTC\CUBEBACK.OBJ del BUILDTC\CUBEBACK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CUBEBACK.OBJ goto error

echo [493/885] Compiling SRC\MAIN\V\T\ENVI\BACKGROU\FIXEBACK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FIXEBACK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\BACKGROU\FIXEBACK.CPP >> TC.RSP
if exist BUILDTC\FIXEBACK.OBJ del BUILDTC\FIXEBACK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FIXEBACK.OBJ goto error

echo [494/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\POBOSOMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\POBOSOMO.CPP >> TC.RSP
if exist BUILDTC\POBOSOMO.OBJ del BUILDTC\POBOSOMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOMO.OBJ goto error

echo [495/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\_POBOSOO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSOO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\_POBOSOO.CPP >> TC.RSP
if exist BUILDTC\_POBOSOO.OBJ del BUILDTC\_POBOSOO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSOO.OBJ goto error

echo [496/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\FALLBA\_POBOSIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\FALLBA\_POBOSIN.CPP >> TC.RSP
if exist BUILDTC\_POBOSIN.OBJ del BUILDTC\_POBOSIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSIN.OBJ goto error

echo [497/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOSC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOSC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOSC.CPP >> TC.RSP
if exist BUILDTC\POBOSOSC.OBJ del BUILDTC\POBOSOSC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOSC.OBJ goto error

echo [498/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\_POBOSVN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSVN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\_POBOSVN.CPP >> TC.RSP
if exist BUILDTC\_POBOSVN.OBJ del BUILDTC\_POBOSVN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSVN.OBJ goto error

echo [499/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_PBSSOA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PBSSOA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_PBSSOA.CPP >> TC.RSP
if exist BUILDTC\_PBSSOA.OBJ del BUILDTC\_PBSSOA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PBSSOA.OBJ goto error

echo [500/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_POBOSIO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSIO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_POBOSIO.CPP >> TC.RSP
if exist BUILDTC\_POBOSIO.OBJ del BUILDTC\_POBOSIO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSIO.OBJ goto error

echo [501/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\SLICIN\_POBOSOS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSOS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\SLICIN\_POBOSOS.CPP >> TC.RSP
if exist BUILDTC\_POBOSOS.OBJ del BUILDTC\_POBOSOS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSOS.OBJ goto error

echo [502/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_SETOPTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_SETOPTR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_SETOPTR.CPP >> TC.RSP
if exist BUILDTC\_SETOPTR.OBJ del BUILDTC\_SETOPTR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_SETOPTR.OBJ goto error

echo [503/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_SETOPCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_SETOPCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_SETOPCO.CPP >> TC.RSP
if exist BUILDTC\_SETOPCO.OBJ del BUILDTC\_SETOPCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_SETOPCO.OBJ goto error

echo [504/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSSOVF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PBSSOVF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSSOVF.CPP >> TC.RSP
if exist BUILDTC\_PBSSOVF.OBJ del BUILDTC\_PBSSOVF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PBSSOVF.OBJ goto error

echo [505/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSSOVV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PBSSOVV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSSOVV.CPP >> TC.RSP
if exist BUILDTC\_PBSSOVV.OBJ del BUILDTC\_PBSSOVV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PBSSOVV.OBJ goto error

echo [506/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_SEOPCUR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_SEOPCUR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_SEOPCUR.CPP >> TC.RSP
if exist BUILDTC\_SEOPCUR.OBJ del BUILDTC\_SEOPCUR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_SEOPCUR.OBJ goto error

echo [507/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_SETOPNE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_SETOPNE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_SETOPNE.CPP >> TC.RSP
if exist BUILDTC\_SETOPNE.OBJ del BUILDTC\_SETOPNE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_SETOPNE.OBJ goto error

echo [508/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSNEIC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PBSNEIC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSNEIC.CPP >> TC.RSP
if exist BUILDTC\_PBSNEIC.OBJ del BUILDTC\_PBSNEIC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PBSNEIC.OBJ goto error

echo [509/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\TOP\_POBOSFT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSFT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\TOP\_POBOSFT.CPP >> TC.RSP
if exist BUILDTC\_POBOSFT.OBJ del BUILDTC\_POBOSFT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSFT.OBJ goto error

echo [510/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\TOP\_PBSSNEC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -v- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PBSSNEC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\TOP\_PBSSNEC.CPP >> TC.RSP
if exist BUILDTC\_PBSSNEC.OBJ del BUILDTC\_PBSSNEC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PBSSNEC.OBJ goto error

echo [511/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\TOP\_POBOSSF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSSF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\TOP\_POBOSSF.CPP >> TC.RSP
if exist BUILDTC\_POBOSSF.OBJ del BUILDTC\_POBOSSF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSSF.OBJ goto error

echo [512/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\INT\_POBOSSI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSSI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\INT\_POBOSSI.CPP >> TC.RSP
if exist BUILDTC\_POBOSSI.OBJ del BUILDTC\_POBOSSI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSSI.OBJ goto error

echo [513/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_POBOSSO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSSO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_POBOSSO.CPP >> TC.RSP
if exist BUILDTC\_POBOSSO.OBJ del BUILDTC\_POBOSSO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSSO.OBJ goto error

echo [514/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSSNIC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_PBSSNIC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSSNIC.CPP >> TC.RSP
if exist BUILDTC\_PBSSNIC.OBJ del BUILDTC\_PBSSNIC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_PBSSNIC.OBJ goto error

echo [515/885] Compiling SRC\MAIN\V\T\COMMON\STATISTI\POBOSOST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\STATISTI\POBOSOST.CPP >> TC.RSP
if exist BUILDTC\POBOSOST.OBJ del BUILDTC\POBOSOST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOST.OBJ goto error

echo [516/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\FIXTUR\SITEGELI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SITEGELI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\FIXTUR\SITEGELI.CPP >> TC.RSP
if exist BUILDTC\SITEGELI.OBJ del BUILDTC\SITEGELI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SITEGELI.OBJ goto error

echo [517/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\FIXTUR\CSKUBOFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSKUBOFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\FIXTUR\CSKUBOFI.CPP >> TC.RSP
if exist BUILDTC\CSKUBOFI.OBJ del BUILDTC\CSKUBOFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSKUBOFI.OBJ goto error

echo [518/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\VALIDA\_POBOSFV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBOSFV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\VALIDA\_POBOSFV.CPP >> TC.RSP
if exist BUILDTC\_POBOSFV.OBJ del BUILDTC\_POBOSFV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBOSFV.OBJ goto error

echo [519/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PARCURPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PARCURPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\PARCURPE.CPP >> TC.RSP
if exist BUILDTC\PARCURPE.OBJ del BUILDTC\PARCURPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PARCURPE.OBJ goto error

echo [520/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PABICUPP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PABICUPP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\PABICUPP.CPP >> TC.RSP
if exist BUILDTC\PABICUPP.OBJ del BUILDTC\PABICUPP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PABICUPP.OBJ goto error

echo [521/885] Compiling SRC\MAIN\V\T\IO\IMAGE\RGCOPAPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RGCOPAPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\RGCOPAPE.CPP >> TC.RSP
if exist BUILDTC\RGCOPAPE.OBJ del BUILDTC\RGCOPAPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RGCOPAPE.OBJ goto error

echo [522/885] Compiling SRC\MAIN\V\T\IO\IMAGE\VGAFOPER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VGAFOPER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\VGAFOPER.CPP >> TC.RSP
if exist BUILDTC\VGAFOPER.OBJ del BUILDTC\VGAFOPER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VGAFOPER.OBJ goto error

echo [523/885] Compiling SRC\MAIN\ORG\W3C\DOM\NODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NODE.OBJ >> TC.RSP
echo SRC\MAIN\ORG\W3C\DOM\NODE.CPP >> TC.RSP
if exist BUILDTC\NODE.OBJ del BUILDTC\NODE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NODE.OBJ goto error

echo [524/885] Compiling SRC\MAIN\JAVAX\XML\PARSERS\DOCUBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOCUBUIL.OBJ >> TC.RSP
echo SRC\MAIN\JAVAX\XML\PARSERS\DOCUBUIL.CPP >> TC.RSP
if exist BUILDTC\DOCUBUIL.OBJ del BUILDTC\DOCUBUIL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOCUBUIL.OBJ goto error

echo [525/885] Compiling SRC\MAIN\JAVAX\XML\TRANSFOR\TRANSFOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRANSFOR.OBJ >> TC.RSP
echo SRC\MAIN\JAVAX\XML\TRANSFOR\TRANSFOR.CPP >> TC.RSP
if exist BUILDTC\TRANSFOR.OBJ del BUILDTC\TRANSFOR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRANSFOR.OBJ goto error

echo [526/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGET.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\WIDGET.CPP >> TC.RSP
if exist BUILDTC\WIDGET.OBJ del BUILDTC\WIDGET.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGET.OBJ goto error

echo [527/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDBUTGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDBUTGR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\WIDBUTGR.CPP >> TC.RSP
if exist BUILDTC\WIDBUTGR.OBJ del BUILDTC\WIDBUTGR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDBUTGR.OBJ goto error

echo [528/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGCOMM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGCOMM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\WIDGCOMM.CPP >> TC.RSP
if exist BUILDTC\WIDGCOMM.OBJ del BUILDTC\WIDGCOMM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGCOMM.OBJ goto error

echo [529/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGDIAL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGDIAL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\WIDGDIAL.CPP >> TC.RSP
if exist BUILDTC\WIDGDIAL.OBJ del BUILDTC\WIDGDIAL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGDIAL.OBJ goto error

echo [530/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDDIAEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDDIAEL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\WIDDIAEL.CPP >> TC.RSP
if exist BUILDTC\WIDDIAEL.OBJ del BUILDTC\WIDDIAEL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDDIAEL.OBJ goto error

echo [531/885] Compiling SRC\MAIN\V\T\GUI\DIALOG\COMPONEN\DIAFILFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DIAFILFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\DIALOG\COMPONEN\DIAFILFI.CPP >> TC.RSP
if exist BUILDTC\DIAFILFI.OBJ del BUILDTC\DIAFILFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DIAFILFI.OBJ goto error

echo [532/885] Compiling SRC\MAIN\V\T\GUI\DIALOG\COMPONEN\DIATRENO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DIATRENO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\DIALOG\COMPONEN\DIATRENO.CPP >> TC.RSP
if exist BUILDTC\DIATRENO.OBJ del BUILDTC\DIATRENO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DIATRENO.OBJ goto error

echo [533/885] Compiling SRC\MAIN\V\T\GUI\DIALOG\RUNTIME\DIALSESS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DIALSESS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\DIALOG\RUNTIME\DIALSESS.CPP >> TC.RSP
if exist BUILDTC\DIALSESS.OBJ del BUILDTC\DIALSESS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DIALSESS.OBJ goto error

echo [534/885] Compiling SRC\MAIN\V\T\GUI\DIALOG\COMPONEN\DIATRERO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DIATRERO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\DIALOG\COMPONEN\DIATRERO.CPP >> TC.RSP
if exist BUILDTC\DIATRERO.OBJ del BUILDTC\DIATRERO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DIATRERO.OBJ goto error

echo [535/885] Compiling SRC\MAIN\V\T\GUI\DIALOG\RUNTIME\DIAFOLAY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DIAFOLAY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\DIALOG\RUNTIME\DIAFOLAY.CPP >> TC.RSP
if exist BUILDTC\DIAFOLAY.OBJ del BUILDTC\DIAFOLAY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DIAFOLAY.OBJ goto error

echo [536/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGMENU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGMENU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\WIDGMENU.CPP >> TC.RSP
if exist BUILDTC\WIDGMENU.OBJ del BUILDTC\WIDGMENU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGMENU.OBJ goto error

echo [537/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDMENEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDMENEL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\WIDMENEL.CPP >> TC.RSP
if exist BUILDTC\WIDMENEL.OBJ del BUILDTC\WIDMENEL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDMENEL.OBJ goto error

echo [538/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDMENIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDMENIT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\WIDMENIT.CPP >> TC.RSP
if exist BUILDTC\WIDMENIT.OBJ del BUILDTC\WIDMENIT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDMENIT.OBJ goto error

echo [539/885] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VIEWPORT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIEWPORT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWPORT\VIEWPORT.CPP >> TC.RSP
if exist BUILDTC\VIEWPORT.OBJ del BUILDTC\VIEWPORT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIEWPORT.OBJ goto error

echo [540/885] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VIEELESC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIEELESC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWPORT\VIEELESC.CPP >> TC.RSP
if exist BUILDTC\VIEELESC.OBJ del BUILDTC\VIEELESC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIEELESC.OBJ goto error

echo [541/885] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VIEWPSET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIEWPSET.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWPORT\VIEWPSET.CPP >> TC.RSP
if exist BUILDTC\VIEWPSET.OBJ del BUILDTC\VIEWPSET.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIEWPSET.OBJ goto error

echo [542/885] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VISEINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VISEINTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWPORT\VISEINTE.CPP >> TC.RSP
if exist BUILDTC\VISEINTE.OBJ del BUILDTC\VISEINTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VISEINTE.OBJ goto error

echo [543/885] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VIEINTTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIEINTTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWPORT\VIEINTTE.CPP >> TC.RSP
if exist BUILDTC\VIEINTTE.OBJ del BUILDTC\VIEINTTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIEINTTE.OBJ goto error

echo [544/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\GIZSOLTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GIZSOLTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\GIZSOLTE.CPP >> TC.RSP
if exist BUILDTC\GIZSOLTE.OBJ del BUILDTC\GIZSOLTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GIZSOLTE.OBJ goto error

echo [545/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\GIVEARBU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GIVEARBU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\GIVEARBU.CPP >> TC.RSP
if exist BUILDTC\GIVEARBU.OBJ del BUILDTC\GIVEARBU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GIVEARBU.OBJ goto error

echo [546/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\INPUGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INPUGIZM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\INPUGIZM.CPP >> TC.RSP
if exist BUILDTC\INPUGIZM.OBJ del BUILDTC\INPUGIZM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INPUGIZM.OBJ goto error

echo [547/885] Compiling SRC\MAIN\V\T\GUI\MEDIA\MEDPLBAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MEDPLBAR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MEDIA\MEDPLBAR.CPP >> TC.RSP
if exist BUILDTC\MEDPLBAR.OBJ del BUILDTC\MEDPLBAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MEDPLBAR.OBJ goto error

echo [548/885] Compiling SRC\MAIN\V\T\GUI\MEDIA\MEPLBACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MEPLBACO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MEDIA\MEPLBACO.CPP >> TC.RSP
if exist BUILDTC\MEPLBACO.OBJ del BUILDTC\MEPLBACO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MEPLBACO.OBJ goto error

echo [549/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\INGIVACR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INGIVACR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\INGIVACR.CPP >> TC.RSP
if exist BUILDTC\INGIVACR.OBJ del BUILDTC\INGIVACR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INGIVACR.OBJ goto error

echo [550/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\REFFRAGI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\REFFRAGI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\REFFRAGI.CPP >> TC.RSP
if exist BUILDTC\REFFRAGI.OBJ del BUILDTC\REFFRAGI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\REFFRAGI.OBJ goto error

echo [551/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\TRANGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRANGIZM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\TRANGIZM.CPP >> TC.RSP
if exist BUILDTC\TRANGIZM.OBJ del BUILDTC\TRANGIZM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRANGIZM.OBJ goto error

echo [552/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\TRGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRGIINTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\TRGIINTE.CPP >> TC.RSP
if exist BUILDTC\TRGIINTE.OBJ del BUILDTC\TRGIINTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRGIINTE.OBJ goto error

echo [553/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\ROTAGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ROTAGIZM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\ROTAGIZM.CPP >> TC.RSP
if exist BUILDTC\ROTAGIZM.OBJ del BUILDTC\ROTAGIZM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ROTAGIZM.OBJ goto error

echo [554/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\ROGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ROGIINTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\ROGIINTE.CPP >> TC.RSP
if exist BUILDTC\ROGIINTE.OBJ del BUILDTC\ROGIINTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ROGIINTE.OBJ goto error

echo [555/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\CACOGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CACOGIZM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\CACOGIZM.CPP >> TC.RSP
if exist BUILDTC\CACOGIZM.OBJ del BUILDTC\CACOGIZM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CACOGIZM.OBJ goto error

echo [556/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\CACOGIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CACOGIAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\CACOGIAN.CPP >> TC.RSP
if exist BUILDTC\CACOGIAN.OBJ del BUILDTC\CACOGIAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CACOGIAN.OBJ goto error

echo [557/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\CCGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CCGIINTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\CCGIINTE.CPP >> TC.RSP
if exist BUILDTC\CCGIINTE.OBJ del BUILDTC\CCGIINTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CCGIINTE.OBJ goto error

echo [558/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\SCALGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCALGIZM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\SCALGIZM.CPP >> TC.RSP
if exist BUILDTC\SCALGIZM.OBJ del BUILDTC\SCALGIZM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCALGIZM.OBJ goto error

echo [559/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\SCGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCGIINTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\SCGIINTE.CPP >> TC.RSP
if exist BUILDTC\SCGIINTE.OBJ del BUILDTC\SCGIINTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCGIINTE.OBJ goto error

echo [560/885] Compiling SRC\MAIN\V\T\GUI\PRESELEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRESELEM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\PRESELEM.CPP >> TC.RSP
if exist BUILDTC\PRESELEM.OBJ del BUILDTC\PRESELEM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRESELEM.OBJ goto error

echo [561/885] Compiling SRC\MAIN\V\T\ENVI\BACKGROU\BACKGROU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BACKGROU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\BACKGROU\BACKGROU.CPP >> TC.RSP
if exist BUILDTC\BACKGROU.OBJ del BUILDTC\BACKGROU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BACKGROU.OBJ goto error

echo [562/885] Compiling SRC\MAIN\V\T\MEDIA\MEDIENTI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MEDIENTI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MEDIENTI.CPP >> TC.RSP
if exist BUILDTC\MEDIENTI.OBJ del BUILDTC\MEDIENTI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MEDIENTI.OBJ goto error

echo [563/885] Compiling SRC\MAIN\V\T\GUI\CAMECONT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAMECONT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CAMECONT.CPP >> TC.RSP
if exist BUILDTC\CAMECONT.OBJ del BUILDTC\CAMECONT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMECONT.OBJ goto error

echo [564/885] Compiling SRC\MAIN\V\T\GUI\COMMLIST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COMMLIST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\COMMLIST.CPP >> TC.RSP
if exist BUILDTC\COMMLIST.OBJ del BUILDTC\COMMLIST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COMMLIST.OBJ goto error

echo [565/885] Compiling SRC\MAIN\V\T\GUI\CONTROLL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CONTROLL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CONTROLL.CPP >> TC.RSP
if exist BUILDTC\CONTROLL.OBJ del BUILDTC\CONTROLL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CONTROLL.OBJ goto error

echo [566/885] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVICON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUIVICON.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CONTROLS\GUIVICON.CPP >> TC.RSP
if exist BUILDTC\GUIVICON.OBJ del BUILDTC\GUIVICON.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUIVICON.OBJ goto error

echo [567/885] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVICMD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUIVICMD.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CONTROLS\GUIVICMD.CPP >> TC.RSP
if exist BUILDTC\GUIVICMD.OBJ del BUILDTC\GUIVICMD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUIVICMD.OBJ goto error

echo [568/885] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVICMQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUIVICMQ.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CONTROLS\GUIVICMQ.CPP >> TC.RSP
if exist BUILDTC\GUIVICMQ.OBJ del BUILDTC\GUIVICMQ.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUIVICMQ.OBJ goto error

echo [569/885] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVICFP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUIVICFP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CONTROLS\GUIVICFP.CPP >> TC.RSP
if exist BUILDTC\GUIVICFP.OBJ del BUILDTC\GUIVICFP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUIVICFP.OBJ goto error

echo [570/885] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVILIS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUIVILIS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CONTROLS\GUIVILIS.CPP >> TC.RSP
if exist BUILDTC\GUIVILIS.OBJ del BUILDTC\GUIVILIS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUIVILIS.OBJ goto error

echo [571/885] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVIREQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUIVIREQ.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CONTROLS\GUIVIREQ.CPP >> TC.RSP
if exist BUILDTC\GUIVIREQ.OBJ del BUILDTC\GUIVIREQ.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUIVIREQ.OBJ goto error

echo [572/885] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVIRFW.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUIVIRFW.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CONTROLS\GUIVIRFW.CPP >> TC.RSP
if exist BUILDTC\GUIVIRFW.OBJ del BUILDTC\GUIVIRFW.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUIVIRFW.OBJ goto error

echo [573/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VICLA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MD2VICLA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VICLA.CPP >> TC.RSP
if exist BUILDTC\MD2VICLA.OBJ del BUILDTC\MD2VICLA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MD2VICLA.OBJ goto error

echo [574/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VIELP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MD2VIELP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VIELP.CPP >> TC.RSP
if exist BUILDTC\MD2VIELP.OBJ del BUILDTC\MD2VIELP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MD2VIELP.OBJ goto error

echo [575/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOVIELPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOVIELPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOVIELPA.CPP >> TC.RSP
if exist BUILDTC\DOVIELPA.OBJ del BUILDTC\DOVIELPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOVIELPA.OBJ goto error

echo [576/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\GUS\GUPAELPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUPAELPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\GUS\GUPAELPA.CPP >> TC.RSP
if exist BUILDTC\GUPAELPA.OBJ del BUILDTC\GUPAELPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUPAELPA.OBJ goto error

echo [577/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMALIPI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMALIPI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMALIPI.CPP >> TC.RSP
if exist BUILDTC\DOMALIPI.OBJ del BUILDTC\DOMALIPI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMALIPI.OBJ goto error

echo [578/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMALIP1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMALIP1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMALIP1.CPP >> TC.RSP
if exist BUILDTC\DOMALIP1.OBJ del BUILDTC\DOMALIP1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMALIP1.OBJ goto error

echo [579/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMAVEPI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMAVEPI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMAVEPI.CPP >> TC.RSP
if exist BUILDTC\DOMAVEPI.OBJ del BUILDTC\DOMAVEPI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMAVEPI.OBJ goto error

echo [580/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMAVEP1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMAVEP1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMAVEP1.CPP >> TC.RSP
if exist BUILDTC\DOMAVEP1.OBJ del BUILDTC\DOMAVEP1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMAVEP1.OBJ goto error

echo [581/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMAWAPI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMAWAPI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMAWAPI.CPP >> TC.RSP
if exist BUILDTC\DOMAWAPI.OBJ del BUILDTC\DOMAWAPI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMAWAPI.OBJ goto error

echo [582/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOVIPLVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOVIPLVI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOVIPLVI.CPP >> TC.RSP
if exist BUILDTC\DOVIPLVI.OBJ del BUILDTC\DOVIPLVI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOVIPLVI.OBJ goto error

echo [583/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANKEYB.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIANKEYB.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANKEYB.CPP >> TC.RSP
if exist BUILDTC\PIANKEYB.OBJ del BUILDTC\PIANKEYB.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIANKEYB.OBJ goto error

echo [584/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIATYPKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIATYPKE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIATYPKE.CPP >> TC.RSP
if exist BUILDTC\PIATYPKE.OBJ del BUILDTC\PIATYPKE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIATYPKE.OBJ goto error

echo [585/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\INSTRVIE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INSTRVIE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\INSTRVIE.CPP >> TC.RSP
if exist BUILDTC\INSTRVIE.OBJ del BUILDTC\INSTRVIE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INSTRVIE.OBJ goto error

echo [586/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\INSVIECO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INSVIECO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\INSVIECO.CPP >> TC.RSP
if exist BUILDTC\INSVIECO.OBJ del BUILDTC\INSVIECO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INSVIECO.OBJ goto error

echo [587/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\INSVIEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INSVIEPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\INSVIEPA.CPP >> TC.RSP
if exist BUILDTC\INSVIEPA.OBJ del BUILDTC\INSVIEPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INSVIEPA.OBJ goto error

echo [588/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\FMSYNTHE\FMINSVIE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMINSVIE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\FMSYNTHE\FMINSVIE.CPP >> TC.RSP
if exist BUILDTC\FMINSVIE.OBJ del BUILDTC\FMINSVIE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMINSVIE.OBJ goto error

echo [589/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\SAMPLEDS\SAMINSVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMINSVI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\SAMPLEDS\SAMINSVI.CPP >> TC.RSP
if exist BUILDTC\SAMINSVI.OBJ del BUILDTC\SAMINSVI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMINSVI.OBJ goto error

echo [590/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\MIPIROTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIPIROTR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\MIPIROTR.CPP >> TC.RSP
if exist BUILDTC\MIPIROTR.OBJ del BUILDTC\MIPIROTR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIPIROTR.OBJ goto error

echo [591/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIANROLL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIANROLL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIANROLL.CPP >> TC.RSP
if exist BUILDTC\PIANROLL.OBJ del BUILDTC\PIANROLL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIANROLL.OBJ goto error

echo [592/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIAROLBO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLBO.CPP >> TC.RSP
if exist BUILDTC\PIAROLBO.OBJ del BUILDTC\PIAROLBO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIAROLBO.OBJ goto error

echo [593/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIAROLCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLCO.CPP >> TC.RSP
if exist BUILDTC\PIAROLCO.OBJ del BUILDTC\PIAROLCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIAROLCO.OBJ goto error

echo [594/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIAROLMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLMA.CPP >> TC.RSP
if exist BUILDTC\PIAROLMA.OBJ del BUILDTC\PIAROLMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIAROLMA.OBJ goto error

echo [595/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLNO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIAROLNO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLNO.CPP >> TC.RSP
if exist BUILDTC\PIAROLNO.OBJ del BUILDTC\PIAROLNO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIAROLNO.OBJ goto error

echo [596/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIAROLPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLPA.CPP >> TC.RSP
if exist BUILDTC\PIAROLPA.OBJ del BUILDTC\PIAROLPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIAROLPA.OBJ goto error

echo [597/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIAROLTR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLTR.CPP >> TC.RSP
if exist BUILDTC\PIAROLTR.OBJ del BUILDTC\PIAROLTR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIAROLTR.OBJ goto error

echo [598/885] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIAROLVA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLVA.CPP >> TC.RSP
if exist BUILDTC\PIAROLVA.OBJ del BUILDTC\PIAROLVA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIAROLVA.OBJ goto error

echo [599/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VISEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MD2VISEL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VISEL.CPP >> TC.RSP
if exist BUILDTC\MD2VISEL.OBJ del BUILDTC\MD2VISEL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MD2VISEL.OBJ goto error

echo [600/885] Compiling SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VISGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MD2VISGE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VISGE.CPP >> TC.RSP
if exist BUILDTC\MD2VISGE.OBJ del BUILDTC\MD2VISGE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MD2VISGE.OBJ goto error

echo [601/885] Compiling SRC\MAIN\V\T\GUI\GIZMO\GIZMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GIZMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\GIZMO\GIZMO.CPP >> TC.RSP
if exist BUILDTC\GIZMO.OBJ del BUILDTC\GIZMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GIZMO.OBJ goto error

echo [602/885] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PROGMONI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PROGMONI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\FEEDBACK\PROGMONI.CPP >> TC.RSP
if exist BUILDTC\PROGMONI.OBJ del BUILDTC\PROGMONI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PROGMONI.OBJ goto error

echo [603/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGELEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGELEM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\WIDGELEM.CPP >> TC.RSP
if exist BUILDTC\WIDGELEM.OBJ del BUILDTC\WIDGELEM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGELEM.OBJ goto error

echo [604/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGVARI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGVARI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGVARI.CPP >> TC.RSP
if exist BUILDTC\WIDGVARI.OBJ del BUILDTC\WIDGVARI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGVARI.OBJ goto error

echo [605/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGBOVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGBOVA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGBOVA.CPP >> TC.RSP
if exist BUILDTC\WIDGBOVA.OBJ del BUILDTC\WIDGBOVA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGBOVA.OBJ goto error

echo [606/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGCOVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGCOVA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGCOVA.CPP >> TC.RSP
if exist BUILDTC\WIDGCOVA.OBJ del BUILDTC\WIDGCOVA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGCOVA.OBJ goto error

echo [607/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGDOVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGDOVA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGDOVA.CPP >> TC.RSP
if exist BUILDTC\WIDGDOVA.OBJ del BUILDTC\WIDGDOVA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGDOVA.OBJ goto error

echo [608/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGINVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGINVA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGINVA.CPP >> TC.RSP
if exist BUILDTC\WIDGINVA.OBJ del BUILDTC\WIDGINVA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGINVA.OBJ goto error

echo [609/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGSTVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGSTVA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGSTVA.CPP >> TC.RSP
if exist BUILDTC\WIDGSTVA.OBJ del BUILDTC\WIDGSTVA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGSTVA.OBJ goto error

echo [610/885] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGVEVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WIDGVEVA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGVEVA.CPP >> TC.RSP
if exist BUILDTC\WIDGVEVA.OBJ del BUILDTC\WIDGVEVA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WIDGVEVA.OBJ goto error

echo [611/885] Compiling SRC\MAIN\V\T\COMMON\NUMERICS\FLOAINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FLOAINTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\COMMON\NUMERICS\FLOAINTE.CPP >> TC.RSP
if exist BUILDTC\FLOAINTE.OBJ del BUILDTC\FLOAINTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FLOAINTE.OBJ goto error

echo [612/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYCROSS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYCROSS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYCROSS.CPP >> TC.RSP
if exist BUILDTC\RAYCROSS.OBJ del BUILDTC\RAYCROSS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYCROSS.OBJ goto error

echo [613/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYCROQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYCROQU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYCROQU.CPP >> TC.RSP
if exist BUILDTC\RAYCROQU.OBJ del BUILDTC\RAYCROQU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYCROQU.OBJ goto error

echo [614/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYCROSI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYCROSI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYCROSI.CPP >> TC.RSP
if exist BUILDTC\RAYCROSI.OBJ del BUILDTC\RAYCROSI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYCROSI.OBJ goto error

echo [615/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYBOUND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYBOUND.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYBOUND.CPP >> TC.RSP
if exist BUILDTC\RAYBOUND.OBJ del BUILDTC\RAYBOUND.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYBOUND.OBJ goto error

echo [616/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYSOLBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYSOLBO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYSOLBO.CPP >> TC.RSP
if exist BUILDTC\RAYSOLBO.OBJ del BUILDTC\RAYSOLBO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYSOLBO.OBJ goto error

echo [617/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYSOLCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYSOLCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYSOLCL.CPP >> TC.RSP
if exist BUILDTC\RAYSOLCL.OBJ del BUILDTC\RAYSOLCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYSOLCL.OBJ goto error

echo [618/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYINSPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYINSPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYINSPA.CPP >> TC.RSP
if exist BUILDTC\RAYINSPA.OBJ del BUILDTC\RAYINSPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYINSPA.OBJ goto error

echo [619/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYINSST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYINSST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYINSST.CPP >> TC.RSP
if exist BUILDTC\RAYINSST.OBJ del BUILDTC\RAYINSST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYINSST.OBJ goto error

echo [620/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\GEOMBOUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GEOMBOUN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\GEOMBOUN.CPP >> TC.RSP
if exist BUILDTC\GEOMBOUN.OBJ del BUILDTC\GEOMBOUN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GEOMBOUN.OBJ goto error

echo [621/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\GEOQUEWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GEOQUEWO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\GEOQUEWO.CPP >> TC.RSP
if exist BUILDTC\GEOQUEWO.OBJ del BUILDTC\GEOQUEWO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GEOQUEWO.OBJ goto error

echo [622/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFFELLDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AFFELLDI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFFELLDI.CPP >> TC.RSP
if exist BUILDTC\AFFELLDI.OBJ del BUILDTC\AFFELLDI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AFFELLDI.OBJ goto error

echo [623/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFELDIBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AFELDIBO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFELDIBO.CPP >> TC.RSP
if exist BUILDTC\AFELDIBO.OBJ del BUILDTC\AFELDIBO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AFELDIBO.OBJ goto error

echo [624/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFELDUBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AFELDUBO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFELDUBO.CPP >> TC.RSP
if exist BUILDTC\AFELDUBO.OBJ del BUILDTC\AFELDUBO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AFELDUBO.OBJ goto error

echo [625/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFELMIDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AFELMIDI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFELMIDI.CPP >> TC.RSP
if exist BUILDTC\AFELMIDI.OBJ del BUILDTC\AFELMIDI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AFELMIDI.OBJ goto error

echo [626/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\ORTELLDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ORTELLDI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\ORTELLDI.CPP >> TC.RSP
if exist BUILDTC\ORTELLDI.OBJ del BUILDTC\ORTELLDI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ORTELLDI.OBJ goto error

echo [627/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\QUAINTBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\QUAINTBO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\QUAINTBO.CPP >> TC.RSP
if exist BUILDTC\QUAINTBO.OBJ del BUILDTC\QUAINTBO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUAINTBO.OBJ goto error

echo [628/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOEU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOEU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOEU.CPP >> TC.RSP
if exist BUILDTC\POBOSOEU.OBJ del BUILDTC\POBOSOEU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOEU.OBJ goto error

echo [629/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOFC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOFC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOFC.CPP >> TC.RSP
if exist BUILDTC\POBOSOFC.OBJ del BUILDTC\POBOSOFC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOFC.OBJ goto error

echo [630/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOMC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POBOSOMC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOMC.CPP >> TC.RSP
if exist BUILDTC\POBOSOMC.OBJ del BUILDTC\POBOSOMC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOMC.OBJ goto error

echo [631/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\AFFIPLAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AFFIPLAC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\AFFIPLAC.CPP >> TC.RSP
if exist BUILDTC\AFFIPLAC.OBJ del BUILDTC\AFFIPLAC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AFFIPLAC.OBJ goto error

echo [632/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\AFFTOLMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AFFTOLMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\AFFTOLMA.CPP >> TC.RSP
if exist BUILDTC\AFFTOLMA.OBJ del BUILDTC\AFFTOLMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AFFTOLMA.OBJ goto error

echo [633/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\INRACRBU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INRACRBU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\INRACRBU.CPP >> TC.RSP
if exist BUILDTC\INRACRBU.OBJ del BUILDTC\INRACRBU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INRACRBU.OBJ goto error

echo [634/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\SCENSOLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCENSOLI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\SCENSOLI.CPP >> TC.RSP
if exist BUILDTC\SCENSOLI.OBJ del BUILDTC\SCENSOLI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCENSOLI.OBJ goto error

echo [635/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\AABBINHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AABBINHI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\AABBINHI.CPP >> TC.RSP
if exist BUILDTC\AABBINHI.OBJ del BUILDTC\AABBINHI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AABBINHI.OBJ goto error

echo [636/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\TRIACCST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRIACCST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\TRIACCST.CPP >> TC.RSP
if exist BUILDTC\TRIACCST.OBJ del BUILDTC\TRIACCST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRIACCST.OBJ goto error

echo [637/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BINSAHHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BINSAHHI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\BINSAHHI.CPP >> TC.RSP
if exist BUILDTC\BINSAHHI.OBJ del BUILDTC\BINSAHHI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BINSAHHI.OBJ goto error

echo [638/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BISATRHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISATRHI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\BISATRHI.CPP >> TC.RSP
if exist BUILDTC\BISATRHI.OBJ del BUILDTC\BISATRHI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISATRHI.OBJ goto error

echo [639/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BISAINHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISAINHI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\BISAINHI.CPP >> TC.RSP
if exist BUILDTC\BISAINHI.OBJ del BUILDTC\BISAINHI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISAINHI.OBJ goto error

echo [640/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\GRTRIHIE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GRTRIHIE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\GRTRIHIE.CPP >> TC.RSP
if exist BUILDTC\GRTRIHIE.OBJ del BUILDTC\GRTRIHIE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GRTRIHIE.OBJ goto error

echo [641/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BINSAHTW.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BINSAHTW.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\BINSAHTW.CPP >> TC.RSP
if exist BUILDTC\BINSAHTW.OBJ del BUILDTC\BINSAHTW.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BINSAHTW.OBJ goto error

echo [642/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\GRTRAVWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GRTRAVWO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\GRTRAVWO.CPP >> TC.RSP
if exist BUILDTC\GRTRAVWO.OBJ del BUILDTC\GRTRAVWO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GRTRAVWO.OBJ goto error

echo [643/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\RAYQUEWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYQUEWO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\RAYQUEWO.CPP >> TC.RSP
if exist BUILDTC\RAYQUEWO.OBJ del BUILDTC\RAYQUEWO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYQUEWO.OBJ goto error

echo [644/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\AABBOUVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AABBOUVO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\AABBOUVO.CPP >> TC.RSP
if exist BUILDTC\AABBOUVO.OBJ del BUILDTC\AABBOUVO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AABBOUVO.OBJ goto error

echo [645/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\AXALBOBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AXALBOBO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\AXALBOBO.CPP >> TC.RSP
if exist BUILDTC\AXALBOBO.OBJ del BUILDTC\AXALBOBO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AXALBOBO.OBJ goto error

echo [646/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BOUVOLHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BOUVOLHI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\BOUVOLHI.CPP >> TC.RSP
if exist BUILDTC\BOUVOLHI.OBJ del BUILDTC\BOUVOLHI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BOUVOLHI.OBJ goto error

echo [647/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\PRRAHIEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRRAHIEL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\PRRAHIEL.CPP >> TC.RSP
if exist BUILDTC\PRRAHIEL.OBJ del BUILDTC\PRRAHIEL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRRAHIEL.OBJ goto error

echo [648/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\RAYSLARE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RAYSLARE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\BVH\RAYSLARE.CPP >> TC.RSP
if exist BUILDTC\RAYSLARE.OBJ del BUILDTC\RAYSLARE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYSLARE.OBJ goto error

echo [649/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\POINT\POINCLOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POINCLOU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\POINT\POINCLOU.CPP >> TC.RSP
if exist BUILDTC\POINCLOU.OBJ del BUILDTC\POINCLOU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POINCLOU.OBJ goto error

echo [650/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\SUBBEZPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SUBBEZPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\SUBBEZPA.CPP >> TC.RSP
if exist BUILDTC\SUBBEZPA.OBJ del BUILDTC\SUBBEZPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SUBBEZPA.OBJ goto error

echo [651/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\BLOBCOMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BLOBCOMP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\BLOBCOMP.CPP >> TC.RSP
if exist BUILDTC\BLOBCOMP.OBJ del BUILDTC\BLOBCOMP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BLOBCOMP.OBJ goto error

echo [652/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\BLOBSOLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BLOBSOLI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\BLOBSOLI.CPP >> TC.RSP
if exist BUILDTC\BLOBSOLI.OBJ del BUILDTC\BLOBSOLI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BLOBSOLI.OBJ goto error

echo [653/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\HEIFIESO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HEIFIESO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\HEIFIESO.CPP >> TC.RSP
if exist BUILDTC\HEIFIESO.OBJ del BUILDTC\HEIFIESO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HEIFIESO.OBJ goto error

echo [654/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\IMPLSOLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMPLSOLI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\IMPLSOLI.CPP >> TC.RSP
if exist BUILDTC\IMPLSOLI.OBJ del BUILDTC\IMPLSOLI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMPLSOLI.OBJ goto error

echo [655/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\PLAHALSP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PLAHALSP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\PLAHALSP.CPP >> TC.RSP
if exist BUILDTC\PLAHALSP.OBJ del BUILDTC\PLAHALSP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PLAHALSP.OBJ goto error

echo [656/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POLYSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLYSURF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POLYSURF.CPP >> TC.RSP
if exist BUILDTC\POLYSURF.OBJ del BUILDTC\POLYSURF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLYSURF.OBJ goto error

echo [657/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\QUADSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\QUADSURF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\VOLUM\QUADSURF.CPP >> TC.RSP
if exist BUILDTC\QUADSURF.OBJ del BUILDTC\QUADSURF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUADSURF.OBJ goto error

echo [658/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\READALTI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\READALTI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\READALTI.CPP >> TC.RSP
if exist BUILDTC\READALTI.OBJ del BUILDTC\READALTI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\READALTI.OBJ goto error

echo [659/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MIT\REMIQUGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\REMIQUGR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MIT\REMIQUGR.CPP >> TC.RSP
if exist BUILDTC\REMIQUGR.OBJ del BUILDTC\REMIQUGR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\REMIQUGR.OBJ goto error

echo [660/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MIT\REMITRGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\REMITRGR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\MIT\REMITRGR.CPP >> TC.RSP
if exist BUILDTC\REMITRGR.OBJ del BUILDTC\REMITRGR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\REMITRGR.OBJ goto error

echo [661/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRGENOEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRGENOEX.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRGENOEX.CPP >> TC.RSP
if exist BUILDTC\WRGENOEX.OBJ del BUILDTC\WRGENOEX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRGENOEX.OBJ goto error

echo [662/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRGENOIM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRGENOIM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRGENOIM.CPP >> TC.RSP
if exist BUILDTC\WRGENOIM.OBJ del BUILDTC\WRGENOIM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRGENOIM.OBJ goto error

echo [663/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODBU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLNODBU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODBU.CPP >> TC.RSP
if exist BUILDTC\WRLNODBU.OBJ del BUILDTC\WRLNODBU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLNODBU.OBJ goto error

echo [664/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLPARS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLPARS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLPARS.CPP >> TC.RSP
if exist BUILDTC\WRLPARS.OBJ del BUILDTC\WRLPARS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLPARS.OBJ goto error

echo [665/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLTOKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLTOKE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLTOKE.CPP >> TC.RSP
if exist BUILDTC\WRLTOKE.OBJ del BUILDTC\WRLTOKE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLTOKE.OBJ goto error

echo [666/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\PERSWRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PERSWRL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\PERSWRL.CPP >> TC.RSP
if exist BUILDTC\PERSWRL.OBJ del BUILDTC\PERSWRL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PERSWRL.OBJ goto error

echo [667/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\READWRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\READWRL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\READWRL.CPP >> TC.RSP
if exist BUILDTC\READWRL.OBJ del BUILDTC\READWRL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\READWRL.OBJ goto error

echo [668/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRITWRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRITWRL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRITWRL.CPP >> TC.RSP
if exist BUILDTC\WRITWRL.OBJ del BUILDTC\WRITWRL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRITWRL.OBJ goto error

echo [669/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRBUINNT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRBUINNT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRBUINNT.CPP >> TC.RSP
if exist BUILDTC\WRBUINNT.OBJ del BUILDTC\WRBUINNT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRBUINNT.OBJ goto error

echo [670/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLCAMMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLCAMMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLCAMMA.CPP >> TC.RSP
if exist BUILDTC\WRLCAMMA.OBJ del BUILDTC\WRLCAMMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLCAMMA.OBJ goto error

echo [671/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLDIAG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLDIAG.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLDIAG.CPP >> TC.RSP
if exist BUILDTC\WRLDIAG.OBJ del BUILDTC\WRLDIAG.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLDIAG.OBJ goto error

echo [672/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLDOCU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLDOCU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLDOCU.CPP >> TC.RSP
if exist BUILDTC\WRLDOCU.OBJ del BUILDTC\WRLDOCU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLDOCU.OBJ goto error

echo [673/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLEXPCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLEXPCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLEXPCO.CPP >> TC.RSP
if exist BUILDTC\WRLEXPCO.OBJ del BUILDTC\WRLEXPCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLEXPCO.OBJ goto error

echo [674/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLFIEDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLFIEDE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLFIEDE.CPP >> TC.RSP
if exist BUILDTC\WRLFIEDE.OBJ del BUILDTC\WRLFIEDE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLFIEDE.OBJ goto error

echo [675/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLFIETY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLFIETY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLFIETY.CPP >> TC.RSP
if exist BUILDTC\WRLFIETY.OBJ del BUILDTC\WRLFIETY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLFIETY.OBJ goto error

echo [676/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLFIEVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLFIEVA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLFIEVA.CPP >> TC.RSP
if exist BUILDTC\WRLFIEVA.OBJ del BUILDTC\WRLFIEVA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLFIEVA.OBJ goto error

echo [677/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLNODE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODE.CPP >> TC.RSP
if exist BUILDTC\WRLNODE.OBJ del BUILDTC\WRLNODE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLNODE.OBJ goto error

echo [678/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLNODFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODFI.CPP >> TC.RSP
if exist BUILDTC\WRLNODFI.OBJ del BUILDTC\WRLNODFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLNODFI.OBJ goto error

echo [679/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODTY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLNODTY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODTY.CPP >> TC.RSP
if exist BUILDTC\WRLNODTY.OBJ del BUILDTC\WRLNODTY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLNODTY.OBJ goto error

echo [680/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLPROT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLPROT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLPROT.CPP >> TC.RSP
if exist BUILDTC\WRLPROT.OBJ del BUILDTC\WRLPROT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLPROT.OBJ goto error

echo [681/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLPROEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLPROEX.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLPROEX.CPP >> TC.RSP
if exist BUILDTC\WRLPROEX.OBJ del BUILDTC\WRLPROEX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLPROEX.OBJ goto error

echo [682/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLRESPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLRESPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLRESPR.CPP >> TC.RSP
if exist BUILDTC\WRLRESPR.OBJ del BUILDTC\WRLRESPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLRESPR.OBJ goto error

echo [683/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLROUTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLROUTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLROUTE.CPP >> TC.RSP
if exist BUILDTC\WRLROUTE.OBJ del BUILDTC\WRLROUTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLROUTE.OBJ goto error

echo [684/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLSCEEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLSCEEX.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLSCEEX.CPP >> TC.RSP
if exist BUILDTC\WRLSCEEX.OBJ del BUILDTC\WRLSCEEX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLSCEEX.OBJ goto error

echo [685/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLSCEIM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLSCEIM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLSCEIM.CPP >> TC.RSP
if exist BUILDTC\WRLSCEIM.OBJ del BUILDTC\WRLSCEIM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLSCEIM.OBJ goto error

echo [686/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLSTAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLSTAT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLSTAT.CPP >> TC.RSP
if exist BUILDTC\WRLSTAT.OBJ del BUILDTC\WRLSTAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLSTAT.OBJ goto error

echo [687/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLTRADE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRLTRADE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLTRADE.CPP >> TC.RSP
if exist BUILDTC\WRLTRADE.OBJ del BUILDTC\WRLTRADE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRLTRADE.OBJ goto error

echo [688/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRFIREPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WRFIREPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRFIREPR.CPP >> TC.RSP
if exist BUILDTC\WRFIREPR.OBJ del BUILDTC\WRFIREPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WRFIREPR.OBJ goto error

echo [689/885] Compiling SRC\MAIN\V\T\PROCESSI\BEZPATTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BEZPATTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PROCESSI\BEZPATTE.CPP >> TC.RSP
if exist BUILDTC\BEZPATTE.OBJ del BUILDTC\BEZPATTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BEZPATTE.OBJ goto error

echo [690/885] Compiling SRC\MAIN\V\T\PROCESSI\SOBOTERE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOBOTERE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PROCESSI\SOBOTERE.CPP >> TC.RSP
if exist BUILDTC\SOBOTERE.OBJ del BUILDTC\SOBOTERE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOBOTERE.OBJ goto error

echo [691/885] Compiling SRC\MAIN\V\T\PROCESSI\SOLBOUTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOLBOUTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PROCESSI\SOLBOUTE.CPP >> TC.RSP
if exist BUILDTC\SOLBOUTE.OBJ del BUILDTC\SOLBOUTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOLBOUTE.OBJ goto error

echo [692/885] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\SNELREFR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SNELREFR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\RAYTRACI\SNELREFR.CPP >> TC.RSP
if exist BUILDTC\SNELREFR.OBJ del BUILDTC\SNELREFR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SNELREFR.OBJ goto error

echo [693/885] Compiling SRC\MAIN\V\T\RENDER\SHADERS\SHADTRAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHADTRAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SHADERS\SHADTRAN.CPP >> TC.RSP
if exist BUILDTC\SHADTRAN.OBJ del BUILDTC\SHADTRAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHADTRAN.OBJ goto error

echo [694/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGBODY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGBODY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGBODY.CPP >> TC.RSP
if exist BUILDTC\CSGBODY.OBJ del BUILDTC\CSGBODY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGBODY.OBJ goto error

echo [695/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGBODOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGBODOP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGBODOP.CPP >> TC.RSP
if exist BUILDTC\CSGBODOP.OBJ del BUILDTC\CSGBODOP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGBODOP.OBJ goto error

echo [696/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSCRMEFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSCRMEFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSCRMEFI.CPP >> TC.RSP
if exist BUILDTC\CSCRMEFI.OBJ del BUILDTC\CSCRMEFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSCRMEFI.OBJ goto error

echo [697/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGDYADI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGDYADI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGDYADI.CPP >> TC.RSP
if exist BUILDTC\CSGDYADI.OBJ del BUILDTC\CSGDYADI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGDYADI.OBJ goto error

echo [698/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGDYASO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGDYASO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGDYASO.CPP >> TC.RSP
if exist BUILDTC\CSGDYASO.OBJ del BUILDTC\CSGDYASO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGDYASO.OBJ goto error

echo [699/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGDYATR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGDYATR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGDYATR.CPP >> TC.RSP
if exist BUILDTC\CSGDYATR.OBJ del BUILDTC\CSGDYATR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGDYATR.OBJ goto error

echo [700/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXAAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGEXAAR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXAAR.CPP >> TC.RSP
if exist BUILDTC\CSGEXAAR.OBJ del BUILDTC\CSGEXAAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGEXAAR.OBJ goto error

echo [701/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXAPL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGEXAPL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXAPL.CPP >> TC.RSP
if exist BUILDTC\CSGEXAPL.OBJ del BUILDTC\CSGEXAPL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGEXAPL.OBJ goto error

echo [702/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXAQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGEXAQU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXAQU.CPP >> TC.RSP
if exist BUILDTC\CSGEXAQU.OBJ del BUILDTC\CSGEXAQU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGEXAQU.OBJ goto error

echo [703/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXATR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGEXATR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXATR.CPP >> TC.RSP
if exist BUILDTC\CSGEXATR.OBJ del BUILDTC\CSGEXATR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGEXATR.OBJ goto error

echo [704/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXPRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGEXPRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXPRE.CPP >> TC.RSP
if exist BUILDTC\CSGEXPRE.OBJ del BUILDTC\CSGEXPRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGEXPRE.OBJ goto error

echo [705/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXPEQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGEXPEQ.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXPEQ.CPP >> TC.RSP
if exist BUILDTC\CSGEXPEQ.OBJ del BUILDTC\CSGEXPEQ.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGEXPEQ.OBJ goto error

echo [706/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGOPEVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGOPEVI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGOPEVI.CPP >> TC.RSP
if exist BUILDTC\CSGOPEVI.OBJ del BUILDTC\CSGOPEVI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGOPEVI.OBJ goto error

echo [707/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPLAEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGPLAEX.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPLAEX.CPP >> TC.RSP
if exist BUILDTC\CSGPLAEX.OBJ del BUILDTC\CSGPLAEX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGPLAEX.OBJ goto error

echo [708/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGPOIAT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIAT.CPP >> TC.RSP
if exist BUILDTC\CSGPOIAT.OBJ del BUILDTC\CSGPOIAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGPOIAT.OBJ goto error

echo [709/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOICA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGPOICA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOICA.CPP >> TC.RSP
if exist BUILDTC\CSGPOICA.OBJ del BUILDTC\CSGPOICA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGPOICA.OBJ goto error

echo [710/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOICL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGPOICL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOICL.CPP >> TC.RSP
if exist BUILDTC\CSGPOICL.OBJ del BUILDTC\CSGPOICL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGPOICL.OBJ goto error

echo [711/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIEV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGPOIEV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIEV.CPP >> TC.RSP
if exist BUILDTC\CSGPOIEV.OBJ del BUILDTC\CSGPOIEV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGPOIEV.OBJ goto error

echo [712/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGPOIPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIPR.CPP >> TC.RSP
if exist BUILDTC\CSGPOIPR.OBJ del BUILDTC\CSGPOIPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGPOIPR.OBJ goto error

echo [713/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIWI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGPOIWI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIWI.CPP >> TC.RSP
if exist BUILDTC\CSGPOIWI.OBJ del BUILDTC\CSGPOIWI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGPOIWI.OBJ goto error

echo [714/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGPOIWO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIWO.CPP >> TC.RSP
if exist BUILDTC\CSGPOIWO.OBJ del BUILDTC\CSGPOIWO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGPOIWO.OBJ goto error

echo [715/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGRAYCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYCL.CPP >> TC.RSP
if exist BUILDTC\CSGRAYCL.OBJ del BUILDTC\CSGRAYCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGRAYCL.OBJ goto error

echo [716/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVBA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSRAEVBA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVBA.CPP >> TC.RSP
if exist BUILDTC\CSRAEVBA.OBJ del BUILDTC\CSRAEVBA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSRAEVBA.OBJ goto error

echo [717/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVCU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSRAEVCU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVCU.CPP >> TC.RSP
if exist BUILDTC\CSRAEVCU.OBJ del BUILDTC\CSRAEVCU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSRAEVCU.OBJ goto error

echo [718/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSRAEVGR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVGR.CPP >> TC.RSP
if exist BUILDTC\CSRAEVGR.OBJ del BUILDTC\CSRAEVGR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSRAEVGR.OBJ goto error

echo [719/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSRAEVQU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVQU.CPP >> TC.RSP
if exist BUILDTC\CSRAEVQU.OBJ del BUILDTC\CSRAEVQU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSRAEVQU.OBJ goto error

echo [720/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSRAEVRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVRE.CPP >> TC.RSP
if exist BUILDTC\CSRAEVRE.OBJ del BUILDTC\CSRAEVRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSRAEVRE.OBJ goto error

echo [721/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYLE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGRAYLE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYLE.CPP >> TC.RSP
if exist BUILDTC\CSGRAYLE.OBJ del BUILDTC\CSGRAYLE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGRAYLE.OBJ goto error

echo [722/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRALEBA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSRALEBA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRALEBA.CPP >> TC.RSP
if exist BUILDTC\CSRALEBA.OBJ del BUILDTC\CSRALEBA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSRALEBA.OBJ goto error

echo [723/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRALEQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSRALEQU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRALEQU.CPP >> TC.RSP
if exist BUILDTC\CSRALEQU.OBJ del BUILDTC\CSRALEQU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSRALEQU.OBJ goto error

echo [724/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYPL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGRAYPL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYPL.CPP >> TC.RSP
if exist BUILDTC\CSGRAYPL.OBJ del BUILDTC\CSGRAYPL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGRAYPL.OBJ goto error

echo [725/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRASUEV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSRASUEV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRASUEV.CPP >> TC.RSP
if exist BUILDTC\CSRASUEV.OBJ del BUILDTC\CSRASUEV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSRASUEV.OBJ goto error

echo [726/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGRAYWO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYWO.CPP >> TC.RSP
if exist BUILDTC\CSGRAYWO.OBJ del BUILDTC\CSGRAYWO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGRAYWO.OBJ goto error

echo [727/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRORACL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSRORACL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRORACL.CPP >> TC.RSP
if exist BUILDTC\CSRORACL.OBJ del BUILDTC\CSRORACL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSRORACL.OBJ goto error

echo [728/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGSOLBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGSOLBO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGSOLBO.CPP >> TC.RSP
if exist BUILDTC\CSGSOLBO.OBJ del BUILDTC\CSGSOLBO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGSOLBO.OBJ goto error

echo [729/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGSOLEQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGSOLEQ.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGSOLEQ.CPP >> TC.RSP
if exist BUILDTC\CSGSOLEQ.OBJ del BUILDTC\CSGSOLEQ.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGSOLEQ.OBJ goto error

echo [730/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGTREE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGTREE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGTREE.CPP >> TC.RSP
if exist BUILDTC\CSGTREE.OBJ del BUILDTC\CSGTREE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGTREE.OBJ goto error

echo [731/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGVERST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGVERST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGVERST.CPP >> TC.RSP
if exist BUILDTC\CSGVERST.OBJ del BUILDTC\CSGVERST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGVERST.OBJ goto error

echo [732/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOBSLEBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOBSLEBO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOBSLEBO.CPP >> TC.RSP
if exist BUILDTC\DOBSLEBO.OBJ del BUILDTC\DOBSLEBO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOBSLEBO.OBJ goto error

echo [733/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOBSLEPO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOBSLEPO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOBSLEPO.CPP >> TC.RSP
if exist BUILDTC\DOBSLEPO.OBJ del BUILDTC\DOBSLEPO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOBSLEPO.OBJ goto error

echo [734/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOBSPNO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOBSPNO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOBSPNO.CPP >> TC.RSP
if exist BUILDTC\DOOBSPNO.OBJ del BUILDTC\DOOBSPNO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOBSPNO.OBJ goto error

echo [735/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOBSPALI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOBSPALI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOBSPALI.CPP >> TC.RSP
if exist BUILDTC\DOBSPALI.OBJ del BUILDTC\DOBSPALI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOBSPALI.OBJ goto error

echo [736/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOBSPTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOBSPTR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOBSPTR.CPP >> TC.RSP
if exist BUILDTC\DOOBSPTR.OBJ del BUILDTC\DOOBSPTR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOBSPTR.OBJ goto error

echo [737/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOLIBLGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOLIBLGR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOLIBLGR.CPP >> TC.RSP
if exist BUILDTC\DOLIBLGR.OBJ del BUILDTC\DOLIBLGR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOLIBLGR.OBJ goto error

echo [738/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOMMAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOMMAP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOMMAP.CPP >> TC.RSP
if exist BUILDTC\DOOMMAP.OBJ del BUILDTC\DOOMMAP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOMMAP.OBJ goto error

echo [739/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMADYST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMADYST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMADYST.CPP >> TC.RSP
if exist BUILDTC\DOMADYST.OBJ del BUILDTC\DOMADYST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMADYST.OBJ goto error

echo [740/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMALIFR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMALIFR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMALIFR.CPP >> TC.RSP
if exist BUILDTC\DOMALIFR.OBJ del BUILDTC\DOMALIFR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMALIFR.OBJ goto error

echo [741/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMALISF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMALISF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMALISF.CPP >> TC.RSP
if exist BUILDTC\DOMALISF.OBJ del BUILDTC\DOMALISF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMALISF.OBJ goto error

echo [742/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMATHCA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMATHCA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMATHCA.CPP >> TC.RSP
if exist BUILDTC\DOMATHCA.OBJ del BUILDTC\DOMATHCA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMATHCA.OBJ goto error

echo [743/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMATHTY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMATHTY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMATHTY.CPP >> TC.RSP
if exist BUILDTC\DOMATHTY.OBJ del BUILDTC\DOMATHTY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMATHTY.OBJ goto error

echo [744/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMAVECO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMAVECO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMAVECO.CPP >> TC.RSP
if exist BUILDTC\DOMAVECO.OBJ del BUILDTC\DOMAVECO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMAVECO.OBJ goto error

echo [745/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOPLAGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOPLAGE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOPLAGE.CPP >> TC.RSP
if exist BUILDTC\DOOPLAGE.OBJ del BUILDTC\DOOPLAGE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOPLAGE.OBJ goto error

echo [746/885] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOSEREPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOSEREPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOSEREPA.CPP >> TC.RSP
if exist BUILDTC\DOSEREPA.OBJ del BUILDTC\DOSEREPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOSEREPA.OBJ goto error

echo [747/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\SCENWALK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCENWALK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\SCENWALK.CPP >> TC.RSP
if exist BUILDTC\SCENWALK.OBJ del BUILDTC\SCENWALK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCENWALK.OBJ goto error

echo [748/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\WALKCOMM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WALKCOMM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\WALKCOMM.CPP >> TC.RSP
if exist BUILDTC\WALKCOMM.OBJ del BUILDTC\WALKCOMM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WALKCOMM.OBJ goto error

echo [749/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\WALCOMSO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WALCOMSO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\WALCOMSO.CPP >> TC.RSP
if exist BUILDTC\WALCOMSO.OBJ del BUILDTC\WALCOMSO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WALCOMSO.OBJ goto error

echo [750/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOBLSEEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOBLSEEL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOBLSEEL.CPP >> TC.RSP
if exist BUILDTC\DOBLSEEL.OBJ del BUILDTC\DOBLSEEL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOBLSEEL.OBJ goto error

echo [751/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOLISIEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOLISIEL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOLISIEL.CPP >> TC.RSP
if exist BUILDTC\DOLISIEL.OBJ del BUILDTC\DOLISIEL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOLISIEL.OBJ goto error

echo [752/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOLISIEP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOLISIEP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOLISIEP.CPP >> TC.RSP
if exist BUILDTC\DOLISIEP.OBJ del BUILDTC\DOLISIEP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOLISIEP.OBJ goto error

echo [753/885] Compiling SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOOMAPSU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOMAPSU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOOMAPSU.CPP >> TC.RSP
if exist BUILDTC\DOOMAPSU.OBJ del BUILDTC\DOOMAPSU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOMAPSU.OBJ goto error

echo [754/885] Compiling SRC\MAIN\V\T\GUI\CAMCONWA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CAMCONWA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\GUI\CAMCONWA.CPP >> TC.RSP
if exist BUILDTC\CAMCONWA.OBJ del BUILDTC\CAMCONWA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMCONWA.OBJ goto error

echo [755/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\DOODEMPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOODEMPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\DOOM\DOODEMPE.CPP >> TC.RSP
if exist BUILDTC\DOODEMPE.OBJ del BUILDTC\DOODEMPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOODEMPE.OBJ goto error

echo [756/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\DOOMAPPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOMAPPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\DOOM\DOOMAPPE.CPP >> TC.RSP
if exist BUILDTC\DOOMAPPE.OBJ del BUILDTC\DOOMAPPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOMAPPE.OBJ goto error

echo [757/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\DOOWADPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOWADPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\DOOM\DOOWADPE.CPP >> TC.RSP
if exist BUILDTC\DOOWADPE.OBJ del BUILDTC\DOOWADPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOWADPE.OBJ goto error

echo [758/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\WAD\DOOLUMKI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOLUMKI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\DOOM\WAD\DOOLUMKI.CPP >> TC.RSP
if exist BUILDTC\DOOLUMKI.OBJ del BUILDTC\DOOLUMKI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOLUMKI.OBJ goto error

echo [759/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\WAD\WADARCPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WADARCPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\DOOM\WAD\WADARCPE.CPP >> TC.RSP
if exist BUILDTC\WADARCPE.OBJ del BUILDTC\WADARCPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WADARCPE.OBJ goto error

echo [760/885] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\WAD\WADDIREC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WADDIREC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\GEOMETRY\DOOM\WAD\WADDIREC.CPP >> TC.RSP
if exist BUILDTC\WADDIREC.OBJ del BUILDTC\WADDIREC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WADDIREC.OBJ goto error

echo [761/885] Compiling SRC\MAIN\V\T\IO\IMAGE\IMAPERPC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMAPERPC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\IMAPERPC.CPP >> TC.RSP
if exist BUILDTC\IMAPERPC.OBJ del BUILDTC\IMAPERPC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMAPERPC.OBJ goto error

echo [762/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOCOMAPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOCOMAPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOCOMAPE.CPP >> TC.RSP
if exist BUILDTC\DOCOMAPE.OBJ del BUILDTC\DOCOMAPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOCOMAPE.OBJ goto error

echo [763/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOOLUMBY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOLUMBY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOOLUMBY.CPP >> TC.RSP
if exist BUILDTC\DOOLUMBY.OBJ del BUILDTC\DOOLUMBY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOLUMBY.OBJ goto error

echo [764/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOMAMEPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMAMEPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOMAMEPE.CPP >> TC.RSP
if exist BUILDTC\DOMAMEPE.OBJ del BUILDTC\DOMAMEPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMAMEPE.OBJ goto error

echo [765/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOOPALPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOPALPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOOPALPE.CPP >> TC.RSP
if exist BUILDTC\DOOPALPE.OBJ del BUILDTC\DOOPALPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOPALPE.OBJ goto error

echo [766/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOOPICPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOPICPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOOPICPE.CPP >> TC.RSP
if exist BUILDTC\DOOPICPE.OBJ del BUILDTC\DOOPICPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOPICPE.OBJ goto error

echo [767/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOSPFRPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOSPFRPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOSPFRPE.CPP >> TC.RSP
if exist BUILDTC\DOSPFRPE.OBJ del BUILDTC\DOSPFRPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOSPFRPE.OBJ goto error

echo [768/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTESCPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOTESCPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTESCPE.CPP >> TC.RSP
if exist BUILDTC\DOTESCPE.OBJ del BUILDTC\DOTESCPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOTESCPE.OBJ goto error

echo [769/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTECOPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOTECOPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTECOPE.CPP >> TC.RSP
if exist BUILDTC\DOTECOPE.OBJ del BUILDTC\DOTECOPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOTECOPE.OBJ goto error

echo [770/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTEDEPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOTEDEPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTEDEPE.CPP >> TC.RSP
if exist BUILDTC\DOTEDEPE.OBJ del BUILDTC\DOTEDEPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOTEDEPE.OBJ goto error

echo [771/885] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTELUPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOTELUPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTELUPE.CPP >> TC.RSP
if exist BUILDTC\DOTELUPE.OBJ del BUILDTC\DOTELUPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOTELUPE.OBJ goto error

echo [772/885] Compiling SRC\MAIN\V\T\IO\MUSIC\GUSPATPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GUSPATPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\MUSIC\GUSPATPE.CPP >> TC.RSP
if exist BUILDTC\GUSPATPE.OBJ del BUILDTC\GUSPATPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GUSPATPE.OBJ goto error

echo [773/885] Compiling SRC\MAIN\V\T\IO\MUSIC\MIDIPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDIPERS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\MUSIC\MIDIPERS.CPP >> TC.RSP
if exist BUILDTC\MIDIPERS.OBJ del BUILDTC\MIDIPERS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDIPERS.OBJ goto error

echo [774/885] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\DMGUPAMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DMGUPAMP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\MUSIC\DOOM\DMGUPAMP.CPP >> TC.RSP
if exist BUILDTC\DMGUPAMP.OBJ del BUILDTC\DMGUPAMP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DMGUPAMP.OBJ goto error

echo [775/885] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\DMINBAPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DMINBAPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\MUSIC\DOOM\DMINBAPE.CPP >> TC.RSP
if exist BUILDTC\DMINBAPE.OBJ del BUILDTC\DMINBAPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DMINBAPE.OBJ goto error

echo [776/885] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\MUSHEADE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MUSHEADE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\MUSIC\DOOM\MUSHEADE.CPP >> TC.RSP
if exist BUILDTC\MUSHEADE.OBJ del BUILDTC\MUSHEADE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MUSHEADE.OBJ goto error

echo [777/885] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\MUSPERSI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MUSPERSI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\MUSIC\DOOM\MUSPERSI.CPP >> TC.RSP
if exist BUILDTC\MUSPERSI.OBJ del BUILDTC\MUSPERSI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MUSPERSI.OBJ goto error

echo [778/885] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\MUSSCORE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MUSSCORE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\MUSIC\DOOM\MUSSCORE.CPP >> TC.RSP
if exist BUILDTC\MUSSCORE.OBJ del BUILDTC\MUSSCORE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MUSSCORE.OBJ goto error

echo [779/885] Compiling SRC\MAIN\V\T\IO\SOUND\DMPCSPPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DMPCSPPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\SOUND\DMPCSPPE.CPP >> TC.RSP
if exist BUILDTC\DMPCSPPE.OBJ del BUILDTC\DMPCSPPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DMPCSPPE.OBJ goto error

echo [780/885] Compiling SRC\MAIN\V\T\IO\SOUND\DMXSOUPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DMXSOUPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\SOUND\DMXSOUPE.CPP >> TC.RSP
if exist BUILDTC\DMXSOUPE.OBJ del BUILDTC\DMXSOUPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DMXSOUPE.OBJ goto error

echo [781/885] Compiling SRC\MAIN\V\T\IO\SOUND\DOOM\DOSOLUPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOSOLUPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\SOUND\DOOM\DOSOLUPE.CPP >> TC.RSP
if exist BUILDTC\DOSOLUPE.OBJ del BUILDTC\DOSOLUPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOSOLUPE.OBJ goto error

echo [782/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOCOLMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOCOLMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOCOLMA.CPP >> TC.RSP
if exist BUILDTC\DOOCOLMA.OBJ del BUILDTC\DOOCOLMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOCOLMA.OBJ goto error

echo [783/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOCOLM1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOCOLM1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOCOLM1.CPP >> TC.RSP
if exist BUILDTC\DOOCOLM1.OBJ del BUILDTC\DOOCOLM1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOCOLM1.OBJ goto error

echo [784/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOMAPME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOMAPME.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOMAPME.CPP >> TC.RSP
if exist BUILDTC\DOOMAPME.OBJ del BUILDTC\DOOMAPME.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOMAPME.OBJ goto error

echo [785/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOMPICT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOMPICT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOMPICT.CPP >> TC.RSP
if exist BUILDTC\DOOMPICT.OBJ del BUILDTC\DOOMPICT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOMPICT.OBJ goto error

echo [786/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOPICAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOPICAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOPICAN.CPP >> TC.RSP
if exist BUILDTC\DOOPICAN.OBJ del BUILDTC\DOOPICAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOPICAN.OBJ goto error

echo [787/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOPIANRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOPIANRA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOPIANRA.CPP >> TC.RSP
if exist BUILDTC\DOPIANRA.OBJ del BUILDTC\DOPIANRA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOPIANRA.OBJ goto error

echo [788/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOSKYFA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOSKYFA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOSKYFA.CPP >> TC.RSP
if exist BUILDTC\DOOSKYFA.OBJ del BUILDTC\DOOSKYFA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOSKYFA.OBJ goto error

echo [789/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOSPRFR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOSPRFR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOSPRFR.CPP >> TC.RSP
if exist BUILDTC\DOOSPRFR.OBJ del BUILDTC\DOOSPRFR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOSPRFR.OBJ goto error

echo [790/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOTEXSC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOTEXSC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOTEXSC.CPP >> TC.RSP
if exist BUILDTC\DOOTEXSC.OBJ del BUILDTC\DOOTEXSC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOTEXSC.OBJ goto error

echo [791/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOTEXDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOTEXDE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOTEXDE.CPP >> TC.RSP
if exist BUILDTC\DOOTEXDE.OBJ del BUILDTC\DOOTEXDE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOTEXDE.OBJ goto error

echo [792/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOTEXLU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOTEXLU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOTEXLU.CPP >> TC.RSP
if exist BUILDTC\DOOTEXLU.OBJ del BUILDTC\DOOTEXLU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOTEXLU.OBJ goto error

echo [793/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOSOULU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOSOULU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOSOULU.CPP >> TC.RSP
if exist BUILDTC\DOOSOULU.OBJ del BUILDTC\DOOSOULU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOSOULU.OBJ goto error

echo [794/885] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOMAPSO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOMAPSO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\DOOM\DOOMAPSO.CPP >> TC.RSP
if exist BUILDTC\DOOMAPSO.OBJ del BUILDTC\DOOMAPSO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOMAPSO.OBJ goto error

echo [795/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDISEQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDISEQU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDISEQU.CPP >> TC.RSP
if exist BUILDTC\MIDISEQU.OBJ del BUILDTC\MIDISEQU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDISEQU.OBJ goto error

echo [796/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\GENEMIDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GENEMIDI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\GENEMIDI.CPP >> TC.RSP
if exist BUILDTC\GENEMIDI.OBJ del BUILDTC\GENEMIDI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GENEMIDI.OBJ goto error

echo [797/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDIACCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDIACCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDIACCO.CPP >> TC.RSP
if exist BUILDTC\MIDIACCO.OBJ del BUILDTC\MIDIACCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDIACCO.OBJ goto error

echo [798/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDDEVOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDDEVOU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDDEVOU.CPP >> TC.RSP
if exist BUILDTC\MIDDEVOU.OBJ del BUILDTC\MIDDEVOU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDDEVOU.OBJ goto error

echo [799/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDIEVEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDIEVEN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDIEVEN.CPP >> TC.RSP
if exist BUILDTC\MIDIEVEN.OBJ del BUILDTC\MIDIEVEN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDIEVEN.OBJ goto error

echo [800/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDEVECO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDEVECO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDEVECO.CPP >> TC.RSP
if exist BUILDTC\MIDEVECO.OBJ del BUILDTC\MIDEVECO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDEVECO.OBJ goto error

echo [801/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDEVECT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDEVECT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDEVECT.CPP >> TC.RSP
if exist BUILDTC\MIDEVECT.OBJ del BUILDTC\MIDEVECT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDEVECT.OBJ goto error

echo [802/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIEVMETY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIEVMETY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIEVMETY.CPP >> TC.RSP
if exist BUILDTC\MIEVMETY.OBJ del BUILDTC\MIEVMETY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIEVMETY.OBJ goto error

echo [803/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDLIVSY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDLIVSY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDLIVSY.CPP >> TC.RSP
if exist BUILDTC\MIDLIVSY.OBJ del BUILDTC\MIDLIVSY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDLIVSY.OBJ goto error

echo [804/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDINOTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDINOTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDINOTE.CPP >> TC.RSP
if exist BUILDTC\MIDINOTE.OBJ del BUILDTC\MIDINOTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDINOTE.OBJ goto error

echo [805/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDIPLAY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDIPLAY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDIPLAY.CPP >> TC.RSP
if exist BUILDTC\MIDIPLAY.OBJ del BUILDTC\MIDIPLAY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDIPLAY.OBJ goto error

echo [806/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDPORSY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDPORSY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDPORSY.CPP >> TC.RSP
if exist BUILDTC\MIDPORSY.OBJ del BUILDTC\MIDPORSY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDPORSY.OBJ goto error

echo [807/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDISEQR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDISEQR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDISEQR.CPP >> TC.RSP
if exist BUILDTC\MIDISEQR.OBJ del BUILDTC\MIDISEQR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDISEQR.OBJ goto error

echo [808/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDTEMMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDTEMMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDTEMMA.CPP >> TC.RSP
if exist BUILDTC\MIDTEMMA.OBJ del BUILDTC\MIDTEMMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDTEMMA.OBJ goto error

echo [809/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDITRAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDITRAC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\MIDITRAC.CPP >> TC.RSP
if exist BUILDTC\MIDITRAC.OBJ del BUILDTC\MIDITRAC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDITRAC.OBJ goto error

echo [810/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMENVELO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMENVELO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMENVELO.CPP >> TC.RSP
if exist BUILDTC\FMENVELO.OBJ del BUILDTC\FMENVELO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMENVELO.OBJ goto error

echo [811/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMENVCUR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMENVCUR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMENVCUR.CPP >> TC.RSP
if exist BUILDTC\FMENVCUR.OBJ del BUILDTC\FMENVCUR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMENVCUR.OBJ goto error

echo [812/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMINSTRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMINSTRU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMINSTRU.CPP >> TC.RSP
if exist BUILDTC\FMINSTRU.OBJ del BUILDTC\FMINSTRU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMINSTRU.OBJ goto error

echo [813/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMINSBAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMINSBAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMINSBAN.CPP >> TC.RSP
if exist BUILDTC\FMINSBAN.OBJ del BUILDTC\FMINSBAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMINSBAN.OBJ goto error

echo [814/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMINSPAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMINSPAR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMINSPAR.CPP >> TC.RSP
if exist BUILDTC\FMINSPAR.OBJ del BUILDTC\FMINSPAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMINSPAR.OBJ goto error

echo [815/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMNOTES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMNOTES.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMNOTES.CPP >> TC.RSP
if exist BUILDTC\FMNOTES.OBJ del BUILDTC\FMNOTES.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMNOTES.OBJ goto error

echo [816/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMOPERAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMOPERAT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMOPERAT.CPP >> TC.RSP
if exist BUILDTC\FMOPERAT.OBJ del BUILDTC\FMOPERAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMOPERAT.OBJ goto error

echo [817/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMPLAVOI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMPLAVOI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMPLAVOI.CPP >> TC.RSP
if exist BUILDTC\FMPLAVOI.OBJ del BUILDTC\FMPLAVOI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMPLAVOI.OBJ goto error

echo [818/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMSYNTHE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMSYNTHE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMSYNTHE.CPP >> TC.RSP
if exist BUILDTC\FMSYNTHE.OBJ del BUILDTC\FMSYNTHE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMSYNTHE.OBJ goto error

echo [819/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMSYNOPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMSYNOPE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMSYNOPE.CPP >> TC.RSP
if exist BUILDTC\FMSYNOPE.OBJ del BUILDTC\FMSYNOPE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMSYNOPE.OBJ goto error

echo [820/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMSYNVOI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMSYNVOI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMSYNVOI.CPP >> TC.RSP
if exist BUILDTC\FMSYNVOI.OBJ del BUILDTC\FMSYNVOI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMSYNVOI.OBJ goto error

echo [821/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMVOICE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMVOICE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMVOICE.CPP >> TC.RSP
if exist BUILDTC\FMVOICE.OBJ del BUILDTC\FMVOICE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMVOICE.OBJ goto error

echo [822/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMVOIMON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMVOIMON.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMVOIMON.CPP >> TC.RSP
if exist BUILDTC\FMVOIMON.OBJ del BUILDTC\FMVOIMON.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMVOIMON.OBJ goto error

echo [823/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMVOIWAV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMVOIWAV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMVOIWAV.CPP >> TC.RSP
if exist BUILDTC\FMVOIWAV.OBJ del BUILDTC\FMVOIWAV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMVOIWAV.OBJ goto error

echo [824/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\MIDINOT1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIDINOT1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\MIDINOT1.CPP >> TC.RSP
if exist BUILDTC\MIDINOT1.OBJ del BUILDTC\MIDINOT1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIDINOT1.OBJ goto error

echo [825/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLCHIP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OPLCHIP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLCHIP.CPP >> TC.RSP
if exist BUILDTC\OPLCHIP.OBJ del BUILDTC\OPLCHIP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OPLCHIP.OBJ goto error

echo [826/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLOPERA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OPLOPERA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLOPERA.CPP >> TC.RSP
if exist BUILDTC\OPLOPERA.OBJ del BUILDTC\OPLOPERA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OPLOPERA.OBJ goto error

echo [827/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLREGTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OPLREGTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLREGTE.CPP >> TC.RSP
if exist BUILDTC\OPLREGTE.OBJ del BUILDTC\OPLREGTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OPLREGTE.OBJ goto error

echo [828/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLREGIS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OPLREGIS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLREGIS.CPP >> TC.RSP
if exist BUILDTC\OPLREGIS.OBJ del BUILDTC\OPLREGIS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OPLREGIS.OBJ goto error

echo [829/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLSYNTH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OPLSYNTH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLSYNTH.CPP >> TC.RSP
if exist BUILDTC\OPLSYNTH.OBJ del BUILDTC\OPLSYNTH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OPLSYNTH.OBJ goto error

echo [830/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLSYNVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OPLSYNVO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLSYNVO.CPP >> TC.RSP
if exist BUILDTC\OPLSYNVO.OBJ del BUILDTC\OPLSYNVO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OPLSYNVO.OBJ goto error

echo [831/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLWAVTA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OPLWAVTA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLWAVTA.CPP >> TC.RSP
if exist BUILDTC\OPLWAVTA.OBJ del BUILDTC\OPLWAVTA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OPLWAVTA.OBJ goto error

echo [832/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\PLAYVOIC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PLAYVOIC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\PLAYVOIC.CPP >> TC.RSP
if exist BUILDTC\PLAYVOIC.OBJ del BUILDTC\PLAYVOIC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PLAYVOIC.OBJ goto error

echo [833/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPENVE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMPENVE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPENVE.CPP >> TC.RSP
if exist BUILDTC\SAMPENVE.OBJ del BUILDTC\SAMPENVE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMPENVE.OBJ goto error

echo [834/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMENVCU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMENVCU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMENVCU.CPP >> TC.RSP
if exist BUILDTC\SAMENVCU.OBJ del BUILDTC\SAMENVCU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMENVCU.OBJ goto error

echo [835/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMENVST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMENVST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMENVST.CPP >> TC.RSP
if exist BUILDTC\SAMENVST.OBJ del BUILDTC\SAMENVST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMENVST.OBJ goto error

echo [836/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPINST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMPINST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPINST.CPP >> TC.RSP
if exist BUILDTC\SAMPINST.OBJ del BUILDTC\SAMPINST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMPINST.OBJ goto error

echo [837/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMINSBA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMINSBA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMINSBA.CPP >> TC.RSP
if exist BUILDTC\SAMINSBA.OBJ del BUILDTC\SAMINSBA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMINSBA.OBJ goto error

echo [838/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMINSMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMINSMA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMINSMA.CPP >> TC.RSP
if exist BUILDTC\SAMINSMA.OBJ del BUILDTC\SAMINSMA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMINSMA.OBJ goto error

echo [839/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMINSPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMINSPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMINSPA.CPP >> TC.RSP
if exist BUILDTC\SAMINSPA.OBJ del BUILDTC\SAMINSPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMINSPA.OBJ goto error

echo [840/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPOSCI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMPOSCI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPOSCI.CPP >> TC.RSP
if exist BUILDTC\SAMPOSCI.OBJ del BUILDTC\SAMPOSCI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMPOSCI.OBJ goto error

echo [841/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPREGI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMPREGI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPREGI.CPP >> TC.RSP
if exist BUILDTC\SAMPREGI.OBJ del BUILDTC\SAMPREGI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMPREGI.OBJ goto error

echo [842/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMREGTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMREGTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMREGTE.CPP >> TC.RSP
if exist BUILDTC\SAMREGTE.OBJ del BUILDTC\SAMREGTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMREGTE.OBJ goto error

echo [843/885] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMVOIMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAMVOIMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMVOIMO.CPP >> TC.RSP
if exist BUILDTC\SAMVOIMO.OBJ del BUILDTC\SAMVOIMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAMVOIMO.OBJ goto error

echo [844/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCSPESOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PCSPESOU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\PCSPESOU.CPP >> TC.RSP
if exist BUILDTC\PCSPESOU.OBJ del BUILDTC\PCSPESOU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PCSPESOU.OBJ goto error

echo [845/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCSPSOSY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PCSPSOSY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\PCSPSOSY.CPP >> TC.RSP
if exist BUILDTC\PCSPSOSY.OBJ del BUILDTC\PCSPSOSY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PCSPSOSY.OBJ goto error

echo [846/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PCMSOUND.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUND.CPP >> TC.RSP
if exist BUILDTC\PCMSOUND.OBJ del BUILDTC\PCMSOUND.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PCMSOUND.OBJ goto error

echo [847/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PCMSOUCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUCO.CPP >> TC.RSP
if exist BUILDTC\PCMSOUCO.OBJ del BUILDTC\PCMSOUCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PCMSOUCO.OBJ goto error

echo [848/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PCMSOUOU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUOU.CPP >> TC.RSP
if exist BUILDTC\PCMSOUOU.OBJ del BUILDTC\PCMSOUOU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PCMSOUOU.OBJ goto error

echo [849/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUPL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PCMSOUPL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUPL.CPP >> TC.RSP
if exist BUILDTC\PCMSOUPL.OBJ del BUILDTC\PCMSOUPL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PCMSOUPL.OBJ goto error

echo [850/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\SIPCSOOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SIPCSOOU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\SIPCSOOU.CPP >> TC.RSP
if exist BUILDTC\SIPCSOOU.OBJ del BUILDTC\SIPCSOOU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SIPCSOOU.OBJ goto error

echo [851/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\SOUNDEVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOUNDEVI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\SOUNDEVI.CPP >> TC.RSP
if exist BUILDTC\SOUNDEVI.OBJ del BUILDTC\SOUNDEVI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOUNDEVI.OBJ goto error

echo [852/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\SOUNMIXE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOUNMIXE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\SOUNMIXE.CPP >> TC.RSP
if exist BUILDTC\SOUNMIXE.OBJ del BUILDTC\SOUNMIXE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOUNMIXE.OBJ goto error

echo [853/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\VIRSOUDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VIRSOUDE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\VIRSOUDE.CPP >> TC.RSP
if exist BUILDTC\VIRSOUDE.OBJ del BUILDTC\VIRSOUDE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VIRSOUDE.OBJ goto error

echo [854/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\SOUNSOUR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOUNSOUR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\SOUNSOUR.CPP >> TC.RSP
if exist BUILDTC\SOUNSOUR.OBJ del BUILDTC\SOUNSOUR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOUNSOUR.OBJ goto error

echo [855/885] Compiling SRC\MAIN\V\T\MEDIA\SOUND\AUDIO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\AUDIO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\SOUND\AUDIO.CPP >> TC.RSP
if exist BUILDTC\AUDIO.OBJ del BUILDTC\AUDIO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\AUDIO.OBJ goto error

echo [856/885] Compiling SRC\MAIN\V\T\NUMEANAL\FIXPOIAR\FIXEPOIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FIXEPOIN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\FIXPOIAR\FIXEPOIN.CPP >> TC.RSP
if exist BUILDTC\FIXEPOIN.OBJ del BUILDTC\FIXEPOIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FIXEPOIN.OBJ goto error

echo [857/885] Compiling SRC\MAIN\V\T\NUMEANAL\LOOUPTAB\LOUPTATR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LOUPTATR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\NUMEANAL\LOOUPTAB\LOUPTATR.CPP >> TC.RSP
if exist BUILDTC\LOUPTATR.OBJ del BUILDTC\LOUPTATR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LOUPTATR.OBJ goto error

echo [858/885] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOMDEMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOMDEMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PHYSICS\DOOM\DOOMDEMO.CPP >> TC.RSP
if exist BUILDTC\DOOMDEMO.OBJ del BUILDTC\DOOMDEMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOMDEMO.OBJ goto error

echo [859/885] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOODEMPL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOODEMPL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PHYSICS\DOOM\DOODEMPL.CPP >> TC.RSP
if exist BUILDTC\DOODEMPL.OBJ del BUILDTC\DOODEMPL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOODEMPL.OBJ goto error

echo [860/885] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOMAPCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOMAPCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PHYSICS\DOOM\DOOMAPCO.CPP >> TC.RSP
if exist BUILDTC\DOOMAPCO.OBJ del BUILDTC\DOOMAPCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOMAPCO.OBJ goto error

echo [861/885] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOPLAMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOPLAMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PHYSICS\DOOM\DOOPLAMO.CPP >> TC.RSP
if exist BUILDTC\DOOPLAMO.OBJ del BUILDTC\DOOPLAMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOPLAMO.OBJ goto error

echo [862/885] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOSCEWA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOSCEWA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PHYSICS\DOOM\DOOSCEWA.CPP >> TC.RSP
if exist BUILDTC\DOOSCEWA.OBJ del BUILDTC\DOOSCEWA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOSCEWA.OBJ goto error

echo [863/885] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOTICCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOOTICCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\PHYSICS\DOOM\DOOTICCO.CPP >> TC.RSP
if exist BUILDTC\DOOTICCO.OBJ del BUILDTC\DOOTICCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOOTICCO.OBJ goto error

echo [864/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBSLEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOBSLEPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOBSLEPA.CPP >> TC.RSP
if exist BUILDTC\DOBSLEPA.OBJ del BUILDTC\DOBSLEPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOBSLEPA.OBJ goto error

echo [865/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBLSEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOBLSEPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOBLSEPA.CPP >> TC.RSP
if exist BUILDTC\DOBLSEPA.OBJ del BUILDTC\DOBLSEPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOBLSEPA.OBJ goto error

echo [866/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBSNOPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOBSNOPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOBSNOPA.CPP >> TC.RSP
if exist BUILDTC\DOBSNOPA.OBJ del BUILDTC\DOBSNOPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOBSNOPA.OBJ goto error

echo [867/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBSTRLA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOBSTRLA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOBSTRLA.CPP >> TC.RSP
if exist BUILDTC\DOBSTRLA.OBJ del BUILDTC\DOBSTRLA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOBSTRLA.OBJ goto error

echo [868/885] Compiling SRC\MAIN\V\T\RENDER\MUSIC\FMINVIP1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FMINVIP1.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\MUSIC\FMINVIP1.CPP >> TC.RSP
if exist BUILDTC\FMINVIP1.OBJ del BUILDTC\FMINVIP1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FMINVIP1.OBJ goto error

echo [869/885] Compiling SRC\MAIN\V\T\RENDER\MUSIC\INVIEPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INVIEPAI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\MUSIC\INVIEPAI.CPP >> TC.RSP
if exist BUILDTC\INVIEPAI.OBJ del BUILDTC\INVIEPAI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INVIEPAI.OBJ goto error

echo [870/885] Compiling SRC\MAIN\V\T\RENDER\MUSIC\SAINVIPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SAINVIPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\MUSIC\SAINVIPA.CPP >> TC.RSP
if exist BUILDTC\SAINVIPA.OBJ del BUILDTC\SAINVIPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SAINVIPA.OBJ goto error

echo [871/885] Compiling SRC\MAIN\V\T\RENDER\MUSIC\PIAROPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PIAROPAI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\MUSIC\PIAROPAI.CPP >> TC.RSP
if exist BUILDTC\PIAROPAI.OBJ del BUILDTC\PIAROPAI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PIAROPAI.OBJ goto error

echo [872/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBSTRPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOBSTRPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOBSTRPA.CPP >> TC.RSP
if exist BUILDTC\DOBSTRPA.OBJ del BUILDTC\DOBSTRPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOBSTRPA.OBJ goto error

echo [873/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOCOMAPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOCOMAPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOCOMAPA.CPP >> TC.RSP
if exist BUILDTC\DOCOMAPA.OBJ del BUILDTC\DOCOMAPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOCOMAPA.OBJ goto error

echo [874/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOLIBLGP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOLIBLGP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOLIBLGP.CPP >> TC.RSP
if exist BUILDTC\DOLIBLGP.OBJ del BUILDTC\DOLIBLGP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOLIBLGP.OBJ goto error

echo [875/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOLISEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOLISEPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOLISEPA.CPP >> TC.RSP
if exist BUILDTC\DOLISEPA.OBJ del BUILDTC\DOLISEPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOLISEPA.OBJ goto error

echo [876/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOMALIPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMALIPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOMALIPA.CPP >> TC.RSP
if exist BUILDTC\DOMALIPA.OBJ del BUILDTC\DOMALIPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMALIPA.OBJ goto error

echo [877/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOMATHPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMATHPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOMATHPA.CPP >> TC.RSP
if exist BUILDTC\DOMATHPA.OBJ del BUILDTC\DOMATHPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMATHPA.OBJ goto error

echo [878/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOMAVEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOMAVEPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOMAVEPA.CPP >> TC.RSP
if exist BUILDTC\DOMAVEPA.OBJ del BUILDTC\DOMAVEPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOMAVEPA.OBJ goto error

echo [879/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOSEFLPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOSEFLPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOSEFLPA.CPP >> TC.RSP
if exist BUILDTC\DOSEFLPA.OBJ del BUILDTC\DOSEFLPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOSEFLPA.OBJ goto error

echo [880/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOSEMEGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOSEMEGR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOSEMEGR.CPP >> TC.RSP
if exist BUILDTC\DOSEMEGR.OBJ del BUILDTC\DOSEMEGR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOSEMEGR.OBJ goto error

echo [881/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOSEREPP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOSEREPP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOSEREPP.CPP >> TC.RSP
if exist BUILDTC\DOSEREPP.OBJ del BUILDTC\DOSEREPP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOSEREPP.OBJ goto error

echo [882/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOSERRTP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOSERRTP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOSERRTP.CPP >> TC.RSP
if exist BUILDTC\DOSERRTP.OBJ del BUILDTC\DOSERRTP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOSERRTP.OBJ goto error

echo [883/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOTECOLA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOTECOLA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOTECOLA.CPP >> TC.RSP
if exist BUILDTC\DOTECOLA.OBJ del BUILDTC\DOTECOLA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOTECOLA.OBJ goto error

echo [884/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOTECOPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOTECOPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOTECOPA.CPP >> TC.RSP
if exist BUILDTC\DOTECOPA.OBJ del BUILDTC\DOTECOPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOTECOPA.OBJ goto error

echo [885/885] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOTELUPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DOTELUPA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\DOOM\DOTELUPA.CPP >> TC.RSP
if exist BUILDTC\DOTELUPA.OBJ del BUILDTC\DOTELUPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DOTELUPA.OBJ goto error

echo Base objects compiled successfully.
goto end
:error
type TC.LOG
echo Build failed. See the compiler output above.
:end

