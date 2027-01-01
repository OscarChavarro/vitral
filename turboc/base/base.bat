@echo off
if not exist BUILD\NUL md BUILD
if not exist BUILDTC\NUL md BUILDTC

echo [1/1065] Compiling SRC\MAIN\V\T\COMMON\VSDK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [2/1065] Compiling SRC\MAIN\V\T\COMMON\CPP98SUP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [3/1065] Compiling SRC\MAIN\V\T\COMMON\SYSTPROP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [4/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLDIAGNO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [5/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLVALPAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [6/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLOPTION.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [7/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\FLAGOPT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [8/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\INTEGEOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [9/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\LONGOPT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [10/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\DOUBLEOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [11/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\STRINGOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [12/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\FILLISOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [13/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\FILEOPT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [14/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CHOICEOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [15/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CHOLISOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [16/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLCHOTAB.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [17/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\VEC2DDOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [18/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\VEC3DDOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [19/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\COLRGBOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [20/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLOPTGRP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [21/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLPARRES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [22/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLSTDOPT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [23/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLPARSER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [24/1065] Compiling SRC\MAIN\V\T\COMMON\CMDLNOPT\CLHELPFO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [25/1065] Compiling SRC\MAIN\V\T\GUI\WINGEOM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [26/1065] Compiling SRC\MAIN\V\T\GUI\WINGEOOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [27/1065] Compiling SRC\MAIN\V\T\GUI\WINSYSOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [28/1065] Compiling SRC\MAIN\V\T\COMMON\ENTITY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [29/1065] Compiling SRC\MAIN\V\T\COMMON\ENTCONAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [30/1065] Compiling SRC\MAIN\V\T\GUI\EDITOR\CONTSPEC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [31/1065] Compiling SRC\MAIN\V\T\GUI\EDITOR\GENEEDIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [32/1065] Compiling SRC\MAIN\V\T\COMMON\LOGGING\LOGFILE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [33/1065] Compiling SRC\MAIN\V\T\COMMON\LOGGING\LOGGER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [34/1065] Compiling SRC\MAIN\V\T\MATHCORE\STATISTI\RAYTSTAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\STATISTI\RAYTSTAT.CPP >> TC.RSP
if exist BUILDTC\RAYTSTAT.OBJ del BUILDTC\RAYTSTAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYTSTAT.OBJ goto error

echo [35/1065] Compiling SRC\MAIN\V\T\MATHCORE\STATISTI\RAYTCNTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\STATISTI\RAYTCNTR.CPP >> TC.RSP
if exist BUILDTC\RAYTCNTR.OBJ del BUILDTC\RAYTCNTR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAYTCNTR.OBJ goto error

echo [36/1065] Compiling SRC\MAIN\V\T\MATHCORE\STATISTI\RENRAYST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\STATISTI\RENRAYST.CPP >> TC.RSP
if exist BUILDTC\RENRAYST.OBJ del BUILDTC\RENRAYST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RENRAYST.OBJ goto error

echo [37/1065] Compiling SRC\MAIN\V\T\COMMON\MEMOMANA\ARRAALLO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [38/1065] Compiling SRC\MAIN\V\T\COMMON\MEMOMANA\HEAPARAL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [39/1065] Compiling SRC\MAIN\V\T\MATHCORE\STATISTI\SOLTEXST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\STATISTI\SOLTEXST.CPP >> TC.RSP
if exist BUILDTC\SOLTEXST.OBJ del BUILDTC\SOLTEXST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOLTEXST.OBJ goto error

echo [40/1065] Compiling SRC\MAIN\V\T\MATHCORE\STATISTI\GEOMSTAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\STATISTI\GEOMSTAT.CPP >> TC.RSP
if exist BUILDTC\GEOMSTAT.OBJ del BUILDTC\GEOMSTAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GEOMSTAT.OBJ goto error

echo [41/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\COLORRGB.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [42/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\CIE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [43/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\PASTCOLO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [44/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\TONEMAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [45/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\TMCONTXT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [46/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\WARDTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [47/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\TUMRUSTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [48/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\RTUMRUTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [49/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\FERWERTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [50/1065] Compiling SRC\MAIN\V\T\COMMON\COLOR\TONEMAPP\LIGHTNTM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [51/1065] Compiling SRC\MAIN\V\T\MATHCORE\LINEALGE\COMPLEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\LINEALGE\COMPLEX.CPP >> TC.RSP
if exist BUILDTC\COMPLEX.OBJ del BUILDTC\COMPLEX.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COMPLEX.OBJ goto error

echo [52/1065] Compiling SRC\MAIN\V\T\MATHCORE\LINEALGE\MATRINXM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\LINEALGE\MATRINXM.CPP >> TC.RSP
if exist BUILDTC\MATRINXM.OBJ del BUILDTC\MATRINXM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MATRINXM.OBJ goto error

echo [53/1065] Compiling SRC\MAIN\V\T\MATHCORE\LINEALGE\VECTORND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VECTORND.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\LINEALGE\VECTORND.CPP >> TC.RSP
if exist BUILDTC\VECTORND.OBJ del BUILDTC\VECTORND.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VECTORND.OBJ goto error

echo [54/1065] Compiling SRC\MAIN\V\T\MATHCORE\LINEALGE\MATR3X3D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MATR3X3D.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\LINEALGE\MATR3X3D.CPP >> TC.RSP
if exist BUILDTC\MATR3X3D.OBJ del BUILDTC\MATR3X3D.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MATR3X3D.OBJ goto error

echo [55/1065] Compiling SRC\MAIN\V\T\MATHCORE\LINEALGE\MATR4X4D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\LINEALGE\MATR4X4D.CPP >> TC.RSP
if exist BUILDTC\MATR4X4D.OBJ del BUILDTC\MATR4X4D.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MATR4X4D.OBJ goto error

echo [56/1065] Compiling SRC\MAIN\V\T\MATHCORE\LINEALGE\MATR4X4F.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\LINEALGE\MATR4X4F.CPP >> TC.RSP
if exist BUILDTC\MATR4X4F.OBJ del BUILDTC\MATR4X4F.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MATR4X4F.OBJ goto error

echo [57/1065] Compiling SRC\MAIN\V\T\MATHCORE\LINEALGE\ALGEPRIM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\LINEALGE\ALGEPRIM.CPP >> TC.RSP
if exist BUILDTC\ALGEPRIM.OBJ del BUILDTC\ALGEPRIM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ALGEPRIM.OBJ goto error

echo [58/1065] Compiling SRC\MAIN\V\T\MATHCORE\LINEALGE\COORSYST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\LINEALGE\COORSYST.CPP >> TC.RSP
if exist BUILDTC\COORSYST.OBJ del BUILDTC\COORSYST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COORSYST.OBJ goto error

echo [59/1065] Compiling SRC\MAIN\V\T\MATHCORE\LINEALGE\PROCESSI\LINALGEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\LINEALGE\PROCESSI\LINALGEN.CPP >> TC.RSP
if exist BUILDTC\LINALGEN.OBJ del BUILDTC\LINALGEN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LINALGEN.OBJ goto error

echo [60/1065] Compiling SRC\MAIN\V\T\PROCESSI\COMPGEOM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [61/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\CUBARULE\CUBARULE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\CUBARULE\CUBARULE.CPP >> TC.RSP
if exist BUILDTC\CUBARULE.OBJ del BUILDTC\CUBARULE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CUBARULE.OBJ goto error

echo [62/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\CUBARULE\BOXCUBRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\CUBARULE\BOXCUBRU.CPP >> TC.RSP
if exist BUILDTC\BOXCUBRU.OBJ del BUILDTC\BOXCUBRU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BOXCUBRU.OBJ goto error

echo [63/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\CUBARULE\QUACUBRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\CUBARULE\QUACUBRU.CPP >> TC.RSP
if exist BUILDTC\QUACUBRU.OBJ del BUILDTC\QUACUBRU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUACUBRU.OBJ goto error

echo [64/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\CUBARULE\TRICUBRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\CUBARULE\TRICUBRU.CPP >> TC.RSP
if exist BUILDTC\TRICUBRU.OBJ del BUILDTC\TRICUBRU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRICUBRU.OBJ goto error

echo [65/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\FAURE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\FAURE.CPP >> TC.RSP
if exist BUILDTC\FAURE.OBJ del BUILDTC\FAURE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FAURE.OBJ goto error

echo [66/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\HALTON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\HALTON.CPP >> TC.RSP
if exist BUILDTC\HALTON.OBJ del BUILDTC\HALTON.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HALTON.OBJ goto error

echo [67/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\NIEDER31.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\NIEDER31.CPP >> TC.RSP
if exist BUILDTC\NIEDER31.OBJ del BUILDTC\NIEDER31.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NIEDER31.OBJ goto error

echo [68/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\SCRAHALT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\SCRAHALT.CPP >> TC.RSP
if exist BUILDTC\SCRAHALT.OBJ del BUILDTC\SCRAHALT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCRAHALT.OBJ goto error

echo [69/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\SOBOL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\LOWDISEQ\SOBOL.CPP >> TC.RSP
if exist BUILDTC\SOBOL.OBJ del BUILDTC\SOBOL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOBOL.OBJ goto error

echo [70/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\MONTCARL\STRSAM2D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\MONTCARL\STRSAM2D.CPP >> TC.RSP
if exist BUILDTC\STRSAM2D.OBJ del BUILDTC\STRSAM2D.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STRSAM2D.OBJ goto error

echo [71/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\PSRANUGE\RAND48.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\PSRANUGE\RAND48.CPP >> TC.RSP
if exist BUILDTC\RAND48.OBJ del BUILDTC\RAND48.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RAND48.OBJ goto error

echo [72/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\PSRANUGE\SPMI64SE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\PSRANUGE\SPMI64SE.CPP >> TC.RSP
if exist BUILDTC\SPMI64SE.OBJ del BUILDTC\SPMI64SE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SPMI64SE.OBJ goto error

echo [73/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\LUT\LOUPTAC1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\LUT\LOUPTAC1.CPP >> TC.RSP
if exist BUILDTC\LOUPTAC1.OBJ del BUILDTC\LOUPTAC1.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LOUPTAC1.OBJ goto error

echo [74/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\LUT\LOUPTASI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\LUT\LOUPTASI.CPP >> TC.RSP
if exist BUILDTC\LOUPTASI.OBJ del BUILDTC\LOUPTASI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LOUPTASI.OBJ goto error

echo [75/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\POLYSOLV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\POLYSOLV.CPP >> TC.RSP
if exist BUILDTC\POLYSOLV.OBJ del BUILDTC\POLYSOLV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLYSOLV.OBJ goto error

echo [76/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\CUBISOLV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\CUBISOLV.CPP >> TC.RSP
if exist BUILDTC\CUBISOLV.OBJ del BUILDTC\CUBISOLV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CUBISOLV.OBJ goto error

echo [77/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\QUADSOLV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\QUADSOLV.CPP >> TC.RSP
if exist BUILDTC\QUADSOLV.OBJ del BUILDTC\QUADSOLV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUADSOLV.OBJ goto error

echo [78/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\QUARSOLV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\QUARSOLV.CPP >> TC.RSP
if exist BUILDTC\QUARSOLV.OBJ del BUILDTC\QUARSOLV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUARSOLV.OBJ goto error

echo [79/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\POLYALGO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POLYALGO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\POLYALGO.CPP >> TC.RSP
if exist BUILDTC\POLYALGO.OBJ del BUILDTC\POLYALGO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLYALGO.OBJ goto error

echo [80/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\RATIDERI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RATIDERI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\POLYNOMI\RATIDERI.CPP >> TC.RSP
if exist BUILDTC\RATIDERI.OBJ del BUILDTC\RATIDERI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RATIDERI.OBJ goto error

echo [81/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLIBAS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPLIBAS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLIBAS.CPP >> TC.RSP
if exist BUILDTC\BSPLIBAS.OBJ del BUILDTC\BSPLIBAS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPLIBAS.OBJ goto error

echo [82/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLBARE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPLBARE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLBARE.CPP >> TC.RSP
if exist BUILDTC\BSPLBARE.OBJ del BUILDTC\BSPLBARE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPLBARE.OBJ goto error

echo [83/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLCUAL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPLCUAL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLCUAL.CPP >> TC.RSP
if exist BUILDTC\BSPLCUAL.OBJ del BUILDTC\BSPLCUAL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPLCUAL.OBJ goto error

echo [84/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLCUDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPLCUDE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLCUDE.CPP >> TC.RSP
if exist BUILDTC\BSPLCUDE.OBJ del BUILDTC\BSPLCUDE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPLCUDE.OBJ goto error

echo [85/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPCUDEE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPCUDEE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPCUDEE.CPP >> TC.RSP
if exist BUILDTC\BSPCUDEE.OBJ del BUILDTC\BSPCUDEE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPCUDEE.OBJ goto error

echo [86/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPCUKNM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPCUKNM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPCUKNM.CPP >> TC.RSP
if exist BUILDTC\BSPCUKNM.OBJ del BUILDTC\BSPCUKNM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPCUKNM.OBJ goto error

echo [87/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPCUPAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPCUPAT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPCUPAT.CPP >> TC.RSP
if exist BUILDTC\BSPCUPAT.OBJ del BUILDTC\BSPCUPAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPCUPAT.OBJ goto error

echo [88/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLKNAL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPLKNAL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLKNAL.CPP >> TC.RSP
if exist BUILDTC\BSPLKNAL.OBJ del BUILDTC\BSPLKNAL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPLKNAL.OBJ goto error

echo [89/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLSUAL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPLSUAL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLSUAL.CPP >> TC.RSP
if exist BUILDTC\BSPLSUAL.OBJ del BUILDTC\BSPLSUAL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPLSUAL.OBJ goto error

echo [90/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLSUDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPLSUDE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPLSUDE.CPP >> TC.RSP
if exist BUILDTC\BSPLSUDE.OBJ del BUILDTC\BSPLSUDE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPLSUDE.OBJ goto error

echo [91/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPSUKNM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPSUKNM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPSUKNM.CPP >> TC.RSP
if exist BUILDTC\BSPSUKNM.OBJ del BUILDTC\BSPSUKNM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPSUKNM.OBJ goto error

echo [92/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPSUPAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BSPSUPAT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\BSPSUPAT.CPP >> TC.RSP
if exist BUILDTC\BSPSUPAT.OBJ del BUILDTC\BSPSUPAT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BSPSUPAT.OBJ goto error

echo [93/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\UNITWEIG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\UNITWEIG.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\BSPLINE\UNITWEIG.CPP >> TC.RSP
if exist BUILDTC\UNITWEIG.OBJ del BUILDTC\UNITWEIG.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\UNITWEIG.OBJ goto error

echo [94/1065] Compiling SRC\MAIN\JACKSON\DATABIND\JSONNODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [95/1065] Compiling SRC\MAIN\JACKSON\DATABIND\OBJEMAPP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [96/1065] Compiling SRC\MAIN\JACKSON\DATABIND\OBJEWRIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OBJEWRIT.OBJ >> TC.RSP
echo SRC\MAIN\JACKSON\DATABIND\OBJEWRIT.CPP >> TC.RSP
if exist BUILDTC\OBJEWRIT.OBJ del BUILDTC\OBJEWRIT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OBJEWRIT.OBJ goto error

echo [97/1065] Compiling SRC\MAIN\JAVA\LANG\OBJECT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [98/1065] Compiling SRC\MAIN\JAVA\LANG\MATH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [99/1065] Compiling SRC\MAIN\JAVA\LANG\INTECONS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [100/1065] Compiling SRC\MAIN\JAVA\LANG\STRING.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [101/1065] Compiling SRC\MAIN\JAVA\LANG\RUNTIME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\RUNTIME.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\RUNTIME.CPP >> TC.RSP
if exist BUILDTC\RUNTIME.OBJ del BUILDTC\RUNTIME.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\RUNTIME.OBJ goto error

echo [102/1065] Compiling SRC\MAIN\JAVA\LANG\SYSTEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [103/1065] Compiling SRC\MAIN\JAVA\LANG\CHARACTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [104/1065] Compiling SRC\MAIN\JAVA\LANG\FLOAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [105/1065] Compiling SRC\MAIN\JAVA\LANG\DOUBLE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [106/1065] Compiling SRC\MAIN\JAVA\LANG\FLOADECI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FLOADECI.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\FLOADECI.CPP >> TC.RSP
if exist BUILDTC\FLOADECI.OBJ del BUILDTC\FLOADECI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FLOADECI.OBJ goto error

echo [107/1065] Compiling SRC\MAIN\JAVA\LANG\STRIBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [108/1065] Compiling SRC\MAIN\JAVA\LANG\STRIBUFF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STRIBUFF.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\STRIBUFF.CPP >> TC.RSP
if exist BUILDTC\STRIBUFF.OBJ del BUILDTC\STRIBUFF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STRIBUFF.OBJ goto error

echo [109/1065] Compiling SRC\MAIN\JAVA\LANG\STATRAEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STATRAEL.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\STATRAEL.CPP >> TC.RSP
if exist BUILDTC\STATRAEL.OBJ del BUILDTC\STATRAEL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STATRAEL.OBJ goto error

echo [110/1065] Compiling SRC\MAIN\JAVA\LANG\CLASLOAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLASLOAD.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\LANG\CLASLOAD.CPP >> TC.RSP
if exist BUILDTC\CLASLOAD.OBJ del BUILDTC\CLASLOAD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLASLOAD.OBJ goto error

echo [111/1065] Compiling SRC\MAIN\JAVA\LANG\PROCBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [112/1065] Compiling SRC\MAIN\JAVA\LANG\THREAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [113/1065] Compiling SRC\MAIN\JAVA\IO\INPUSTRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [114/1065] Compiling SRC\MAIN\JAVA\IO\OUTPSTRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [115/1065] Compiling SRC\MAIN\JAVA\IO\FILE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [116/1065] Compiling SRC\MAIN\JAVA\IO\FILINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [117/1065] Compiling SRC\MAIN\JAVA\IO\FILEOPEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FILEOPEN.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\FILEOPEN.CPP >> TC.RSP
if exist BUILDTC\FILEOPEN.OBJ del BUILDTC\FILEOPEN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FILEOPEN.OBJ goto error

echo [118/1065] Compiling SRC\MAIN\JAVA\IO\FILOUTST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [119/1065] Compiling SRC\MAIN\JAVA\IO\RANACCFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [120/1065] Compiling SRC\MAIN\JAVA\IO\BYARINST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [121/1065] Compiling SRC\MAIN\JAVA\IO\BYAROUST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [122/1065] Compiling SRC\MAIN\JAVA\IO\BUFINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [123/1065] Compiling SRC\MAIN\JAVA\IO\BUFOUTST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [124/1065] Compiling SRC\MAIN\JAVA\IO\PRINSTRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [125/1065] Compiling SRC\MAIN\JAVA\IO\BUFFREAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [126/1065] Compiling SRC\MAIN\JAVA\IO\PRINWRIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [127/1065] Compiling SRC\MAIN\JAVA\IO\READER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [128/1065] Compiling SRC\MAIN\JAVA\IO\INPSTRRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [129/1065] Compiling SRC\MAIN\JAVA\IO\FILEREAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [130/1065] Compiling SRC\MAIN\JAVA\IO\STRETOKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [131/1065] Compiling SRC\MAIN\JAVA\IO\DATINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DATINPST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\DATINPST.CPP >> TC.RSP
if exist BUILDTC\DATINPST.OBJ del BUILDTC\DATINPST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DATINPST.OBJ goto error

echo [132/1065] Compiling SRC\MAIN\JAVA\IO\DATOUTST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DATOUTST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\DATOUTST.CPP >> TC.RSP
if exist BUILDTC\DATOUTST.OBJ del BUILDTC\DATOUTST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DATOUTST.OBJ goto error

echo [133/1065] Compiling SRC\MAIN\JAVA\IO\MODIUTF8.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MODIUTF8.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\MODIUTF8.CPP >> TC.RSP
if exist BUILDTC\MODIUTF8.OBJ del BUILDTC\MODIUTF8.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MODIUTF8.OBJ goto error

echo [134/1065] Compiling SRC\MAIN\JAVA\IO\PUSINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PUSINPST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\PUSINPST.CPP >> TC.RSP
if exist BUILDTC\PUSINPST.OBJ del BUILDTC\PUSINPST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PUSINPST.OBJ goto error

echo [135/1065] Compiling SRC\MAIN\JAVA\IO\STRIREAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\STRIREAD.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\STRIREAD.CPP >> TC.RSP
if exist BUILDTC\STRIREAD.OBJ del BUILDTC\STRIREAD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\STRIREAD.OBJ goto error

echo [136/1065] Compiling SRC\MAIN\JAVA\IO\OBJINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OBJINPST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\OBJINPST.CPP >> TC.RSP
if exist BUILDTC\OBJINPST.OBJ del BUILDTC\OBJINPST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OBJINPST.OBJ goto error

echo [137/1065] Compiling SRC\MAIN\JAVA\IO\OBJOUTST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OBJOUTST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\IO\OBJOUTST.CPP >> TC.RSP
if exist BUILDTC\OBJOUTST.OBJ del BUILDTC\OBJOUTST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OBJOUTST.OBJ goto error

echo [138/1065] Compiling SRC\MAIN\JAVA\NIO\FILE\FILES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [139/1065] Compiling SRC\MAIN\JAVA\NIO\FILE\PATH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [140/1065] Compiling SRC\MAIN\JAVA\NIO\BUFFER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [141/1065] Compiling SRC\MAIN\JAVA\NIO\BYTEBUFF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [142/1065] Compiling SRC\MAIN\JAVA\NIO\CHANNELS\FILECHAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [143/1065] Compiling SRC\MAIN\JAVA\SECURITY\MESSDIGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [144/1065] Compiling SRC\MAIN\JAVA\SECURITY\SHA1MEDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [145/1065] Compiling SRC\MAIN\JAVA\SECURITY\SECURAND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SECURAND.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\SECURITY\SECURAND.CPP >> TC.RSP
if exist BUILDTC\SECURAND.OBJ del BUILDTC\SECURAND.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SECURAND.OBJ goto error

echo [146/1065] Compiling SRC\MAIN\JAVA\NET\SOCKWAIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOCKWAIT.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NET\SOCKWAIT.CPP >> TC.RSP
if exist BUILDTC\SOCKWAIT.OBJ del BUILDTC\SOCKWAIT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOCKWAIT.OBJ goto error

echo [147/1065] Compiling SRC\MAIN\JAVA\NET\HTTP\HTTPREQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HTTPREQU.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NET\HTTP\HTTPREQU.CPP >> TC.RSP
if exist BUILDTC\HTTPREQU.OBJ del BUILDTC\HTTPREQU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HTTPREQU.OBJ goto error

echo [148/1065] Compiling SRC\MAIN\JAVA\NET\HTTP\HTTPRESP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HTTPRESP.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NET\HTTP\HTTPRESP.CPP >> TC.RSP
if exist BUILDTC\HTTPRESP.OBJ del BUILDTC\HTTPRESP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HTTPRESP.OBJ goto error

echo [149/1065] Compiling SRC\MAIN\JAVA\NET\HTTP\HTTPCLIE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HTTPCLIE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NET\HTTP\HTTPCLIE.CPP >> TC.RSP
if exist BUILDTC\HTTPCLIE.OBJ del BUILDTC\HTTPCLIE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HTTPCLIE.OBJ goto error

echo [150/1065] Compiling SRC\MAIN\JAVA\NET\HTTP\WEBSOCKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WEBSOCKE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\NET\HTTP\WEBSOCKE.CPP >> TC.RSP
if exist BUILDTC\WEBSOCKE.OBJ del BUILDTC\WEBSOCKE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WEBSOCKE.OBJ goto error

echo [151/1065] Compiling SRC\MAIN\JAVA\TEXT\DECIFORM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DECIFORM.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\TEXT\DECIFORM.CPP >> TC.RSP
if exist BUILDTC\DECIFORM.OBJ del BUILDTC\DECIFORM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DECIFORM.OBJ goto error

echo [152/1065] Compiling SRC\MAIN\JAVA\TEXT\SIMDATFO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SIMDATFO.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\TEXT\SIMDATFO.CPP >> TC.RSP
if exist BUILDTC\SIMDATFO.OBJ del BUILDTC\SIMDATFO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SIMDATFO.OBJ goto error

echo [153/1065] Compiling SRC\MAIN\JAVA\UTIL\BASE64.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BASE64.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\BASE64.CPP >> TC.RSP
if exist BUILDTC\BASE64.OBJ del BUILDTC\BASE64.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BASE64.OBJ goto error

echo [154/1065] Compiling SRC\MAIN\JAVA\UTIL\FORMATTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [155/1065] Compiling SRC\MAIN\JAVA\UTIL\_CFORMAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [156/1065] Compiling SRC\MAIN\JAVA\UTIL\ARRAYS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ARRAYS.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\ARRAYS.CPP >> TC.RSP
if exist BUILDTC\ARRAYS.OBJ del BUILDTC\ARRAYS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ARRAYS.OBJ goto error

echo [157/1065] Compiling SRC\MAIN\JAVA\UTIL\OBJECTS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OBJECTS.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\OBJECTS.CPP >> TC.RSP
if exist BUILDTC\OBJECTS.OBJ del BUILDTC\OBJECTS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OBJECTS.OBJ goto error

echo [158/1065] Compiling SRC\MAIN\JAVA\UTIL\CONCURRE\LOCKS\REWRLOST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\REWRLOST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\CONCURRE\LOCKS\REWRLOST.CPP >> TC.RSP
if exist BUILDTC\REWRLOST.OBJ del BUILDTC\REWRLOST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\REWRLOST.OBJ goto error

echo [159/1065] Compiling SRC\MAIN\JAVA\UTIL\CONCURRE\LOCKS\REENLOCK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\REENLOCK.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\CONCURRE\LOCKS\REENLOCK.CPP >> TC.RSP
if exist BUILDTC\REENLOCK.OBJ del BUILDTC\REENLOCK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\REENLOCK.OBJ goto error

echo [160/1065] Compiling SRC\MAIN\JAVA\UTIL\HASMAPTA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HASMAPTA.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\HASMAPTA.CPP >> TC.RSP
if exist BUILDTC\HASMAPTA.OBJ del BUILDTC\HASMAPTA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HASMAPTA.OBJ goto error

echo [161/1065] Compiling SRC\MAIN\JAVA\UTIL\_REBLTRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_REBLTRE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\_REBLTRE.CPP >> TC.RSP
if exist BUILDTC\_REBLTRE.OBJ del BUILDTC\_REBLTRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_REBLTRE.OBJ goto error

echo [162/1065] Compiling SRC\MAIN\JAVA\UTIL\STRITOKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [163/1065] Compiling SRC\MAIN\JAVA\UTIL\DATE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DATE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\DATE.CPP >> TC.RSP
if exist BUILDTC\DATE.OBJ del BUILDTC\DATE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DATE.OBJ goto error

echo [164/1065] Compiling SRC\MAIN\JAVA\UTIL\ZIP\CRC32.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CRC32.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\ZIP\CRC32.CPP >> TC.RSP
if exist BUILDTC\CRC32.OBJ del BUILDTC\CRC32.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CRC32.OBJ goto error

echo [165/1065] Compiling SRC\MAIN\JAVA\UTIL\ZIP\GZIINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GZIINPST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\ZIP\GZIINPST.CPP >> TC.RSP
if exist BUILDTC\GZIINPST.OBJ del BUILDTC\GZIINPST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GZIINPST.OBJ goto error

echo [166/1065] Compiling SRC\MAIN\JAVA\UTIL\ZIP\INFLATER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INFLATER.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\ZIP\INFLATER.CPP >> TC.RSP
if exist BUILDTC\INFLATER.OBJ del BUILDTC\INFLATER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INFLATER.OBJ goto error

echo [167/1065] Compiling SRC\MAIN\JAVA\UTIL\ZIP\INFINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INFINPST.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\ZIP\INFINPST.CPP >> TC.RSP
if exist BUILDTC\INFINPST.OBJ del BUILDTC\INFINPST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INFINPST.OBJ goto error

echo [168/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\MATCHER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MATCHER.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\MATCHER.CPP >> TC.RSP
if exist BUILDTC\MATCHER.OBJ del BUILDTC\MATCHER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MATCHER.OBJ goto error

echo [169/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\PATTERN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PATTERN.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\PATTERN.CPP >> TC.RSP
if exist BUILDTC\PATTERN.OBJ del BUILDTC\PATTERN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PATTERN.OBJ goto error

echo [170/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_CHARSET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_CHARSET.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_CHARSET.CPP >> TC.RSP
if exist BUILDTC\_CHARSET.OBJ del BUILDTC\_CHARSET.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_CHARSET.OBJ goto error

echo [171/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_COMPEXP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_COMPEXP.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_COMPEXP.CPP >> TC.RSP
if exist BUILDTC\_COMPEXP.OBJ del BUILDTC\_COMPEXP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_COMPEXP.OBJ goto error

echo [172/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_POBRAPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POBRAPA.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_POBRAPA.CPP >> TC.RSP
if exist BUILDTC\_POBRAPA.OBJ del BUILDTC\_POBRAPA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POBRAPA.OBJ goto error

echo [173/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_POSEXPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POSEXPR.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_POSEXPR.CPP >> TC.RSP
if exist BUILDTC\_POSEXPR.OBJ del BUILDTC\_POSEXPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POSEXPR.OBJ goto error

echo [174/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_POSGROU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POSGROU.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_POSGROU.CPP >> TC.RSP
if exist BUILDTC\_POSGROU.OBJ del BUILDTC\_POSGROU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POSGROU.OBJ goto error

echo [175/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_POSPARS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POSPARS.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_POSPARS.CPP >> TC.RSP
if exist BUILDTC\_POSPARS.OBJ del BUILDTC\_POSPARS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POSPARS.OBJ goto error

echo [176/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_POSSEAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POSSEAR.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_POSSEAR.CPP >> TC.RSP
if exist BUILDTC\_POSSEAR.OBJ del BUILDTC\_POSSEAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POSSEAR.OBJ goto error

echo [177/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_POSTLOG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POSTLOG.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_POSTLOG.CPP >> TC.RSP
if exist BUILDTC\_POSTLOG.OBJ del BUILDTC\_POSTLOG.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POSTLOG.OBJ goto error

echo [178/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_POSTOKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POSTOKE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_POSTOKE.CPP >> TC.RSP
if exist BUILDTC\_POSTOKE.OBJ del BUILDTC\_POSTOKE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POSTOKE.OBJ goto error

echo [179/1065] Compiling SRC\MAIN\JAVA\UTIL\REGEX\_POSTREE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\_POSTREE.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\REGEX\_POSTREE.CPP >> TC.RSP
if exist BUILDTC\_POSTREE.OBJ del BUILDTC\_POSTREE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POSTREE.OBJ goto error

echo [180/1065] Compiling SRC\MAIN\JAVA\UTIL\CONCURRE\EXECUTOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [181/1065] Compiling SRC\MAIN\JAVA\UTIL\CONCURRE\COMMPOOL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COMMPOOL.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\CONCURRE\COMMPOOL.CPP >> TC.RSP
if exist BUILDTC\COMMPOOL.OBJ del BUILDTC\COMMPOOL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COMMPOOL.OBJ goto error

echo [182/1065] Compiling SRC\MAIN\JAVA\UTIL\CONCURRE\PARARANG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PARARANG.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\CONCURRE\PARARANG.CPP >> TC.RSP
if exist BUILDTC\PARARANG.OBJ del BUILDTC\PARARANG.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PARARANG.OBJ goto error

echo [183/1065] Compiling SRC\MAIN\JAVA\UTIL\STREAM\INTSTREA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INTSTREA.OBJ >> TC.RSP
echo SRC\MAIN\JAVA\UTIL\STREAM\INTSTREA.CPP >> TC.RSP
if exist BUILDTC\INTSTREA.OBJ del BUILDTC\INTSTREA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INTSTREA.OBJ goto error

echo [184/1065] Compiling SRC\MAIN\V\T\GUI\KEYEVENT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [185/1065] Compiling SRC\MAIN\V\T\GUI\MOUSEVEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [186/1065] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FRAMEBUF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [187/1065] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBTHEME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [188/1065] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBPAINT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [189/1065] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBSNAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [190/1065] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBMENBAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [191/1065] Compiling SRC\MAIN\V\T\GUI\FRAMEBUF\FBMENRD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [192/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\LIGIOMBI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [193/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\INFPLAGI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [194/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\RAYGIZMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [195/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\RAGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [196/1065] Compiling SRC\MAIN\V\T\GUI\TANGINTE\TANINTEV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [197/1065] Compiling SRC\MAIN\V\T\GUI\TANGINTE\TIE2IPGM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [198/1065] Compiling SRC\MAIN\V\T\GUI\TANGINTE\TAIE2RGM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [199/1065] Compiling SRC\MAIN\V\T\IO\JSON\JSONWRIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\JSONWRIT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\JSON\JSONWRIT.CPP >> TC.RSP
if exist BUILDTC\JSONWRIT.OBJ del BUILDTC\JSONWRIT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\JSONWRIT.OBJ goto error

echo [200/1065] Compiling SRC\MAIN\V\T\GUI\RENCONCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [201/1065] Compiling SRC\MAIN\V\T\GUI\HUDICON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [202/1065] Compiling SRC\MAIN\V\T\GUI\TEVICONF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [203/1065] Compiling SRC\MAIN\V\T\GUI\VIEWWIND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [204/1065] Compiling SRC\MAIN\V\T\GUI\VIWISEMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [205/1065] Compiling SRC\MAIN\V\T\GUI\VISUANAL\PEWHWIDG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [206/1065] Compiling SRC\MAIN\V\T\GUI\VISUANAL\PEWHWICO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [207/1065] Compiling SRC\MAIN\V\T\GUI\VISUANAL\VIDOVARI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [208/1065] Compiling SRC\MAIN\V\T\GUI\VISUANAL\VIVARSET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [209/1065] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PROMONCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [210/1065] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PRMOCOLF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [211/1065] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PRMOINRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [212/1065] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PARALLEL\PAPRMOPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [213/1065] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PARALLEL\PAPRMOC1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [214/1065] Compiling SRC\MAIN\V\T\ENVI\CAMERA\CAMERA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [215/1065] Compiling SRC\MAIN\V\T\ENVI\CAMERA\CAMRAYSA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [216/1065] Compiling SRC\MAIN\V\T\ENVI\BACKGROU\SIMPBACK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [217/1065] Compiling SRC\MAIN\V\T\ENVI\LIGHT\LIGHT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [218/1065] Compiling SRC\MAIN\V\T\ENVI\LIGHT\AMBILIGH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [219/1065] Compiling SRC\MAIN\V\T\ENVI\LIGHT\DIRELIGH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [220/1065] Compiling SRC\MAIN\V\T\ENVI\LIGHT\POINLIGH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [221/1065] Compiling SRC\MAIN\V\T\ENVI\LIGHT\SPOTLIGH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [222/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\PREPSCEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PREPSCEN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\PREPSCEN.CPP >> TC.RSP
if exist BUILDTC\PREPSCEN.OBJ del BUILDTC\PREPSCEN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PREPSCEN.OBJ goto error

echo [223/1065] Compiling SRC\MAIN\V\T\RENDER\SAMPLING\WEIGCHOI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WEIGCHOI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\SAMPLING\WEIGCHOI.CPP >> TC.RSP
if exist BUILDTC\WEIGCHOI.OBJ del BUILDTC\WEIGCHOI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WEIGCHOI.OBJ goto error

echo [224/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\PRESIMSC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRESIMSC.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\PRESIMSC.CPP >> TC.RSP
if exist BUILDTC\PRESIMSC.OBJ del BUILDTC\PRESIMSC.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRESIMSC.OBJ goto error

echo [225/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\SCERAYQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCERAYQU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\SCERAYQU.CPP >> TC.RSP
if exist BUILDTC\SCERAYQU.OBJ del BUILDTC\SCERAYQU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCERAYQU.OBJ goto error

echo [226/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\SIMPSCEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [227/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\SIMSCESN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [228/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\SIMBODGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [229/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\SIMPBODY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [230/1065] Compiling SRC\MAIN\V\T\PROCESSI\STOPWATC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [231/1065] Compiling SRC\MAIN\V\T\MATHCORE\SYMBALGE\ALGEEXPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\SYMBALGE\ALGEEXPR.CPP >> TC.RSP
if exist BUILDTC\ALGEEXPR.OBJ del BUILDTC\ALGEEXPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ALGEEXPR.OBJ goto error

echo [232/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYPICIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [233/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYPICVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [234/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [235/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYHIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [236/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\PLANFACE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [237/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\PLAFACTA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PLAFACTA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\PLAFACTA.CPP >> TC.RSP
if exist BUILDTC\PLAFACTA.OBJ del BUILDTC\PLAFACTA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PLAFACTA.OBJ goto error

echo [238/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\PRIRAYTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [239/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\PRRARATE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRRARATE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\PRRARATE.CPP >> TC.RSP
if exist BUILDTC\PRRARATE.OBJ del BUILDTC\PRRARATE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRRARATE.OBJ goto error

echo [240/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\SPATINDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [241/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\SPINWORK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [242/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\LINSPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [243/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BISASPIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [244/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\SPAGRTRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [245/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\GRSPAIND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [246/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPALS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISPPALS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPALS.CPP >> TC.RSP
if exist BUILDTC\BISPPALS.OBJ del BUILDTC\BISPPALS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISPPALS.OBJ goto error

echo [247/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPALM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISPPALM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPALM.CPP >> TC.RSP
if exist BUILDTC\BISPPALM.OBJ del BUILDTC\BISPPALM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISPPALM.OBJ goto error

echo [248/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPATR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISPPATR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPATR.CPP >> TC.RSP
if exist BUILDTC\BISPPATR.OBJ del BUILDTC\BISPPATR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISPPATR.OBJ goto error

echo [249/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPACE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISPPACE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPACE.CPP >> TC.RSP
if exist BUILDTC\BISPPACE.OBJ del BUILDTC\BISPPACE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISPPACE.OBJ goto error

echo [250/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPALO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISPPALO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPALO.CPP >> TC.RSP
if exist BUILDTC\BISPPALO.OBJ del BUILDTC\BISPPALO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISPPALO.OBJ goto error

echo [251/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPASI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISPPASI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPASI.CPP >> TC.RSP
if exist BUILDTC\BISPPASI.OBJ del BUILDTC\BISPPASI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISPPASI.OBJ goto error

echo [252/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPABU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISPPABU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPABU.CPP >> TC.RSP
if exist BUILDTC\BISPPABU.OBJ del BUILDTC\BISPPABU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISPPABU.OBJ goto error

echo [253/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPARW.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BISPPARW.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SPATINDX\BSP\BISPPARW.CPP >> TC.RSP
if exist BUILDTC\BISPPARW.OBJ del BUILDTC\BISPPARW.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BISPPARW.OBJ goto error

echo [254/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\TRIANGLE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [255/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\VERTEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [256/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\VERTEX2D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [257/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\CURVE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [258/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\PARACURV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [259/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\POLYSET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [260/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\DIFFCURV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DIFFCURV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\DIFFCURV.CPP >> TC.RSP
if exist BUILDTC\DIFFCURV.OBJ del BUILDTC\DIFFCURV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DIFFCURV.OBJ goto error

echo [261/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURBCURV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NURBCURV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURBCURV.CPP >> TC.RSP
if exist BUILDTC\NURBCURV.OBJ del BUILDTC\NURBCURV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NURBCURV.OBJ goto error

echo [262/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURBTOLE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NURBTOLE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURBTOLE.CPP >> TC.RSP
if exist BUILDTC\NURBTOLE.OBJ del BUILDTC\NURBTOLE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NURBTOLE.OBJ goto error

echo [263/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURCURDA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NURCURDA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURCURDA.CPP >> TC.RSP
if exist BUILDTC\NURCURDA.OBJ del BUILDTC\NURCURDA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NURCURDA.OBJ goto error

echo [264/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURCUREV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NURCUREV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURCUREV.CPP >> TC.RSP
if exist BUILDTC\NURCUREV.OBJ del BUILDTC\NURCUREV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NURCUREV.OBJ goto error

echo [265/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURCURMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NURCURMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\CURVE\NURBS\NURCURMO.CPP >> TC.RSP
if exist BUILDTC\NURCURMO.OBJ del BUILDTC\NURCURMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NURCURMO.OBJ goto error

echo [266/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEOMETRY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [267/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\SURFACE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [268/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\HALFSPAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [269/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\INFIPLAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [270/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\FUNEXPSU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [271/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\MD2MESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [272/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\PABICUPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [273/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\_PABICPI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [274/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\ELEGRISU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [275/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\EXTRSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [276/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLGSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [277/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLYMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [278/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\TRISTRME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [279/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\TRIAMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [280/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\QUADMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [281/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\TRIMESGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [282/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\DIFFSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DIFFSURF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\DIFFSURF.CPP >> TC.RSP
if exist BUILDTC\DIFFSURF.OBJ del BUILDTC\DIFFSURF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DIFFSURF.OBJ goto error

echo [283/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\NURBSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NURBSURF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\NURBSURF.CPP >> TC.RSP
if exist BUILDTC\NURBSURF.OBJ del BUILDTC\NURBSURF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NURBSURF.OBJ goto error

echo [284/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\NURSURDA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NURSURDA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\NURSURDA.CPP >> TC.RSP
if exist BUILDTC\NURSURDA.OBJ del BUILDTC\NURSURDA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NURSURDA.OBJ goto error

echo [285/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\NURSUREV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NURSUREV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\NURSUREV.CPP >> TC.RSP
if exist BUILDTC\NURSUREV.OBJ del BUILDTC\NURSUREV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NURSUREV.OBJ goto error

echo [286/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\NURSURMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\NURSURMO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\SURFACE\NURBS\NURSURMO.CPP >> TC.RSP
if exist BUILDTC\NURSURMO.OBJ del BUILDTC\NURSURMO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\NURSURMO.OBJ goto error

echo [287/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\VOXELIZA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [288/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\TRIMESVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [289/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\TRMEGRVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [290/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\FUEXSUVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [291/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\SURRAYIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [292/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\CONVEX\COWIPOCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\COWIPOCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\CONVEX\COWIPOCL.CPP >> TC.RSP
if exist BUILDTC\COWIPOCL.OBJ del BUILDTC\COWIPOCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\COWIPOCL.OBJ goto error

echo [293/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\CONVEX\REEPOLCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\REEPOLCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\CONVEX\REEPOLCL.CPP >> TC.RSP
if exist BUILDTC\REEPOLCL.OBJ del BUILDTC\REEPOLCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\REEPOLCL.OBJ goto error

echo [294/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\GEOMTRIA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [295/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\GEOCALEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [296/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\POLTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [297/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\TRICONST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [298/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CH\_FILREFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [299/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_BOUEXTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [300/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [301/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONMETR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [302/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONARRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [303/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_CONFATR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [304/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\_TRIBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [305/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_CODETR2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [306/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_CONTRI2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [307/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_COTRPL2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [308/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_MARDOTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [309/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\_TRIANG2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [310/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\CD\I\_TRLIFC2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [311/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_ENSULBA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [312/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_ENSULCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [313/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_SUBCLUS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [314/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\ES\_TRICON2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [315/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\HF\_DELHOFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [316/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANBOX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [317/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANCON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [318/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANLIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [319/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANPRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [320/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANSEG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [321/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\PL\_PLANTRI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [322/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\LOC\_POINLOC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [323/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRIDAS2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [324/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRDSCI2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [325/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRDSFB2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [326/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRDSIT2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [327/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\BT\DS\_TRIUTI2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [328/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\OPTTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [329/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_BOUVODI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [330/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_CENRELO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [331/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_LLOYITE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [332/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_LLOYMET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [333/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CENVO\_MESSIFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [334/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CONFO\CONTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [335/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\CONFO\_CIRTECR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [336/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELAU\DELTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [337/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\REFTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [338/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_BADTRQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [339/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_BADTRLE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [340/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_DEMSCR2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [341/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_DELTERM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [342/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\DELRE\_ENSULVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [343/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\EARCL\EARCLTRI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [344/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\GABRI\GABTRIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [345/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\MONDECTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [346/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_CONSTRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [347/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_INCSEIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [348/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_INSBASC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [349/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_MONOTON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [350/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_RANSEOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [351/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_SEGTABU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [352/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_TRIATRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [353/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\POLTR\MONDE\_TRTRQUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [354/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\GENERI\_POL2DWA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\GENERI\_POL2DWA.CPP >> TC.RSP
if exist BUILDTC\_POL2DWA.OBJ del BUILDTC\_POL2DWA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\_POL2DWA.OBJ goto error

echo [355/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\GENERI\POLTOPME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\GENERI\POLTOPME.CPP >> TC.RSP
if exist BUILDTC\POLTOPME.OBJ del BUILDTC\POLTOPME.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POLTOPME.OBJ goto error

echo [356/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\GENERI\WEATPOCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\GENERI\WEATPOCL.CPP >> TC.RSP
if exist BUILDTC\WEATPOCL.OBJ del BUILDTC\WEATPOCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WEATPOCL.OBJ goto error

echo [357/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLYGON\_POL2DCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [358/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\POLYGON\POLYGO2D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [359/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\VOLUME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [360/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\SOLID.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [361/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\SPHERE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [362/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\BOX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [363/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\CONE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [364/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\ARROW.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [365/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\TORUS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [366/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\TUBE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [367/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\PRISM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [368/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\VOXEVOLU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [369/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POLBOUSO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [370/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOEO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [371/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSONP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [372/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [373/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOGV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [374/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOVE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [375/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [376/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOFG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [377/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSORE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [378/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\_POBOSTV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [379/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\_POBSBTP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [380/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\_POBOSVS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [381/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOTS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [382/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSOE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [383/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSHE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [384/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSOL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [385/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBOSOF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [386/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\NODE\_POBSNTS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [387/1065] Compiling SRC\MAIN\V\T\GUI\CAMERA\CAMCONAQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\GUI\CAMERA\CAMCONAQ.CPP >> TC.RSP
if exist BUILDTC\CAMCONAQ.OBJ del BUILDTC\CAMCONAQ.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMCONAQ.OBJ goto error

echo [388/1065] Compiling SRC\MAIN\V\T\GUI\CAMERA\CAMCONOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\GUI\CAMERA\CAMCONOR.CPP >> TC.RSP
if exist BUILDTC\CAMCONOR.OBJ del BUILDTC\CAMCONOR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMCONOR.OBJ goto error

echo [389/1065] Compiling SRC\MAIN\V\T\GUI\CAMERA\CAMCONBL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\GUI\CAMERA\CAMCONBL.CPP >> TC.RSP
if exist BUILDTC\CAMCONBL.OBJ del BUILDTC\CAMCONBL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMCONBL.OBJ goto error

echo [390/1065] Compiling SRC\MAIN\V\T\GUI\CAMERA\CACOGOEA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\GUI\CAMERA\CACOGOEA.CPP >> TC.RSP
if exist BUILDTC\CACOGOEA.OBJ del BUILDTC\CACOGOEA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CACOGOEA.OBJ goto error

echo [391/1065] Compiling SRC\MAIN\V\T\RENDER\TRACWORK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [392/1065] Compiling SRC\MAIN\V\T\RENDER\SPHPOLCA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [393/1065] Compiling SRC\MAIN\V\T\RENDER\FRAMEBUF\FRGI2DDR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [394/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\GIZ2DDRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [395/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\GIZ2DPRO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [396/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\HOMOGE\HOMPOLCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HOMPOLCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\HOMOGE\HOMPOLCL.CPP >> TC.RSP
if exist BUILDTC\HOMPOLCL.OBJ del BUILDTC\HOMPOLCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HOMPOLCL.OBJ goto error

echo [397/1065] Compiling SRC\MAIN\V\T\RENDER\THLINTES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [398/1065] Compiling SRC\MAIN\V\T\RENDER\CLSPLIPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [399/1065] Compiling SRC\MAIN\V\T\RENDER\CUAROPBU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [400/1065] Compiling SRC\MAIN\V\T\RENDER\LABIMCAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [401/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\GIZ3DDRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [402/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\TRGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [403/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\LIGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [404/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\ROGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [405/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\SCGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [406/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\RFGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [407/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\IPGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [408/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\CCGI3DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [409/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\RFGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [410/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\INGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [411/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\ROGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [412/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\CCGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [413/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\SCGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [414/1065] Compiling SRC\MAIN\V\T\RENDER\GIZMO\TRGI2DPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [415/1065] Compiling SRC\MAIN\V\T\RENDER\VIEWPORT\VIDECPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [416/1065] Compiling SRC\MAIN\V\T\RENDER\FEEDBACK\PRMOPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [417/1065] Compiling SRC\MAIN\V\T\RENDER\TRARBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [418/1065] Compiling SRC\MAIN\V\T\RENDER\CAVOPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [419/1065] Compiling SRC\MAIN\V\T\RENDER\BOBOPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [420/1065] Compiling SRC\MAIN\V\T\RENDER\MAAXPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [421/1065] Compiling SRC\MAIN\V\T\RENDER\SELECORN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [422/1065] Compiling SRC\MAIN\V\T\RENDER\VISUANAL\PEWHWIPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [423/1065] Compiling SRC\MAIN\V\T\RENDER\POBSDHPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [424/1065] Compiling SRC\MAIN\V\T\RENDER\MESHNOLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [425/1065] Compiling SRC\MAIN\V\T\RENDER\TORUSPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [426/1065] Compiling SRC\MAIN\V\T\RENDER\PACUPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [427/1065] Compiling SRC\MAIN\V\T\RENDER\POBSSHAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [428/1065] Compiling SRC\MAIN\V\T\RENDER\LAIMCOMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [429/1065] Compiling SRC\MAIN\V\T\RENDER\STEREO\STERCHAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [430/1065] Compiling SRC\MAIN\V\T\RENDER\STEREO\STEANAMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [431/1065] Compiling SRC\MAIN\V\T\RENDER\STEREO\STWISCHE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [432/1065] Compiling SRC\MAIN\V\T\RENDER\STEREO\AUSTPARA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [433/1065] Compiling SRC\MAIN\V\T\RENDER\GEOTESSE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [434/1065] Compiling SRC\MAIN\V\T\RENDER\POBSDPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [435/1065] Compiling SRC\MAIN\V\T\RENDER\PO2DPAIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [436/1065] Compiling SRC\MAIN\V\T\RENDER\RGBCPPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [437/1065] Compiling SRC\MAIN\V\T\RENDER\MEPLBAPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [438/1065] Compiling SRC\MAIN\V\T\RENDER\MD2FRBUI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [439/1065] Compiling SRC\MAIN\V\T\FIXTURES\SICOSAMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [440/1065] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\DEPBUFEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [441/1065] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\PARARAYT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [442/1065] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\RASTILAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [443/1065] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\RASTILGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [444/1065] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\SIMPRAYT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [445/1065] Compiling SRC\MAIN\V\T\RENDER\AUTSTEGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [446/1065] Compiling SRC\MAIN\V\T\RENDER\HIDDLINE\HIDLINRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [447/1065] Compiling SRC\MAIN\V\T\RENDER\HIDDSURF\HIDSURRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [448/1065] Compiling SRC\MAIN\V\T\RENDER\DITHERIN\COLRCUBE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [449/1065] Compiling SRC\MAIN\V\T\RENDER\DITHERIN\DITHERIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [450/1065] Compiling SRC\MAIN\V\T\RENDER\RASTER\RASTER2D.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [451/1065] Compiling SRC\MAIN\V\T\RENDER\RASTER\VGATSDMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [452/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\BOX\BOXPOLCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BOXPOLCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\BOX\BOXPOLCL.CPP >> TC.RSP
if exist BUILDTC\BOXPOLCL.OBJ del BUILDTC\BOXPOLCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BOXPOLCL.OBJ goto error

echo [453/1065] Compiling SRC\MAIN\V\T\RENDER\RASTER\POLSCACO\POLRASCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [454/1065] Compiling SRC\MAIN\V\T\RENDER\RASTER\POLSCACO\POLSCACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [455/1065] Compiling SRC\MAIN\V\T\RENDER\HIDDLINE\WIREREND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [456/1065] Compiling SRC\MAIN\V\T\RENDER\POBOSODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [457/1065] Compiling SRC\MAIN\V\T\RENDER\SHADERS\CPTESACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [458/1065] Compiling SRC\MAIN\V\T\RENDER\SHADERS\LIGHSHAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [459/1065] Compiling SRC\MAIN\V\T\RENDER\SHADERS\CONSSHAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [460/1065] Compiling SRC\MAIN\V\T\RENDER\SHADERS\CONTEXSH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [461/1065] Compiling SRC\MAIN\V\T\RENDER\SHADERS\COOTORSH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [462/1065] Compiling SRC\MAIN\V\T\RENDER\SHADERS\SHADSELE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [463/1065] Compiling SRC\MAIN\V\T\RENDER\ILLUMINA\CONAMBPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [464/1065] Compiling SRC\MAIN\V\T\RENDER\ILLUMINA\INDILLCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [465/1065] Compiling SRC\MAIN\V\T\RENDER\ILLUMINA\INDILLSE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [466/1065] Compiling SRC\MAIN\V\T\RENDER\ILLUMINA\NOINILPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [467/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\GAINILPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GAINILPR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\GAINILPR.CPP >> TC.RSP
if exist BUILDTC\GAINILPR.OBJ del BUILDTC\GAINILPR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GAINILPR.OBJ goto error

echo [468/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\GALESOLV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALESOLV.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\GALESOLV.CPP >> TC.RSP
if exist BUILDTC\GALESOLV.OBJ del BUILDTC\GALESOLV.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALESOLV.OBJ goto error

echo [469/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\GACLSTTH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GACLSTTH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\GACLSTTH.CPP >> TC.RSP
if exist BUILDTC\GACLSTTH.OBJ del BUILDTC\GACLSTTH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GACLSTTH.OBJ goto error

echo [470/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\GASISTTH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GASISTTH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\GASISTTH.CPP >> TC.RSP
if exist BUILDTC\GASISTTH.OBJ del BUILDTC\GASISTTH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GASISTTH.OBJ goto error

echo [471/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\GASTTHER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GASTTHER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\GASTTHER.CPP >> TC.RSP
if exist BUILDTC\GASTTHER.OBJ del BUILDTC\GASTTHER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GASTTHER.OBJ goto error

echo [472/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHSTOOTI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHSTOOTI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHSTOOTI.CPP >> TC.RSP
if exist BUILDTC\SHSTOOTI.OBJ del BUILDTC\SHSTOOTI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHSTOOTI.OBJ goto error

echo [473/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\CLCRSTUS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLCRSTUS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\CLCRSTUS.CPP >> TC.RSP
if exist BUILDTC\CLCRSTUS.OBJ del BUILDTC\CLCRSTUS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLCRSTUS.OBJ goto error

echo [474/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\CLTRSTUS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLTRSTUS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\CLTRSTUS.CPP >> TC.RSP
if exist BUILDTC\CLTRSTUS.OBJ del BUILDTC\CLTRSTUS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLTRSTUS.OBJ goto error

echo [475/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\MARAACCU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MARAACCU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\MARAACCU.CPP >> TC.RSP
if exist BUILDTC\MARAACCU.OBJ del BUILDTC\MARAACCU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MARAACCU.OBJ goto error

echo [476/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\ORGATHER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\ORGATHER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\ORGATHER.CPP >> TC.RSP
if exist BUILDTC\ORGATHER.OBJ del BUILDTC\ORGATHER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\ORGATHER.OBJ goto error

echo [477/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\POACCUMU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POACCUMU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\POACCUMU.CPP >> TC.RSP
if exist BUILDTC\POACCUMU.OBJ del BUILDTC\POACCUMU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POACCUMU.OBJ goto error

echo [478/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\PRARACCU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PRARACCU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\PRARACCU.CPP >> TC.RSP
if exist BUILDTC\PRARACCU.OBJ del BUILDTC\PRARACCU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PRARACCU.OBJ goto error

echo [479/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\SCRENDER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCRENDER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\SCRENDER.CPP >> TC.RSP
if exist BUILDTC\SCRENDER.OBJ del BUILDTC\SCRENDER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCRENDER.OBJ goto error

echo [480/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\SCVISTRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCVISTRA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\CLUSTERI\SCVISTRA.CPP >> TC.RSP
if exist BUILDTC\SCVISTRA.OBJ del BUILDTC\SCVISTRA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCVISTRA.OBJ goto error

echo [481/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISMESCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DISMESCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISMESCO.CPP >> TC.RSP
if exist BUILDTC\DISMESCO.OBJ del BUILDTC\DISMESCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DISMESCO.OBJ goto error

echo [482/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSENDP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLUSENDP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSENDP.CPP >> TC.RSP
if exist BUILDTC\CLUSENDP.OBJ del BUILDTC\CLUSENDP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLUSENDP.OBJ goto error

echo [483/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSHIER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLUSHIER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSHIER.CPP >> TC.RSP
if exist BUILDTC\CLUSHIER.OBJ del BUILDTC\CLUSHIER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLUSHIER.OBJ goto error

echo [484/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSLINK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLUSLINK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSLINK.CPP >> TC.RSP
if exist BUILDTC\CLUSLINK.OBJ del BUILDTC\CLUSLINK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLUSLINK.OBJ goto error

echo [485/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSNODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLUSNODE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSNODE.CPP >> TC.RSP
if exist BUILDTC\CLUSNODE.OBJ del BUILDTC\CLUSNODE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLUSNODE.OBJ goto error

echo [486/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSPAIR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLUSPAIR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSPAIR.CPP >> TC.RSP
if exist BUILDTC\CLUSPAIR.OBJ del BUILDTC\CLUSPAIR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLUSPAIR.OBJ goto error

echo [487/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSREFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLUSREFI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSREFI.CPP >> TC.RSP
if exist BUILDTC\CLUSREFI.OBJ del BUILDTC\CLUSREFI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLUSREFI.OBJ goto error

echo [488/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLURELRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLURELRE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLURELRE.CPP >> TC.RSP
if exist BUILDTC\CLURELRE.OBJ del BUILDTC\CLURELRE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLURELRE.OBJ goto error

echo [489/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSTRAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CLUSTRAN.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\CLUS\CLUSTRAN.CPP >> TC.RSP
if exist BUILDTC\CLUSTRAN.OBJ del BUILDTC\CLUSTRAN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CLUSTRAN.OBJ goto error

echo [490/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\DISCLOCA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DISCLOCA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\DISCLOCA.CPP >> TC.RSP
if exist BUILDTC\DISCLOCA.OBJ del BUILDTC\DISCLOCA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DISCLOCA.OBJ goto error

echo [491/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\DISCSEGM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DISCSEGM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\DISCSEGM.CPP >> TC.RSP
if exist BUILDTC\DISCSEGM.OBJ del BUILDTC\DISCSEGM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DISCSEGM.OBJ goto error

echo [492/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\DISCTABL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\DISCTABL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\DISCTABL.CPP >> TC.RSP
if exist BUILDTC\DISCTABL.OBJ del BUILDTC\DISCTABL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\DISCTABL.OBJ goto error

echo [493/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\OCCLINDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\OCCLINDE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\OCCLINDE.CPP >> TC.RSP
if exist BUILDTC\OCCLINDE.OBJ del BUILDTC\OCCLINDE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\OCCLINDE.OBJ goto error

echo [494/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\SHADREGI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHADREGI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\DISC\SHADREGI.CPP >> TC.RSP
if exist BUILDTC\SHADREGI.OBJ del BUILDTC\SHADREGI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHADREGI.OBJ goto error

echo [495/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\GEOM\CENTPROJ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CENTPROJ.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\GEOM\CENTPROJ.CPP >> TC.RSP
if exist BUILDTC\CENTPROJ.OBJ del BUILDTC\CENTPROJ.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CENTPROJ.OBJ goto error

echo [496/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\GEOM\PATCFRAM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PATCFRAM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\GEOM\PATCFRAM.CPP >> TC.RSP
if exist BUILDTC\PATCFRAM.OBJ del BUILDTC\PATCFRAM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PATCFRAM.OBJ goto error

echo [497/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\PLANAR\PLAPOLCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PLAPOLCL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\GEOM\GEP\PCLIP\PLANAR\PLAPOLCL.CPP >> TC.RSP
if exist BUILDTC\PLAPOLCL.OBJ del BUILDTC\PLAPOLCL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PLAPOLCL.OBJ goto error

echo [498/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\GEOM\SOURPOLY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOURPOLY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\GEOM\SOURPOLY.CPP >> TC.RSP
if exist BUILDTC\SOURPOLY.OBJ del BUILDTC\SOURPOLY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOURPOLY.OBJ goto error

echo [499/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\GEOM\SOUPOLBU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SOUPOLBU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\GEOM\SOUPOLBU.CPP >> TC.RSP
if exist BUILDTC\SOUPOLBU.OBJ del BUILDTC\SOUPOLBU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SOUPOLBU.OBJ goto error

echo [500/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\HIER\PATCMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PATCMESH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\HIER\PATCMESH.CPP >> TC.RSP
if exist BUILDTC\PATCMESH.OBJ del BUILDTC\PATCMESH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PATCMESH.OBJ goto error

echo [501/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\HIER\TRIAELEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRIAELEM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\HIER\TRIAELEM.CPP >> TC.RSP
if exist BUILDTC\TRIAELEM.OBJ del BUILDTC\TRIAELEM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRIAELEM.OBJ goto error

echo [502/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\HIER\TRIASPLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRIASPLI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\HIER\TRIASPLI.CPP >> TC.RSP
if exist BUILDTC\TRIASPLI.OBJ del BUILDTC\TRIASPLI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRIASPLI.OBJ goto error

echo [503/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\LINK\INITLINK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INITLINK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\LINK\INITLINK.CPP >> TC.RSP
if exist BUILDTC\INITLINK.OBJ del BUILDTC\INITLINK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INITLINK.OBJ goto error

echo [504/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\LINK\TRIALINK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRIALINK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\LINK\TRIALINK.CPP >> TC.RSP
if exist BUILDTC\TRIALINK.OBJ del BUILDTC\TRIALINK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRIALINK.OBJ goto error

echo [505/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\RECO\LINKSHAD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LINKSHAD.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\RECO\LINKSHAD.CPP >> TC.RSP
if exist BUILDTC\LINKSHAD.OBJ del BUILDTC\LINKSHAD.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LINKSHAD.OBJ goto error

echo [506/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\RECO\LOCAMESH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LOCAMESH.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\RECO\LOCAMESH.CPP >> TC.RSP
if exist BUILDTC\LOCAMESH.OBJ del BUILDTC\LOCAMESH.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LOCAMESH.OBJ goto error

echo [507/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\RECO\QUADTRIA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\QUADTRIA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\RECO\QUADTRIA.CPP >> TC.RSP
if exist BUILDTC\QUADTRIA.OBJ del BUILDTC\QUADTRIA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\QUADTRIA.OBJ goto error

echo [508/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\SOLV\MEMOGUAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MEMOGUAR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\SOLV\MEMOGUAR.CPP >> TC.RSP
if exist BUILDTC\MEMOGUAR.OBJ del BUILDTC\MEMOGUAR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MEMOGUAR.OBJ goto error

echo [509/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\SOLV\PARJACSO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PARJACSO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\SOLV\PARJACSO.CPP >> TC.RSP
if exist BUILDTC\PARJACSO.OBJ del BUILDTC\PARJACSO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PARJACSO.OBJ goto error

echo [510/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\SOLV\WORKSCRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\WORKSCRA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\SOLV\WORKSCRA.CPP >> TC.RSP
if exist BUILDTC\WORKSCRA.OBJ del BUILDTC\WORKSCRA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\WORKSCRA.OBJ goto error

echo [511/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\TRAN\POIFORFA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\POIFORFA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\TRAN\POIFORFA.CPP >> TC.RSP
if exist BUILDTC\POIFORFA.OBJ del BUILDTC\POIFORFA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POIFORFA.OBJ goto error

echo [512/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\TRAN\TRIFORFA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\TRIFORFA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\TRAN\TRIFORFA.CPP >> TC.RSP
if exist BUILDTC\TRIFORFA.OBJ del BUILDTC\TRIFORFA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\TRIFORFA.OBJ goto error

echo [513/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\TRAN\VISICLAS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\VISICLAS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\DM\TRAN\VISICLAS.CPP >> TC.RSP
if exist BUILDTC\VISICLAS.OBJ del BUILDTC\VISICLAS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\VISICLAS.OBJ goto error

echo [514/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\FORMFACT\FOFACLST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FOFACLST.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\FORMFACT\FOFACLST.CPP >> TC.RSP
if exist BUILDTC\FOFACLST.OBJ del BUILDTC\FOFACLST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FOFACLST.OBJ goto error

echo [515/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\FORMFACT\FOFASTRM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FOFASTRM.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\FORMFACT\FOFASTRM.CPP >> TC.RSP
if exist BUILDTC\FOFASTRM.OBJ del BUILDTC\FOFASTRM.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FOFASTRM.OBJ goto error

echo [516/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\BAQUGASI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BAQUGASI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\BAQUGASI.CPP >> TC.RSP
if exist BUILDTC\BAQUGASI.OBJ del BUILDTC\BAQUGASI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BAQUGASI.OBJ goto error

echo [517/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\BATRGASI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\BATRGASI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\BATRGASI.CPP >> TC.RSP
if exist BUILDTC\BATRGASI.OBJ del BUILDTC\BATRGASI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\BATRGASI.OBJ goto error

echo [518/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\FOFAWKSP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\FOFAWKSP.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\FOFAWKSP.CPP >> TC.RSP
if exist BUILDTC\FOFAWKSP.OBJ del BUILDTC\FOFAWKSP.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FOFAWKSP.OBJ goto error

echo [519/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GABALERK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GABALERK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GABALERK.CPP >> TC.RSP
if exist BUILDTC\GABALERK.OBJ del BUILDTC\GABALERK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GABALERK.OBJ goto error

echo [520/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALDIRPO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALDIRPO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALDIRPO.CPP >> TC.RSP
if exist BUILDTC\GALDIRPO.OBJ del BUILDTC\GALDIRPO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALDIRPO.OBJ goto error

echo [521/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GAELLERK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GAELLERK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GAELLERK.CPP >> TC.RSP
if exist BUILDTC\GAELLERK.OBJ del BUILDTC\GAELLERK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GAELLERK.OBJ goto error

echo [522/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GAELTABL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GAELTABL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GAELTABL.CPP >> TC.RSP
if exist BUILDTC\GAELTABL.OBJ del BUILDTC\GAELTABL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GAELTABL.OBJ goto error

echo [523/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALFACTA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALFACTA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALFACTA.CPP >> TC.RSP
if exist BUILDTC\GALFACTA.OBJ del BUILDTC\GALFACTA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALFACTA.OBJ goto error

echo [524/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALGEOTA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALGEOTA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALGEOTA.CPP >> TC.RSP
if exist BUILDTC\GALGEOTA.OBJ del BUILDTC\GALGEOTA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALGEOTA.OBJ goto error

echo [525/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALLTABL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALLTABL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALLTABL.CPP >> TC.RSP
if exist BUILDTC\GALLTABL.OBJ del BUILDTC\GALLTABL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALLTABL.OBJ goto error

echo [526/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALITABL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALITABL.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALITABL.CPP >> TC.RSP
if exist BUILDTC\GALITABL.OBJ del BUILDTC\GALITABL.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALITABL.OBJ goto error

echo [527/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALERADI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALERADI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GALERADI.CPP >> TC.RSP
if exist BUILDTC\GALERADI.OBJ del BUILDTC\GALERADI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALERADI.OBJ goto error

echo [528/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GASTLERK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GASTLERK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\GASTLERK.CPP >> TC.RSP
if exist BUILDTC\GASTLERK.OBJ del BUILDTC\GASTLERK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GASTLERK.OBJ goto error

echo [529/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\INTERACT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\INTERACT.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\INTERACT.CPP >> TC.RSP
if exist BUILDTC\INTERACT.OBJ del BUILDTC\INTERACT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\INTERACT.OBJ goto error

echo [530/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\SCVISWOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SCVISWOR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\HIERMODE\SCVISWOR.CPP >> TC.RSP
if exist BUILDTC\SCVISWOR.OBJ del BUILDTC\SCVISWOR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SCVISWOR.OBJ goto error

echo [531/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\LINKING\LICLSTNK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LICLSTNK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\LINKING\LICLSTNK.CPP >> TC.RSP
if exist BUILDTC\LICLSTNK.OBJ del BUILDTC\LICLSTNK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LICLSTNK.OBJ goto error

echo [532/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\LINKING\LISISTNK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\LISISTNK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\LINKING\LISISTNK.CPP >> TC.RSP
if exist BUILDTC\LISISTNK.OBJ del BUILDTC\LISISTNK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LISISTNK.OBJ goto error

echo [533/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\REFINEME\HIRESTER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HIRESTER.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\REFINEME\HIRESTER.CPP >> TC.RSP
if exist BUILDTC\HIRESTER.OBJ del BUILDTC\HIRESTER.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HIRESTER.OBJ goto error

echo [534/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\GALCANLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALCANLI.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\GALCANLI.CPP >> TC.RSP
if exist BUILDTC\GALCANLI.OBJ del BUILDTC\GALCANLI.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALCANLI.OBJ goto error

echo [535/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\GALOCCTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALOCCTE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\GALOCCTE.CPP >> TC.RSP
if exist BUILDTC\GALOCCTE.OBJ del BUILDTC\GALOCCTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALOCCTE.OBJ goto error

echo [536/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\GALVISQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALVISQU.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\GALVISQU.CPP >> TC.RSP
if exist BUILDTC\GALVISQU.OBJ del BUILDTC\GALVISQU.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALVISQU.OBJ goto error

echo [537/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\GALVISWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GALVISWO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\GALVISWO.CPP >> TC.RSP
if exist BUILDTC\GALVISWO.OBJ del BUILDTC\GALVISWO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GALVISWO.OBJ goto error

echo [538/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\SHCAADOW.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHCAADOW.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\SHCAADOW.CPP >> TC.RSP
if exist BUILDTC\SHCAADOW.OBJ del BUILDTC\SHCAADOW.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHCAADOW.OBJ goto error

echo [539/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\SHAFTSHA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHAFTSHA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\SHAFTSHA.CPP >> TC.RSP
if exist BUILDTC\SHAFTSHA.OBJ del BUILDTC\SHAFTSHA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHAFTSHA.OBJ goto error

echo [540/1065] Compiling SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\SHAFPOLY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SHAFPOLY.OBJ >> TC.RSP
echo SRC\MAIN\V\T\RENDER\GI\GALERKIN\SHAFCULL\SHAFPOLY.CPP >> TC.RSP
if exist BUILDTC\SHAFPOLY.OBJ del BUILDTC\SHAFPOLY.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SHAFPOLY.OBJ goto error

echo [541/1065] Compiling SRC\MAIN\V\T\IO\FPERSELM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [542/1065] Compiling SRC\MAIN\V\T\IO\PERSELEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [543/1065] Compiling SRC\MAIN\V\T\IO\PERSLABL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [544/1065] Compiling SRC\MAIN\V\T\IO\PEREVENT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [545/1065] Compiling SRC\MAIN\V\T\IO\PEREVSNK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [546/1065] Compiling SRC\MAIN\V\T\IO\MONPEREL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [547/1065] Compiling SRC\MAIN\V\T\IO\RBPEVSNK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [548/1065] Compiling SRC\MAIN\V\T\IO\FILELOCA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [549/1065] Compiling SRC\MAIN\V\T\IO\GZIPEREL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [550/1065] Compiling SRC\MAIN\V\T\IO\WRAPPER\FILUNCWR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [551/1065] Compiling SRC\MAIN\V\T\IO\WRAPPER\PIPINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [552/1065] Compiling SRC\MAIN\V\T\IO\WRAPPER\PIPOUTST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [553/1065] Compiling SRC\MAIN\V\T\IO\WRAPPER\MAT2X2PR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [554/1065] Compiling SRC\MAIN\V\T\IO\WRAPPER\VEC3DPRI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [555/1065] Compiling SRC\MAIN\V\T\IO\GUI\DIALPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [556/1065] Compiling SRC\MAIN\V\T\IO\GUI\GUIPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [557/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\ENVIPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [558/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\WRITEOBJ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [559/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\GTS\WRITEGTS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [560/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VTK\WRITEVTK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [561/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\READEOBJ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [562/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PLY\READEPLY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [563/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PLY\REAPLYRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [564/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJLIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [565/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJMAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [566/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJMES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [567/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\OBJ\_ROBJVER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [568/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PLY\_RPLYHEA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [569/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PLY\_RPLYREC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [570/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MD2PERSI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [571/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\READ3DS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [572/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSCHK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [573/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSMAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [574/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSMAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [575/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MAX3DS\_R3DSMSH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [576/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MIT\REAMITSC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [577/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFCOLOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [578/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFERROR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [579/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFIINRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [580/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFINCRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [581/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [582/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [583/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATC1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [584/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [585/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFREADE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [586/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFREACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [587/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGBOFAEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [588/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGCOENSU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [589/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFCOLRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [590/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFENTIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [591/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFENTCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [592/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFGEOAS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [593/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFINPUT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [594/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFINPST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [595/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATC2.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [596/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGMAENSU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [597/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [598/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFMATSE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [599/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFOBJCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [600/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGOBNASU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [601/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFREAST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [602/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGSUNOMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [603/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTESMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [604/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTOKVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [605/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRANS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [606/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRAAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [607/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGTRARDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [608/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [609/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRAST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [610/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFTRASU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [611/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFVERCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [612/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGVEFAES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [613/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGFVERRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [614/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MGF\MGVIPRTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [615/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\IMAGPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [616/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\IMAGPRGB.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [617/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\IMAGPTAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [618/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\EXR\EXRLIB.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\EXRLIB.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\EXR\EXRLIB.CPP >> TC.RSP
if exist BUILDTC\EXRLIB.OBJ del BUILDTC\EXRLIB.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\EXRLIB.OBJ goto error

echo [619/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\EXR\EXRWAVE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\EXRWAVE.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\EXR\EXRWAVE.CPP >> TC.RSP
if exist BUILDTC\EXRWAVE.OBJ del BUILDTC\EXRWAVE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\EXRWAVE.OBJ goto error

echo [620/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\EXR\EXRHUFF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\EXRHUFF.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\EXR\EXRHUFF.CPP >> TC.RSP
if exist BUILDTC\EXRHUFF.OBJ del BUILDTC\EXRHUFF.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\EXRHUFF.OBJ goto error

echo [621/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\EXR\IMGPEXR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMGPEXR.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\EXR\IMGPEXR.CPP >> TC.RSP
if exist BUILDTC\IMGPEXR.OBJ del BUILDTC\IMGPEXR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMGPEXR.OBJ goto error

echo [622/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DDS\IMGPDDS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMGPDDS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\DDS\IMGPDDS.CPP >> TC.RSP
if exist BUILDTC\IMGPDDS.OBJ del BUILDTC\IMGPDDS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMGPDDS.OBJ goto error

echo [623/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\IMGPRAW.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMGPRAW.OBJ >> TC.RSP
echo SRC\MAIN\V\T\IO\IMAGE\IMGPRAW.CPP >> TC.RSP
if exist BUILDTC\IMGPRAW.OBJ del BUILDTC\IMGPRAW.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMGPRAW.OBJ goto error

echo [624/1065] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\TEXTUTIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [625/1065] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\FROM2D\CORGIMHU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [626/1065] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\FROM2D\IMAGTEXT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [627/1065] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\FROM2D\SOTECOMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [628/1065] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\PROCEDUR\BUMTEXFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [629/1065] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\PROCEDUR\COLTEXFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [630/1065] Compiling SRC\MAIN\V\T\MEDIA\SOLITEXT\PROCEDUR\PROCNOIS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [631/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBPIXEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [632/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBAPIXE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [633/1065] Compiling SRC\MAIN\V\T\MEDIA\SHAPDESC\SHAPDESC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [634/1065] Compiling SRC\MAIN\V\T\MEDIA\PALETTE\RGBCOLP1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [635/1065] Compiling SRC\MAIN\V\T\MEDIA\FONT\VGAFONT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [636/1065] Compiling SRC\MAIN\V\T\MEDIA\PALETTE\RGBCOLPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [637/1065] Compiling SRC\MAIN\V\T\MEDIA\PALETTE\RGPRCOPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [638/1065] Compiling SRC\MAIN\V\T\MEDIA\PALETTE\GRASCAPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [639/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\IMAGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [640/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMAU1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [641/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\HALFMIPS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\HALFMIPS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\HALFMIPS.CPP >> TC.RSP
if exist BUILDTC\HALFMIPS.OBJ del BUILDTC\HALFMIPS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\HALFMIPS.OBJ goto error

echo [642/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\MIPSIZES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\MIPSIZES.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\MIPSIZES.CPP >> TC.RSP
if exist BUILDTC\MIPSIZES.OBJ del BUILDTC\MIPSIZES.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\MIPSIZES.OBJ goto error

echo [643/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\GRYALPHA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\GRYALPHA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\GRYALPHA.CPP >> TC.RSP
if exist BUILDTC\GRYALPHA.OBJ del BUILDTC\GRYALPHA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\GRYALPHA.OBJ goto error

echo [644/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\IMGOPS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\IMGOPS.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MEDIA\IMAGE\IMGOPS.CPP >> TC.RSP
if exist BUILDTC\IMGOPS.OBJ del BUILDTC\IMGOPS.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\IMGOPS.OBJ goto error

echo [645/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMFLU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [646/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMAUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [647/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGIMHDUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [648/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\INCOIMUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [649/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\INCOIMHU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [650/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\RGBIMACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [651/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\ZBUFFER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [652/1065] Compiling SRC\MAIN\V\T\MEDIA\IMAGE\NORMAMAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [653/1065] Compiling SRC\MAIN\V\T\MEDIA\CALLIGRA\CAL2DBUF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [654/1065] Compiling SRC\MAIN\V\T\MEDIA\CALLIGRA\CAL3DBUF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [655/1065] Compiling SRC\MAIN\V\T\MEDIA\SHAPDESC\PRCOSHDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [656/1065] Compiling SRC\MAIN\V\T\MEDIA\SHAPDESC\FOUSHADE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [657/1065] Compiling SRC\MAIN\V\T\MEDIA\SHAPDESC\GEOMMETA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [658/1065] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\SIMPMATE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [659/1065] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\MICFACMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [660/1065] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\SHADTYPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [661/1065] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\INDILLMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [662/1065] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\RENDCONF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [663/1065] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\PHONLOBE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [664/1065] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\PHONMATE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [665/1065] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\SCATFRAM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [666/1065] Compiling SRC\MAIN\V\T\ENVI\MATERIAL\TEXTURE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [667/1065] Compiling SRC\MAIN\V\T\PROCESSI\CURVMODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [668/1065] Compiling SRC\MAIN\V\T\PROCESSI\IMAGPROC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [669/1065] Compiling SRC\MAIN\V\T\ENVI\BACKGROU\CUBEBACK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [670/1065] Compiling SRC\MAIN\V\T\ENVI\BACKGROU\SPHRBACK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\SPHRBACK.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\BACKGROU\SPHRBACK.CPP >> TC.RSP
if exist BUILDTC\SPHRBACK.OBJ del BUILDTC\SPHRBACK.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\SPHRBACK.OBJ goto error

echo [671/1065] Compiling SRC\MAIN\V\T\ENVI\BACKGROU\FIXEBACK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [672/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\POBOSOMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [673/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\_POBOSOO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [674/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\FALLBA\_POBOSIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [675/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOSC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [676/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\_POBOSVN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [677/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_PBSSOA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [678/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_POBOSIO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [679/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\SLICIN\_POBOSOS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [680/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_SETOPTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [681/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_SETOPCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [682/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSSOVF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [683/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSSOVV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [684/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_SEOPCUR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [685/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_SETOPNE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [686/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSNEIC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [687/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\TOP\_POBOSFT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [688/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\TOP\_PBSSNEC.CPP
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

echo [689/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\TOP\_POBOSSF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [690/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\INT\_POBOSSI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [691/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\_POBOSSO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [692/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\BOO\CLA\_PBSSNIC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [693/1065] Compiling SRC\MAIN\V\T\MATHCORE\STATISTI\POBOSOST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\STATISTI\POBOSOST.CPP >> TC.RSP
if exist BUILDTC\POBOSOST.OBJ del BUILDTC\POBOSOST.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\POBOSOST.OBJ goto error

echo [694/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\FIXTUR\SITEGELI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [695/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\FIXTUR\CSKUBOFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [696/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\GEP\PSO\VALIDA\_POBOSFV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [697/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PARCURPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [698/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\PABICUPP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [699/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\RGCOPAPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [700/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\VGAFOPER.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [701/1065] Compiling SRC\MAIN\ORG\W3C\DOM\NODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [702/1065] Compiling SRC\MAIN\JAVAX\XML\PARSERS\DOCUBUIL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [703/1065] Compiling SRC\MAIN\JAVAX\XML\TRANSFOR\TRANSFOR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [704/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [705/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDBUTGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [706/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGCOMM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [707/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGDIAL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [708/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDDIAEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [709/1065] Compiling SRC\MAIN\V\T\GUI\DIALOG\COMPONEN\DIAFILFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [710/1065] Compiling SRC\MAIN\V\T\GUI\DIALOG\COMPONEN\DIATRENO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [711/1065] Compiling SRC\MAIN\V\T\GUI\DIALOG\RUNTIME\DIALSESS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [712/1065] Compiling SRC\MAIN\V\T\GUI\DIALOG\COMPONEN\DIATRERO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [713/1065] Compiling SRC\MAIN\V\T\GUI\DIALOG\RUNTIME\DIAFOLAY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [714/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGMENU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [715/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDMENEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [716/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDMENIT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [717/1065] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VIEWPORT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [718/1065] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VIEELESC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [719/1065] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VIEWPSET.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [720/1065] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VISEINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [721/1065] Compiling SRC\MAIN\V\T\GUI\VIEWPORT\VIEINTTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [722/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\GIZSOLTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [723/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\GIVEARBU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [724/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\INPUGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [725/1065] Compiling SRC\MAIN\V\T\GUI\MEDIA\MEDPLBAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [726/1065] Compiling SRC\MAIN\V\T\GUI\MEDIA\MEPLBACO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [727/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\INGIVACR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [728/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\REFFRAGI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [729/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\TRANGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [730/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\TRGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [731/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\ROTAGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [732/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\ROGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [733/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\CACOGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [734/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\CACOGIAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [735/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\CCGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [736/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\SCALGIZM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [737/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\SCGIINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [738/1065] Compiling SRC\MAIN\V\T\GUI\PRESELEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [739/1065] Compiling SRC\MAIN\V\T\ENVI\BACKGROU\BACKGROU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [740/1065] Compiling SRC\MAIN\V\T\MEDIA\MEDIENTI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [741/1065] Compiling SRC\MAIN\V\T\GUI\CAMERA\CAMECONT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\GUI\CAMERA\CAMECONT.CPP >> TC.RSP
if exist BUILDTC\CAMECONT.OBJ del BUILDTC\CAMECONT.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMECONT.OBJ goto error

echo [742/1065] Compiling SRC\MAIN\V\T\GUI\COMMLIST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [743/1065] Compiling SRC\MAIN\V\T\GUI\CONTROLL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [744/1065] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVICON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [745/1065] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVICMD.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [746/1065] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVICMQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [747/1065] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVICFP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [748/1065] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVILIS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [749/1065] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVIREQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [750/1065] Compiling SRC\MAIN\V\T\GUI\CONTROLS\GUIVIRFW.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [751/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VICLA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [752/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VIELP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [753/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOVIELPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [754/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\GUS\GUPAELPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [755/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMALIPI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [756/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMALIP1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [757/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMAVEPI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [758/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMAVEP1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [759/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOMAWAPI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [760/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\DOOM\DOVIPLVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [761/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANKEYB.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [762/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIATYPKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [763/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\INSTRVIE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [764/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\INSVIECO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [765/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\INSVIEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [766/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\FMSYNTHE\FMINSVIE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [767/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\SAMPLEDS\SAMINSVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [768/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\MIPIROTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [769/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIANROLL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [770/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [771/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [772/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [773/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLNO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [774/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [775/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [776/1065] Compiling SRC\MAIN\V\T\GUI\MUSIC\PIANOROL\PIAROLVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [777/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VISEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [778/1065] Compiling SRC\MAIN\V\T\GUI\VIEWER\MD2\MD2VISGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [779/1065] Compiling SRC\MAIN\V\T\GUI\GIZMO\GIZMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [780/1065] Compiling SRC\MAIN\V\T\GUI\FEEDBACK\PROGMONI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [781/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\WIDGELEM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [782/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGVARI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [783/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGBOVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [784/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGCOVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [785/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGDOVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [786/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGINVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [787/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGSTVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [788/1065] Compiling SRC\MAIN\V\T\GUI\WIDGET\VARIABLE\WIDGVEVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [789/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMERICS\FLOAINTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMERICS\FLOAINTE.CPP >> TC.RSP
if exist BUILDTC\FLOAINTE.OBJ del BUILDTC\FLOAINTE.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FLOAINTE.OBJ goto error

echo [790/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMERICS\PERIPARA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\PERIPARA.OBJ >> TC.RSP
echo SRC\MAIN\V\T\MATHCORE\NUMERICS\PERIPARA.CPP >> TC.RSP
if exist BUILDTC\PERIPARA.OBJ del BUILDTC\PERIPARA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\PERIPARA.OBJ goto error

echo [791/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYCROSS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [792/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYCROQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [793/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYCROSI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [794/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYBOUND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [795/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYSOLBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [796/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYSOLCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [797/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYINSPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [798/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\RAYINSST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [799/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\GEOMBOUN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [800/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\ELEMENT\GEOQUEWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [801/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFFELLDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [802/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFELDIBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [803/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFELDUBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [804/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\AFELMIDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [805/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\ORTELLDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [806/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\QUAINTBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [807/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOEU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [808/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOFC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [809/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POBS\POBOSOMC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [810/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\AFFIPLAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [811/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\AFFTOLMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [812/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\INRACRBU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [813/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\SCENSOLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [814/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\AABBINHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [815/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\TRIACCST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [816/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BINSAHHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [817/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BISATRHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [818/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BISAINHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [819/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\GRTRIHIE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [820/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BINSAHTW.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [821/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\GRTRAVWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [822/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\RAYQUEWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [823/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\AABBOUVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [824/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\AXALBOBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [825/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\BOUVOLHI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [826/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\PRRAHIEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [827/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\BVH\RAYSLARE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [828/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\POINT\POINCLOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [829/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\SURFACE\SUBBEZPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [830/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\BLOBCOMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [831/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\BLOBSOLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [832/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\HEIFIESO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [833/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\IMPLSOLI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [834/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\PLAHALSP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [835/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\POLYSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [836/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\VOLUM\QUADSURF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [837/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\READALTI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [838/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MIT\REMIQUGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [839/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\MIT\REMITRGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [840/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRGENOEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [841/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRGENOIM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [842/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODBU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [843/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLPARS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [844/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLTOKE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [845/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\PERSWRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [846/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\READWRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [847/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRITWRL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [848/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRBUINNT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [849/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLCAMMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [850/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLDIAG.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [851/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLDOCU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [852/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLEXPCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [853/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLFIEDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [854/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLFIETY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [855/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLFIEVA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [856/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [857/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [858/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLNODTY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [859/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLPROT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [860/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLPROEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [861/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLRESPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [862/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLROUTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [863/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLSCEEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [864/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLSCEIM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [865/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLSTAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [866/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRLTRADE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [867/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\VRML\WRFIREPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [868/1065] Compiling SRC\MAIN\V\T\PROCESSI\BEZPATTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [869/1065] Compiling SRC\MAIN\V\T\PROCESSI\SOBOTERE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [870/1065] Compiling SRC\MAIN\V\T\PROCESSI\SOLBOUTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [871/1065] Compiling SRC\MAIN\V\T\RENDER\RAYTRACI\SNELREFR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [872/1065] Compiling SRC\MAIN\V\T\RENDER\SHADERS\SHADTRAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [873/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGBODY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [874/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGBODOP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [875/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSCRMEFI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [876/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGDYADI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [877/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGDYASO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [878/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGDYATR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [879/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXAAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [880/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXAPL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [881/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXAQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [882/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXATR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [883/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXPRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [884/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGEXPEQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [885/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGOPEVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [886/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPLAEX.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [887/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [888/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOICA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [889/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOICL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [890/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIEV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [891/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIPR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [892/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIWI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [893/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGPOIWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [894/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYCL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [895/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVBA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [896/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVCU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [897/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGMEMCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
echo -v- >> TC.RSP
echo -vi- >> TC.RSP
echo -w-inl >> TC.RSP
echo -DVITRAL_WITHOUT_PTHREADS >> TC.RSP
echo -DTURBO_C_286_ENABLED >> TC.RSP
echo -IC:\TURBOC\INCLUDE >> TC.RSP
echo -I..\DOS\SRC\MAIN >> TC.RSP
echo -I..\DOS\SRC\MAIN\V\KERNEL\286 >> TC.RSP
echo -ISRC;SRC\MAIN >> TC.RSP
echo -oBUILDTC\CSGMEMCO.OBJ >> TC.RSP
echo SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGMEMCO.CPP >> TC.RSP
if exist BUILDTC\CSGMEMCO.OBJ del BUILDTC\CSGMEMCO.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CSGMEMCO.OBJ goto error

echo [898/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [899/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [900/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRAEVRE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [901/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYLE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [902/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRALEBA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [903/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRALEQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [904/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYPL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [905/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRASUEV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [906/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGRAYWO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [907/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSRORACL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [908/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGSOLBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [909/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGSOLEQ.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [910/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGTREE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [911/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\CSG\CSGVERST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [912/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOBSLEBO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [913/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOBSLEPO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [914/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOBSPNO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [915/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOBSPALI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [916/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOBSPTR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [917/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOLIBLGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [918/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOMMAP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [919/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMADYST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [920/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMALIFR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [921/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMALISF.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [922/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMATHCA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [923/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMATHTY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [924/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOMAVECO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [925/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOOPLAGE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [926/1065] Compiling SRC\MAIN\V\T\ENVI\GEOM\DOOM\DOSEREPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [927/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\SCENWALK.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [928/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\WALKCOMM.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [929/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\WALCOMSO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [930/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOBLSEEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [931/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOLISIEL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [932/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOLISIEP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [933/1065] Compiling SRC\MAIN\V\T\ENVI\SCENE\DOOM\DOOMAPSU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [934/1065] Compiling SRC\MAIN\V\T\GUI\CAMERA\CAMCONWA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\GUI\CAMERA\CAMCONWA.CPP >> TC.RSP
if exist BUILDTC\CAMCONWA.OBJ del BUILDTC\CAMCONWA.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\CAMCONWA.OBJ goto error

echo [935/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\DOODEMPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [936/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\DOOMAPPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [937/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\DOOWADPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [938/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\WAD\DOOLUMKI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [939/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\WAD\WADARCPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [940/1065] Compiling SRC\MAIN\V\T\IO\GEOMETRY\DOOM\WAD\WADDIREC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [941/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\IMAPERPC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [942/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOCOMAPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [943/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOOLUMBY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [944/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOMAMEPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [945/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOOPALPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [946/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOOPICPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [947/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOSPFRPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [948/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTESCPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [949/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTECOPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [950/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTEDEPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [951/1065] Compiling SRC\MAIN\V\T\IO\IMAGE\DOOM\DOTELUPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [952/1065] Compiling SRC\MAIN\V\T\IO\MUSIC\GUSPATPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [953/1065] Compiling SRC\MAIN\V\T\IO\MUSIC\MIDIPERS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [954/1065] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\DMGUPAMP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [955/1065] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\DMINBAPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [956/1065] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\MUSHEADE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [957/1065] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\MUSPERSI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [958/1065] Compiling SRC\MAIN\V\T\IO\MUSIC\DOOM\MUSSCORE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [959/1065] Compiling SRC\MAIN\V\T\IO\SOUND\DMPCSPPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [960/1065] Compiling SRC\MAIN\V\T\IO\SOUND\DMXSOUPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [961/1065] Compiling SRC\MAIN\V\T\IO\SOUND\DOOM\DOSOLUPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [962/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOCOLMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [963/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOCOLM1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [964/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOMAPME.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [965/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOMPICT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [966/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOPICAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [967/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOPIANRA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [968/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOSKYFA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [969/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOSPRFR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [970/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOTEXSC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [971/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOTEXDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [972/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOTEXLU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [973/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOSOULU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [974/1065] Compiling SRC\MAIN\V\T\MEDIA\DOOM\DOOMAPSO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [975/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDISEQU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [976/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\GENEMIDI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [977/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDIACCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [978/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDDEVOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [979/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDIEVEN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [980/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDEVECO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [981/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDEVECT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [982/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIEVMETY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [983/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDLIVSY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [984/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDINOTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [985/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDIPLAY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [986/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDPORSY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [987/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDISEQR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [988/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDTEMMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [989/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\MIDITRAC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [990/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMENVELO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [991/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMENVCUR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [992/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMINSTRU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [993/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMINSBAN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [994/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMINSPAR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [995/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMNOTES.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [996/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMOPERAT.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [997/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMPLAVOI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [998/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMSYNTHE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [999/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMSYNOPE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1000/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMSYNVOI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1001/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMVOICE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1002/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMVOIMON.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1003/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\FMVOIWAV.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1004/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\MIDINOT1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1005/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLCHIP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1006/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLOPERA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1007/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLREGTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1008/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLREGIS.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1009/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLSYNTH.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1010/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLSYNVO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1011/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\OPLWAVTA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1012/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\PLAYVOIC.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1013/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPENVE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1014/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMENVCU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1015/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMENVST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1016/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPINST.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1017/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMINSBA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1018/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMINSMA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1019/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMINSPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1020/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPOSCI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1021/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMPREGI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1022/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMREGTE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1023/1065] Compiling SRC\MAIN\V\T\MEDIA\MUSIC\SYNTHESI\SAMVOIMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1024/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCSPESOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1025/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCSPSOSY.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1026/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUND.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1027/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1028/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1029/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\PCMSOUPL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1030/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\SIPCSOOU.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1031/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\SOUNDEVI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1032/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\SOUNMIXE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1033/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\VIRSOUDE.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1034/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\SOUNSOUR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1035/1065] Compiling SRC\MAIN\V\T\MEDIA\SOUND\AUDIO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1036/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\FIXPOIAR\FIXEPOIN.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\FIXPOIAR\FIXEPOIN.CPP >> TC.RSP
if exist BUILDTC\FIXEPOIN.OBJ del BUILDTC\FIXEPOIN.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\FIXEPOIN.OBJ goto error

echo [1037/1065] Compiling SRC\MAIN\V\T\MATHCORE\NUMEANAL\LUT\LOUPTATR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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
echo SRC\MAIN\V\T\MATHCORE\NUMEANAL\LUT\LOUPTATR.CPP >> TC.RSP
if exist BUILDTC\LOUPTATR.OBJ del BUILDTC\LOUPTATR.OBJ
tcc @TC.RSP > TC.LOG
if errorlevel 1 goto error
if not exist BUILDTC\LOUPTATR.OBJ goto error

echo [1038/1065] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOMDEMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1039/1065] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOODEMPL.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1040/1065] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOMAPCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1041/1065] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOPLAMO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1042/1065] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOSCEWA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1043/1065] Compiling SRC\MAIN\V\T\PHYSICS\DOOM\DOOTICCO.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1044/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBSLEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1045/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBLSEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1046/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBSNOPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1047/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBSTRLA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1048/1065] Compiling SRC\MAIN\V\T\RENDER\MUSIC\FMINVIP1.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1049/1065] Compiling SRC\MAIN\V\T\RENDER\MUSIC\INVIEPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1050/1065] Compiling SRC\MAIN\V\T\RENDER\MUSIC\SAINVIPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1051/1065] Compiling SRC\MAIN\V\T\RENDER\MUSIC\PIAROPAI.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1052/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOBSTRPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1053/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOCOMAPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1054/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOLIBLGP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1055/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOLISEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1056/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOMALIPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1057/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOMATHPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1058/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOMAVEPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1059/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOSEFLPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1060/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOSEMEGR.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1061/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOSEREPP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1062/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOSERRTP.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1063/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOTECOLA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1064/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOTECOPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

echo [1065/1065] Compiling SRC\MAIN\V\T\RENDER\DOOM\DOTELUPA.CPP
echo -c > TC.RSP
echo -ml >> TC.RSP
echo -f87 >> TC.RSP
echo -O1 >> TC.RSP
echo -d >> TC.RSP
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

