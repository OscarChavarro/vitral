@echo off
if not exist BUILD md BUILD

del BUILD\BASECOMM.LIB > NUL
echo BASECOMM.LIB Adding BUILDTC\VSDK.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\VSDK.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00000
type TLIB.LOG
goto error
:L00000
echo BASECOMM.LIB Adding BUILDTC\CPP98SUP.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\CPP98SUP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00001
type TLIB.LOG
goto error
:L00001
echo BASECOMM.LIB Adding BUILDTC\SYSTPROP.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\SYSTPROP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00002
type TLIB.LOG
goto error
:L00002
echo BASECOMM.LIB Adding BUILDTC\ENTITY.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\ENTITY.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00003
type TLIB.LOG
goto error
:L00003
echo BASECOMM.LIB Adding BUILDTC\ENTCONAC.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\ENTCONAC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00004
type TLIB.LOG
goto error
:L00004
echo BASECOMM.LIB Adding BUILDTC\LOGGER.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\LOGGER.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00005
type TLIB.LOG
goto error
:L00005
echo BASECOMM.LIB Adding BUILDTC\RAYTSTAT.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\RAYTSTAT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00006
type TLIB.LOG
goto error
:L00006
echo BASECOMM.LIB Adding BUILDTC\RAYTCNTR.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\RAYTCNTR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00007
type TLIB.LOG
goto error
:L00007
echo BASECOMM.LIB Adding BUILDTC\RENRAYST.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\RENRAYST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00008
type TLIB.LOG
goto error
:L00008
echo BASECOMM.LIB Adding BUILDTC\ARRAALLO.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\ARRAALLO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00009
type TLIB.LOG
goto error
:L00009
echo BASECOMM.LIB Adding BUILDTC\HEAPARAL.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\HEAPARAL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00010
type TLIB.LOG
goto error
:L00010
echo BASECOMM.LIB Adding BUILDTC\SOLTEXST.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\SOLTEXST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00011
type TLIB.LOG
goto error
:L00011
echo BASECOMM.LIB Adding BUILDTC\GEOMSTAT.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\GEOMSTAT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00012
type TLIB.LOG
goto error
:L00012
echo BASECOMM.LIB Adding BUILDTC\COLORRGB.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\COLORRGB.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00013
type TLIB.LOG
goto error
:L00013
echo BASECOMM.LIB Adding BUILDTC\CIE.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\CIE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00014
type TLIB.LOG
goto error
:L00014
echo BASECOMM.LIB Adding BUILDTC\TONEMAP.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\TONEMAP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00015
type TLIB.LOG
goto error
:L00015
echo BASECOMM.LIB Adding BUILDTC\TMCONTXT.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\TMCONTXT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00016
type TLIB.LOG
goto error
:L00016
echo BASECOMM.LIB Adding BUILDTC\WARDTM.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\WARDTM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00017
type TLIB.LOG
goto error
:L00017
echo BASECOMM.LIB Adding BUILDTC\TUMRUSTM.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\TUMRUSTM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00018
type TLIB.LOG
goto error
:L00018
echo BASECOMM.LIB Adding BUILDTC\RTUMRUTM.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\RTUMRUTM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00019
type TLIB.LOG
goto error
:L00019
echo BASECOMM.LIB Adding BUILDTC\FERWERTM.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\FERWERTM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00020
type TLIB.LOG
goto error
:L00020
echo BASECOMM.LIB Adding BUILDTC\LIGHTNTM.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\LIGHTNTM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00021
type TLIB.LOG
goto error
:L00021
echo BASECOMM.LIB Adding BUILDTC\COMPLEX.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\COMPLEX.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00022
type TLIB.LOG
goto error
:L00022
echo BASECOMM.LIB Adding BUILDTC\MATRINXM.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\MATRINXM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00023
type TLIB.LOG
goto error
:L00023
echo BASECOMM.LIB Adding BUILDTC\MATR4X4D.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\MATR4X4D.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00024
type TLIB.LOG
goto error
:L00024
echo BASECOMM.LIB Adding BUILDTC\MATR4X4F.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\MATR4X4F.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00025
type TLIB.LOG
goto error
:L00025
echo BASECOMM.LIB Adding BUILDTC\ALGEPRIM.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\ALGEPRIM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00026
type TLIB.LOG
goto error
:L00026
echo BASECOMM.LIB Adding BUILDTC\COORSYST.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\COORSYST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00027
type TLIB.LOG
goto error
:L00027
echo BASECOMM.LIB Adding BUILDTC\LINALGEN.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\LINALGEN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00028
type TLIB.LOG
goto error
:L00028
echo BASECOMM.LIB Adding BUILDTC\COMPGEOM.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\COMPGEOM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00029
type TLIB.LOG
goto error
:L00029
echo BASECOMM.LIB Adding BUILDTC\LOUPTAC1.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\LOUPTAC1.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00030
type TLIB.LOG
goto error
:L00030
echo BASECOMM.LIB Adding BUILDTC\LOUPTASI.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\LOUPTASI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00031
type TLIB.LOG
goto error
:L00031
echo BASECOMM.LIB Adding BUILDTC\POLYSOLV.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\POLYSOLV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00032
type TLIB.LOG
goto error
:L00032
echo BASECOMM.LIB Adding BUILDTC\CUBISOLV.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\CUBISOLV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00033
type TLIB.LOG
goto error
:L00033
echo BASECOMM.LIB Adding BUILDTC\QUADSOLV.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\QUADSOLV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00034
type TLIB.LOG
goto error
:L00034
echo BASECOMM.LIB Adding BUILDTC\QUARSOLV.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\QUARSOLV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00035
type TLIB.LOG
goto error
:L00035
echo BASECOMM.LIB Adding BUILDTC\JSONNODE.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\JSONNODE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00036
type TLIB.LOG
goto error
:L00036
echo BASECOMM.LIB Adding BUILDTC\OBJEMAPP.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\OBJEMAPP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00037
type TLIB.LOG
goto error
:L00037
echo BASECOMM.LIB Adding BUILDTC\STOPWATC.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\STOPWATC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00038
type TLIB.LOG
goto error
:L00038
echo BASECOMM.LIB Adding BUILDTC\ALGEEXPR.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\ALGEEXPR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00039
type TLIB.LOG
goto error
:L00039
echo BASECOMM.LIB Adding BUILDTC\CURVMODE.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\CURVMODE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00040
type TLIB.LOG
goto error
:L00040
echo BASECOMM.LIB Adding BUILDTC\IMAGPROC.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\IMAGPROC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00041
type TLIB.LOG
goto error
:L00041
echo BASECOMM.LIB Adding BUILDTC\POBOSOST.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\POBOSOST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00042
type TLIB.LOG
goto error
:L00042
echo BASECOMM.LIB Adding BUILDTC\FLOAINTE.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\FLOAINTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00043
type TLIB.LOG
goto error
:L00043
echo BASECOMM.LIB Adding BUILDTC\BEZPATTE.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\BEZPATTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00044
type TLIB.LOG
goto error
:L00044
echo BASECOMM.LIB Adding BUILDTC\SOBOTERE.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\SOBOTERE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00045
type TLIB.LOG
goto error
:L00045
echo BASECOMM.LIB Adding BUILDTC\SOLBOUTE.OBJ
tlib BUILD\BASECOMM.LIB /C /E /P64 +BUILDTC\SOLBOUTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L00046
type TLIB.LOG
goto error
:L00046
del BUILD\BASELANG.LIB > NUL
echo BASELANG.LIB Adding BUILDTC\OBJECT.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\OBJECT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01000
type TLIB.LOG
goto error
:L01000
echo BASELANG.LIB Adding BUILDTC\MATH.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\MATH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01001
type TLIB.LOG
goto error
:L01001
echo BASELANG.LIB Adding BUILDTC\INTECONS.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\INTECONS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01002
type TLIB.LOG
goto error
:L01002
echo BASELANG.LIB Adding BUILDTC\STRING.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\STRING.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01003
type TLIB.LOG
goto error
:L01003
echo BASELANG.LIB Adding BUILDTC\SYSTEM.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\SYSTEM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01004
type TLIB.LOG
goto error
:L01004
echo BASELANG.LIB Adding BUILDTC\CHARACTE.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\CHARACTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01005
type TLIB.LOG
goto error
:L01005
echo BASELANG.LIB Adding BUILDTC\FLOAT.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\FLOAT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01006
type TLIB.LOG
goto error
:L01006
echo BASELANG.LIB Adding BUILDTC\DOUBLE.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\DOUBLE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01007
type TLIB.LOG
goto error
:L01007
echo BASELANG.LIB Adding BUILDTC\STRIBUIL.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\STRIBUIL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01008
type TLIB.LOG
goto error
:L01008
echo BASELANG.LIB Adding BUILDTC\PROCBUIL.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\PROCBUIL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01009
type TLIB.LOG
goto error
:L01009
echo BASELANG.LIB Adding BUILDTC\THREAD.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\THREAD.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01010
type TLIB.LOG
goto error
:L01010
echo BASELANG.LIB Adding BUILDTC\FORMATTE.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\FORMATTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01011
type TLIB.LOG
goto error
:L01011
echo BASELANG.LIB Adding BUILDTC\_CFORMAT.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\_CFORMAT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01012
type TLIB.LOG
goto error
:L01012
echo BASELANG.LIB Adding BUILDTC\STRITOKE.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\STRITOKE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01013
type TLIB.LOG
goto error
:L01013
echo BASELANG.LIB Adding BUILDTC\EXECUTOR.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\EXECUTOR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01014
type TLIB.LOG
goto error
:L01014
echo BASELANG.LIB Adding BUILDTC\NODE.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\NODE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01015
type TLIB.LOG
goto error
:L01015
echo BASELANG.LIB Adding BUILDTC\DOCUBUIL.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\DOCUBUIL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01016
type TLIB.LOG
goto error
:L01016
echo BASELANG.LIB Adding BUILDTC\TRANSFOR.OBJ
tlib BUILD\BASELANG.LIB /C /E /P64 +BUILDTC\TRANSFOR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L01017
type TLIB.LOG
goto error
:L01017
del BUILD\BASEIO.LIB > NUL
echo BASEIO.LIB Adding BUILDTC\INPUSTRE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\INPUSTRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02000
type TLIB.LOG
goto error
:L02000
echo BASEIO.LIB Adding BUILDTC\OUTPSTRE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\OUTPSTRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02001
type TLIB.LOG
goto error
:L02001
echo BASEIO.LIB Adding BUILDTC\FILE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02002
type TLIB.LOG
goto error
:L02002
echo BASEIO.LIB Adding BUILDTC\FILINPST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILINPST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02003
type TLIB.LOG
goto error
:L02003
echo BASEIO.LIB Adding BUILDTC\FILOUTST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILOUTST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02004
type TLIB.LOG
goto error
:L02004
echo BASEIO.LIB Adding BUILDTC\RANACCFI.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\RANACCFI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02005
type TLIB.LOG
goto error
:L02005
echo BASEIO.LIB Adding BUILDTC\BYARINST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\BYARINST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02006
type TLIB.LOG
goto error
:L02006
echo BASEIO.LIB Adding BUILDTC\BYAROUST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\BYAROUST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02007
type TLIB.LOG
goto error
:L02007
echo BASEIO.LIB Adding BUILDTC\BUFINPST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\BUFINPST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02008
type TLIB.LOG
goto error
:L02008
echo BASEIO.LIB Adding BUILDTC\BUFOUTST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\BUFOUTST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02009
type TLIB.LOG
goto error
:L02009
echo BASEIO.LIB Adding BUILDTC\PRINSTRE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PRINSTRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02010
type TLIB.LOG
goto error
:L02010
echo BASEIO.LIB Adding BUILDTC\BUFFREAD.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\BUFFREAD.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02011
type TLIB.LOG
goto error
:L02011
echo BASEIO.LIB Adding BUILDTC\PRINWRIT.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PRINWRIT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02012
type TLIB.LOG
goto error
:L02012
echo BASEIO.LIB Adding BUILDTC\READER.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\READER.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02013
type TLIB.LOG
goto error
:L02013
echo BASEIO.LIB Adding BUILDTC\INPSTRRE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\INPSTRRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02014
type TLIB.LOG
goto error
:L02014
echo BASEIO.LIB Adding BUILDTC\FILEREAD.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILEREAD.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02015
type TLIB.LOG
goto error
:L02015
echo BASEIO.LIB Adding BUILDTC\STRETOKE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\STRETOKE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02016
type TLIB.LOG
goto error
:L02016
echo BASEIO.LIB Adding BUILDTC\FILES.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILES.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02017
type TLIB.LOG
goto error
:L02017
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\PATH.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PATH.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\FILECHAN.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILECHAN.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02018
type TLIB.LOG
goto error
:L02018
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\FILECHAN.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILECHAN.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\PERSELEM.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PERSELEM.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02019
type TLIB.LOG
goto error
:L02019
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\PERSELEM.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PERSELEM.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\FILELOCA.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILELOCA.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02020
type TLIB.LOG
goto error
:L02020
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\FILELOCA.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILELOCA.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\FILUNCWR.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILUNCWR.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02021
type TLIB.LOG
goto error
:L02021
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\FILUNCWR.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\FILUNCWR.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\PIPINPST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PIPINPST.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02022
type TLIB.LOG
goto error
:L02022
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\PIPINPST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PIPINPST.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\PIPOUTST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PIPOUTST.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02023
type TLIB.LOG
goto error
:L02023
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\PIPOUTST.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PIPOUTST.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\MAT2X2PR.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\MAT2X2PR.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02024
type TLIB.LOG
goto error
:L02024
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\MAT2X2PR.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\MAT2X2PR.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\VEC3DPRI.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\VEC3DPRI.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02025
type TLIB.LOG
goto error
:L02025
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\VEC3DPRI.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\VEC3DPRI.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\DIALPERS.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\DIALPERS.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02026
type TLIB.LOG
goto error
:L02026
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\DIALPERS.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\DIALPERS.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\ENVIPERS.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\ENVIPERS.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02027
type TLIB.LOG
goto error
:L02027
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\ENVIPERS.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\ENVIPERS.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\WRITEOBJ.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\WRITEOBJ.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02028
type TLIB.LOG
goto error
:L02028
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\WRITEOBJ.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\WRITEOBJ.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\WRITEGTS.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\WRITEGTS.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02029
type TLIB.LOG
goto error
:L02029
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\WRITEGTS.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\WRITEGTS.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\WRITEVTK.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\WRITEVTK.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02030
type TLIB.LOG
goto error
:L02030
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\WRITEVTK.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\WRITEVTK.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\READEOBJ.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\READEOBJ.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02031
type TLIB.LOG
goto error
:L02031
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\READEOBJ.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\READEOBJ.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\READEPLY.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\READEPLY.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02032
type TLIB.LOG
goto error
:L02032
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\READEPLY.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\READEPLY.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\REAPLYRE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\REAPLYRE.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02033
type TLIB.LOG
goto error
:L02033
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\REAPLYRE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\REAPLYRE.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\REAMITSC.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\REAMITSC.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02034
type TLIB.LOG
goto error
:L02034
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\REAMITSC.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\REAMITSC.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\IMAGPERS.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\IMAGPERS.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02035
type TLIB.LOG
goto error
:L02035
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\IMAGPERS.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\IMAGPERS.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\IMAGPRGB.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\IMAGPRGB.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02036
type TLIB.LOG
goto error
:L02036
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\IMAGPRGB.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\IMAGPRGB.OBJ > TLIB.LOG
=======
echo BASEIO.LIB Adding BUILDTC\PARCURPE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PARCURPE.OBJ > TLIB.LOG
>>>>>>> Stashed changes
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02037
type TLIB.LOG
goto error
:L02037
<<<<<<< Updated upstream
echo BASEIO.LIB Adding BUILDTC\PARCURPE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PARCURPE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02038
type TLIB.LOG
goto error
:L02038
echo BASEIO.LIB Adding BUILDTC\PABICUPP.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PABICUPP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02039
type TLIB.LOG
goto error
:L02039
echo BASEIO.LIB Adding BUILDTC\RGCOPAPE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\RGCOPAPE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02040
type TLIB.LOG
goto error
:L02040
echo BASEIO.LIB Adding BUILDTC\READALTI.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\READALTI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02041
type TLIB.LOG
goto error
:L02041
echo BASEIO.LIB Adding BUILDTC\REMIQUGR.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\REMIQUGR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02042
type TLIB.LOG
goto error
:L02042
echo BASEIO.LIB Adding BUILDTC\REMITRGR.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\REMITRGR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02043
type TLIB.LOG
goto error
:L02043
=======
echo BASEIO.LIB Adding BUILDTC\PABICUPP.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\PABICUPP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02038
type TLIB.LOG
goto error
:L02038
echo BASEIO.LIB Adding BUILDTC\RGCOPAPE.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\RGCOPAPE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02039
type TLIB.LOG
goto error
:L02039
echo BASEIO.LIB Adding BUILDTC\READALTI.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\READALTI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02040
type TLIB.LOG
goto error
:L02040
echo BASEIO.LIB Adding BUILDTC\REMIQUGR.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\REMIQUGR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02041
type TLIB.LOG
goto error
:L02041
echo BASEIO.LIB Adding BUILDTC\REMITRGR.OBJ
tlib BUILD\BASEIO.LIB /C /E /P64 +BUILDTC\REMITRGR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L02042
type TLIB.LOG
goto error
:L02042
>>>>>>> Stashed changes
del BUILD\BASEGUI.LIB > NUL
echo BASEGUI.LIB Adding BUILDTC\CONTSPEC.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CONTSPEC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03000
type TLIB.LOG
goto error
:L03000
echo BASEGUI.LIB Adding BUILDTC\GENEEDIT.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\GENEEDIT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03001
type TLIB.LOG
goto error
:L03001
echo BASEGUI.LIB Adding BUILDTC\KEYEVENT.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\KEYEVENT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03002
type TLIB.LOG
goto error
:L03002
echo BASEGUI.LIB Adding BUILDTC\MOUSEVEN.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\MOUSEVEN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03003
type TLIB.LOG
goto error
:L03003
echo BASEGUI.LIB Adding BUILDTC\LIGIOMBI.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\LIGIOMBI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03004
type TLIB.LOG
goto error
:L03004
echo BASEGUI.LIB Adding BUILDTC\INFPLAGI.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\INFPLAGI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03005
type TLIB.LOG
goto error
:L03005
echo BASEGUI.LIB Adding BUILDTC\RAYGIZMO.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\RAYGIZMO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03006
type TLIB.LOG
goto error
:L03006
echo BASEGUI.LIB Adding BUILDTC\RAGIINTE.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\RAGIINTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03007
type TLIB.LOG
goto error
:L03007
echo BASEGUI.LIB Adding BUILDTC\TANINTEV.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\TANINTEV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03008
type TLIB.LOG
goto error
:L03008
echo BASEGUI.LIB Adding BUILDTC\TIE2IPGM.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\TIE2IPGM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03009
type TLIB.LOG
goto error
:L03009
echo BASEGUI.LIB Adding BUILDTC\TAIE2RGM.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\TAIE2RGM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03010
type TLIB.LOG
goto error
:L03010
echo BASEGUI.LIB Adding BUILDTC\RENCONCO.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\RENCONCO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03011
type TLIB.LOG
goto error
:L03011
echo BASEGUI.LIB Adding BUILDTC\PROMONCO.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\PROMONCO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03012
type TLIB.LOG
goto error
:L03012
echo BASEGUI.LIB Adding BUILDTC\PRMOCOLF.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\PRMOCOLF.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03013
type TLIB.LOG
goto error
:L03013
echo BASEGUI.LIB Adding BUILDTC\PRMOINRA.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\PRMOINRA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03014
type TLIB.LOG
goto error
:L03014
echo BASEGUI.LIB Adding BUILDTC\PAPRMOPR.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\PAPRMOPR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03015
type TLIB.LOG
goto error
:L03015
echo BASEGUI.LIB Adding BUILDTC\PAPRMOC1.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\PAPRMOC1.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03016
type TLIB.LOG
goto error
:L03016
echo BASEGUI.LIB Adding BUILDTC\CAMCONAQ.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CAMCONAQ.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03017
type TLIB.LOG
goto error
:L03017
echo BASEGUI.LIB Adding BUILDTC\CAMCONOR.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CAMCONOR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03018
type TLIB.LOG
goto error
:L03018
echo BASEGUI.LIB Adding BUILDTC\CAMCONBL.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CAMCONBL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03019
type TLIB.LOG
goto error
:L03019
echo BASEGUI.LIB Adding BUILDTC\CACOGOEA.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CACOGOEA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03020
type TLIB.LOG
goto error
:L03020
echo BASEGUI.LIB Adding BUILDTC\DIAFILFI.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\DIAFILFI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03021
type TLIB.LOG
goto error
:L03021
echo BASEGUI.LIB Adding BUILDTC\DIATRENO.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\DIATRENO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03022
type TLIB.LOG
goto error
:L03022
echo BASEGUI.LIB Adding BUILDTC\DIALSESS.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\DIALSESS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03023
type TLIB.LOG
goto error
:L03023
echo BASEGUI.LIB Adding BUILDTC\VIEWPORT.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\VIEWPORT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03024
type TLIB.LOG
goto error
:L03024
echo BASEGUI.LIB Adding BUILDTC\VIEELESC.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\VIEELESC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03025
type TLIB.LOG
goto error
:L03025
echo BASEGUI.LIB Adding BUILDTC\VIEWPSET.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\VIEWPSET.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03026
type TLIB.LOG
goto error
:L03026
echo BASEGUI.LIB Adding BUILDTC\VISEINTE.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\VISEINTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03027
type TLIB.LOG
goto error
:L03027
echo BASEGUI.LIB Adding BUILDTC\VIEINTTE.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\VIEINTTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03028
type TLIB.LOG
goto error
:L03028
echo BASEGUI.LIB Adding BUILDTC\GIZSOLTE.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\GIZSOLTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03029
type TLIB.LOG
goto error
:L03029
echo BASEGUI.LIB Adding BUILDTC\GIVEARBU.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\GIVEARBU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03030
type TLIB.LOG
goto error
:L03030
echo BASEGUI.LIB Adding BUILDTC\INPUGIZM.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\INPUGIZM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03031
type TLIB.LOG
goto error
:L03031
echo BASEGUI.LIB Adding BUILDTC\INGIVACR.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\INGIVACR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03032
type TLIB.LOG
goto error
:L03032
echo BASEGUI.LIB Adding BUILDTC\REFFRAGI.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\REFFRAGI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03033
type TLIB.LOG
goto error
:L03033
echo BASEGUI.LIB Adding BUILDTC\TRANGIZM.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\TRANGIZM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03034
type TLIB.LOG
goto error
:L03034
echo BASEGUI.LIB Adding BUILDTC\TRGIINTE.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\TRGIINTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03035
type TLIB.LOG
goto error
:L03035
echo BASEGUI.LIB Adding BUILDTC\ROTAGIZM.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\ROTAGIZM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03036
type TLIB.LOG
goto error
:L03036
echo BASEGUI.LIB Adding BUILDTC\ROGIINTE.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\ROGIINTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03037
type TLIB.LOG
goto error
:L03037
echo BASEGUI.LIB Adding BUILDTC\CACOGIZM.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CACOGIZM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03038
type TLIB.LOG
goto error
:L03038
echo BASEGUI.LIB Adding BUILDTC\CACOGIAN.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CACOGIAN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03039
type TLIB.LOG
goto error
:L03039
echo BASEGUI.LIB Adding BUILDTC\CCGIINTE.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CCGIINTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03040
type TLIB.LOG
goto error
:L03040
echo BASEGUI.LIB Adding BUILDTC\SCALGIZM.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\SCALGIZM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03041
type TLIB.LOG
goto error
:L03041
echo BASEGUI.LIB Adding BUILDTC\SCGIINTE.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\SCGIINTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03042
type TLIB.LOG
goto error
:L03042
echo BASEGUI.LIB Adding BUILDTC\PRESELEM.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\PRESELEM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03043
type TLIB.LOG
goto error
:L03043
echo BASEGUI.LIB Adding BUILDTC\CAMECONT.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CAMECONT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03044
type TLIB.LOG
goto error
:L03044
echo BASEGUI.LIB Adding BUILDTC\COMMLIST.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\COMMLIST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03045
type TLIB.LOG
goto error
:L03045
echo BASEGUI.LIB Adding BUILDTC\CONTROLL.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\CONTROLL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03046
type TLIB.LOG
goto error
:L03046
echo BASEGUI.LIB Adding BUILDTC\GIZMO.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\GIZMO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03047
type TLIB.LOG
goto error
:L03047
echo BASEGUI.LIB Adding BUILDTC\PROGMONI.OBJ
tlib BUILD\BASEGUI.LIB /C /E /P64 +BUILDTC\PROGMONI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L03048
type TLIB.LOG
goto error
:L03048
del BUILD\BASEWIDG.LIB > NUL
echo BASEWIDG.LIB Adding BUILDTC\FRAMEBUF.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\FRAMEBUF.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04000
type TLIB.LOG
goto error
:L04000
echo BASEWIDG.LIB Adding BUILDTC\FBTHEME.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\FBTHEME.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04001
type TLIB.LOG
goto error
:L04001
echo BASEWIDG.LIB Adding BUILDTC\FBPAINT.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\FBPAINT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04002
type TLIB.LOG
goto error
:L04002
echo BASEWIDG.LIB Adding BUILDTC\FBSNAP.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\FBSNAP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04003
type TLIB.LOG
goto error
:L04003
echo BASEWIDG.LIB Adding BUILDTC\FBMENBAR.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\FBMENBAR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04004
type TLIB.LOG
goto error
:L04004
echo BASEWIDG.LIB Adding BUILDTC\FBMENRD.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\FBMENRD.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04005
type TLIB.LOG
goto error
:L04005
echo BASEWIDG.LIB Adding BUILDTC\WIDGET.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDGET.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04006
type TLIB.LOG
goto error
:L04006
echo BASEWIDG.LIB Adding BUILDTC\WIDBUTGR.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDBUTGR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04007
type TLIB.LOG
goto error
:L04007
echo BASEWIDG.LIB Adding BUILDTC\WIDGCOMM.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDGCOMM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04008
type TLIB.LOG
goto error
:L04008
echo BASEWIDG.LIB Adding BUILDTC\WIDGDIAL.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDGDIAL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04009
type TLIB.LOG
goto error
:L04009
echo BASEWIDG.LIB Adding BUILDTC\WIDDIAEL.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDDIAEL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04010
type TLIB.LOG
goto error
:L04010
echo BASEWIDG.LIB Adding BUILDTC\WIDGMENU.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDGMENU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04011
type TLIB.LOG
goto error
:L04011
echo BASEWIDG.LIB Adding BUILDTC\WIDMENEL.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDMENEL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04012
type TLIB.LOG
goto error
:L04012
echo BASEWIDG.LIB Adding BUILDTC\WIDMENIT.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDMENIT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04013
type TLIB.LOG
goto error
:L04013
echo BASEWIDG.LIB Adding BUILDTC\WIDGELEM.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDGELEM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04014
type TLIB.LOG
goto error
:L04014
echo BASEWIDG.LIB Adding BUILDTC\WIDGVARI.OBJ
tlib BUILD\BASEWIDG.LIB /C /E /P64 +BUILDTC\WIDGVARI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L04015
type TLIB.LOG
goto error
:L04015
del BUILD\BASEMEDI.LIB > NUL
echo BASEMEDI.LIB Adding BUILDTC\TEXTUTIL.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\TEXTUTIL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05000
type TLIB.LOG
goto error
:L05000
echo BASEMEDI.LIB Adding BUILDTC\CORGIMHU.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\CORGIMHU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05001
type TLIB.LOG
goto error
:L05001
echo BASEMEDI.LIB Adding BUILDTC\IMAGTEXT.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\IMAGTEXT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05002
type TLIB.LOG
goto error
:L05002
echo BASEMEDI.LIB Adding BUILDTC\SOTECOMA.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\SOTECOMA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05003
type TLIB.LOG
goto error
:L05003
echo BASEMEDI.LIB Adding BUILDTC\BUMTEXFI.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\BUMTEXFI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05004
type TLIB.LOG
goto error
:L05004
echo BASEMEDI.LIB Adding BUILDTC\COLTEXFI.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\COLTEXFI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05005
type TLIB.LOG
goto error
:L05005
echo BASEMEDI.LIB Adding BUILDTC\PROCNOIS.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\PROCNOIS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05006
type TLIB.LOG
goto error
:L05006
echo BASEMEDI.LIB Adding BUILDTC\RGBPIXEL.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGBPIXEL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05007
type TLIB.LOG
goto error
:L05007
echo BASEMEDI.LIB Adding BUILDTC\RGBAPIXE.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGBAPIXE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05008
type TLIB.LOG
goto error
:L05008
echo BASEMEDI.LIB Adding BUILDTC\SHAPDESC.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\SHAPDESC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05009
type TLIB.LOG
goto error
:L05009
echo BASEMEDI.LIB Adding BUILDTC\RGBCOLP1.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGBCOLP1.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05010
type TLIB.LOG
goto error
:L05010
echo BASEMEDI.LIB Adding BUILDTC\RGBCOLPA.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGBCOLPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05011
type TLIB.LOG
goto error
:L05011
echo BASEMEDI.LIB Adding BUILDTC\RGPRCOPA.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGPRCOPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05012
type TLIB.LOG
goto error
:L05012
echo BASEMEDI.LIB Adding BUILDTC\GRASCAPA.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\GRASCAPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05013
type TLIB.LOG
goto error
:L05013
echo BASEMEDI.LIB Adding BUILDTC\IMAGE.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\IMAGE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05014
type TLIB.LOG
goto error
:L05014
echo BASEMEDI.LIB Adding BUILDTC\RGBIMAU1.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGBIMAU1.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05015
type TLIB.LOG
goto error
:L05015
echo BASEMEDI.LIB Adding BUILDTC\RGBIMFLU.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGBIMFLU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05016
type TLIB.LOG
goto error
:L05016
echo BASEMEDI.LIB Adding BUILDTC\RGBIMAUN.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGBIMAUN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05017
type TLIB.LOG
goto error
:L05017
echo BASEMEDI.LIB Adding BUILDTC\RGIMHDUN.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGIMHDUN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05018
type TLIB.LOG
goto error
:L05018
echo BASEMEDI.LIB Adding BUILDTC\INCOIMUN.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\INCOIMUN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05019
type TLIB.LOG
goto error
:L05019
echo BASEMEDI.LIB Adding BUILDTC\INCOIMHU.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\INCOIMHU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05020
type TLIB.LOG
goto error
:L05020
echo BASEMEDI.LIB Adding BUILDTC\RGBIMACO.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\RGBIMACO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05021
type TLIB.LOG
goto error
:L05021
echo BASEMEDI.LIB Adding BUILDTC\ZBUFFER.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\ZBUFFER.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05022
type TLIB.LOG
goto error
:L05022
echo BASEMEDI.LIB Adding BUILDTC\NORMAMAP.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\NORMAMAP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05023
type TLIB.LOG
goto error
:L05023
echo BASEMEDI.LIB Adding BUILDTC\CAL2DBUF.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\CAL2DBUF.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05024
type TLIB.LOG
goto error
:L05024
echo BASEMEDI.LIB Adding BUILDTC\CAL3DBUF.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\CAL3DBUF.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05025
type TLIB.LOG
goto error
:L05025
echo BASEMEDI.LIB Adding BUILDTC\PRCOSHDE.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\PRCOSHDE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05026
type TLIB.LOG
goto error
:L05026
echo BASEMEDI.LIB Adding BUILDTC\FOUSHADE.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\FOUSHADE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05027
type TLIB.LOG
goto error
:L05027
echo BASEMEDI.LIB Adding BUILDTC\GEOMMETA.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\GEOMMETA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05028
type TLIB.LOG
goto error
:L05028
echo BASEMEDI.LIB Adding BUILDTC\MEDIENTI.OBJ
tlib BUILD\BASEMEDI.LIB /C /E /P64 +BUILDTC\MEDIENTI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L05029
type TLIB.LOG
goto error
:L05029
del BUILD\BASEREND.LIB > NUL
echo BASEREND.LIB Adding BUILDTC\TRACWORK.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\TRACWORK.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06000
type TLIB.LOG
goto error
:L06000
echo BASEREND.LIB Adding BUILDTC\SPHPOLCA.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\SPHPOLCA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06001
type TLIB.LOG
goto error
:L06001
echo BASEREND.LIB Adding BUILDTC\FRGI2DDR.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\FRGI2DDR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06002
type TLIB.LOG
goto error
:L06002
echo BASEREND.LIB Adding BUILDTC\GIZ2DDRL.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\GIZ2DDRL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06003
type TLIB.LOG
goto error
:L06003
echo BASEREND.LIB Adding BUILDTC\GIZ2DPRO.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\GIZ2DPRO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06004
type TLIB.LOG
goto error
:L06004
echo BASEREND.LIB Adding BUILDTC\INGI2DPA.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\INGI2DPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06005
type TLIB.LOG
goto error
:L06005
echo BASEREND.LIB Adding BUILDTC\ROGI2DPA.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\ROGI2DPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06006
type TLIB.LOG
goto error
:L06006
echo BASEREND.LIB Adding BUILDTC\CCGI2DPA.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\CCGI2DPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06007
type TLIB.LOG
goto error
:L06007
echo BASEREND.LIB Adding BUILDTC\SCGI2DPA.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\SCGI2DPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06008
type TLIB.LOG
goto error
:L06008
echo BASEREND.LIB Adding BUILDTC\TRGI2DPA.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\TRGI2DPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06009
type TLIB.LOG
goto error
:L06009
echo BASEREND.LIB Adding BUILDTC\DEPBUFEN.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\DEPBUFEN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06010
type TLIB.LOG
goto error
:L06010
echo BASEREND.LIB Adding BUILDTC\PARARAYT.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\PARARAYT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06011
type TLIB.LOG
goto error
:L06011
echo BASEREND.LIB Adding BUILDTC\RASTILAR.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\RASTILAR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06012
type TLIB.LOG
goto error
:L06012
echo BASEREND.LIB Adding BUILDTC\RASTILGE.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\RASTILGE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06013
type TLIB.LOG
goto error
:L06013
echo BASEREND.LIB Adding BUILDTC\SIMPRAYT.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\SIMPRAYT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06014
type TLIB.LOG
goto error
:L06014
echo BASEREND.LIB Adding BUILDTC\AUTSTEGE.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\AUTSTEGE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06015
type TLIB.LOG
goto error
:L06015
echo BASEREND.LIB Adding BUILDTC\HIDLINRE.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\HIDLINRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06016
type TLIB.LOG
goto error
:L06016
echo BASEREND.LIB Adding BUILDTC\HIDSURRE.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\HIDSURRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06017
type TLIB.LOG
goto error
:L06017
echo BASEREND.LIB Adding BUILDTC\COLRCUBE.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\COLRCUBE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06018
type TLIB.LOG
goto error
:L06018
echo BASEREND.LIB Adding BUILDTC\DITHERIN.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\DITHERIN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06019
type TLIB.LOG
goto error
:L06019
echo BASEREND.LIB Adding BUILDTC\RASTER2D.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\RASTER2D.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06020
type TLIB.LOG
goto error
:L06020
echo BASEREND.LIB Adding BUILDTC\POLBOXCL.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\POLBOXCL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06021
type TLIB.LOG
goto error
:L06021
echo BASEREND.LIB Adding BUILDTC\POLRASCO.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\POLRASCO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06022
type TLIB.LOG
goto error
:L06022
echo BASEREND.LIB Adding BUILDTC\POLSCACO.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\POLSCACO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06023
type TLIB.LOG
goto error
:L06023
echo BASEREND.LIB Adding BUILDTC\WIREREND.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\WIREREND.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06024
type TLIB.LOG
goto error
:L06024
echo BASEREND.LIB Adding BUILDTC\POBOSODE.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\POBOSODE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06025
type TLIB.LOG
goto error
:L06025
echo BASEREND.LIB Adding BUILDTC\CPTESACO.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\CPTESACO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06026
type TLIB.LOG
goto error
:L06026
echo BASEREND.LIB Adding BUILDTC\LIGHSHAD.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\LIGHSHAD.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06027
type TLIB.LOG
goto error
:L06027
echo BASEREND.LIB Adding BUILDTC\CONSSHAD.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\CONSSHAD.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06028
type TLIB.LOG
goto error
:L06028
echo BASEREND.LIB Adding BUILDTC\CONTEXSH.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\CONTEXSH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06029
type TLIB.LOG
goto error
:L06029
echo BASEREND.LIB Adding BUILDTC\COOTORSH.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\COOTORSH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06030
type TLIB.LOG
goto error
:L06030
echo BASEREND.LIB Adding BUILDTC\SHADSELE.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\SHADSELE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06031
type TLIB.LOG
goto error
:L06031
echo BASEREND.LIB Adding BUILDTC\SNELREFR.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\SNELREFR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06032
type TLIB.LOG
goto error
:L06032
echo BASEREND.LIB Adding BUILDTC\SHADTRAN.OBJ
tlib BUILD\BASEREND.LIB /C /E /P64 +BUILDTC\SHADTRAN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L06033
type TLIB.LOG
goto error
:L06033
del BUILD\BASEENVS.LIB > NUL
echo BASEENVS.LIB Adding BUILDTC\CAMERA.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CAMERA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07000
type TLIB.LOG
goto error
:L07000
echo BASEENVS.LIB Adding BUILDTC\SIMPBACK.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\SIMPBACK.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07001
type TLIB.LOG
goto error
:L07001
echo BASEENVS.LIB Adding BUILDTC\LIGHT.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\LIGHT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07002
type TLIB.LOG
goto error
:L07002
echo BASEENVS.LIB Adding BUILDTC\AMBILIGH.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\AMBILIGH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07003
type TLIB.LOG
goto error
:L07003
echo BASEENVS.LIB Adding BUILDTC\DIRELIGH.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\DIRELIGH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07004
type TLIB.LOG
goto error
:L07004
echo BASEENVS.LIB Adding BUILDTC\POINLIGH.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\POINLIGH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07005
type TLIB.LOG
goto error
:L07005
echo BASEENVS.LIB Adding BUILDTC\SPOTLIGH.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\SPOTLIGH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07006
type TLIB.LOG
goto error
:L07006
echo BASEENVS.LIB Adding BUILDTC\SIMPSCEN.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\SIMPSCEN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07007
type TLIB.LOG
goto error
:L07007
echo BASEENVS.LIB Adding BUILDTC\SIMSCESN.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\SIMSCESN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07008
type TLIB.LOG
goto error
:L07008
echo BASEENVS.LIB Adding BUILDTC\SIMBODGR.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\SIMBODGR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07009
type TLIB.LOG
goto error
:L07009
echo BASEENVS.LIB Adding BUILDTC\SIMPBODY.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\SIMPBODY.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07010
type TLIB.LOG
goto error
:L07010
echo BASEENVS.LIB Adding BUILDTC\CUBEBACK.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CUBEBACK.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07011
type TLIB.LOG
goto error
:L07011
echo BASEENVS.LIB Adding BUILDTC\FIXEBACK.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\FIXEBACK.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07012
type TLIB.LOG
goto error
:L07012
echo BASEENVS.LIB Adding BUILDTC\BACKGROU.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\BACKGROU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07013
type TLIB.LOG
goto error
:L07013
echo BASEENVS.LIB Adding BUILDTC\AFFIPLAC.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\AFFIPLAC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07014
type TLIB.LOG
goto error
:L07014
echo BASEENVS.LIB Adding BUILDTC\AFFTOLMA.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\AFFTOLMA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07015
type TLIB.LOG
goto error
:L07015
echo BASEENVS.LIB Adding BUILDTC\INRACRBU.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\INRACRBU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07016
type TLIB.LOG
goto error
:L07016
echo BASEENVS.LIB Adding BUILDTC\SCENSOLI.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\SCENSOLI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07017
type TLIB.LOG
goto error
:L07017
echo BASEENVS.LIB Adding BUILDTC\CSGBODY.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGBODY.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07018
type TLIB.LOG
goto error
:L07018
echo BASEENVS.LIB Adding BUILDTC\CSGBODOP.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGBODOP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07019
type TLIB.LOG
goto error
:L07019
echo BASEENVS.LIB Adding BUILDTC\CSCRMEFI.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSCRMEFI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07020
type TLIB.LOG
goto error
:L07020
echo BASEENVS.LIB Adding BUILDTC\CSGDYADI.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGDYADI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07021
type TLIB.LOG
goto error
:L07021
echo BASEENVS.LIB Adding BUILDTC\CSGDYASO.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGDYASO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07022
type TLIB.LOG
goto error
:L07022
echo BASEENVS.LIB Adding BUILDTC\CSGDYATR.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGDYATR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07023
type TLIB.LOG
goto error
:L07023
echo BASEENVS.LIB Adding BUILDTC\CSGEXAAR.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGEXAAR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07024
type TLIB.LOG
goto error
:L07024
echo BASEENVS.LIB Adding BUILDTC\CSGEXAPL.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGEXAPL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07025
type TLIB.LOG
goto error
:L07025
echo BASEENVS.LIB Adding BUILDTC\CSGEXAQU.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGEXAQU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07026
type TLIB.LOG
goto error
:L07026
echo BASEENVS.LIB Adding BUILDTC\CSGEXATR.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGEXATR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07027
type TLIB.LOG
goto error
:L07027
echo BASEENVS.LIB Adding BUILDTC\CSGEXPRE.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGEXPRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07028
type TLIB.LOG
goto error
:L07028
echo BASEENVS.LIB Adding BUILDTC\CSGEXPEQ.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGEXPEQ.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07029
type TLIB.LOG
goto error
:L07029
echo BASEENVS.LIB Adding BUILDTC\CSGOPEVI.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGOPEVI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07030
type TLIB.LOG
goto error
:L07030
echo BASEENVS.LIB Adding BUILDTC\CSGPLAEX.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGPLAEX.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07031
type TLIB.LOG
goto error
:L07031
echo BASEENVS.LIB Adding BUILDTC\CSGPOIAT.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGPOIAT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07032
type TLIB.LOG
goto error
:L07032
echo BASEENVS.LIB Adding BUILDTC\CSGPOICA.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGPOICA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07033
type TLIB.LOG
goto error
:L07033
echo BASEENVS.LIB Adding BUILDTC\CSGPOICL.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGPOICL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07034
type TLIB.LOG
goto error
:L07034
echo BASEENVS.LIB Adding BUILDTC\CSGPOIEV.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGPOIEV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07035
type TLIB.LOG
goto error
:L07035
echo BASEENVS.LIB Adding BUILDTC\CSGPOIPR.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGPOIPR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07036
type TLIB.LOG
goto error
:L07036
echo BASEENVS.LIB Adding BUILDTC\CSGPOIWI.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGPOIWI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07037
type TLIB.LOG
goto error
:L07037
echo BASEENVS.LIB Adding BUILDTC\CSGPOIWO.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGPOIWO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07038
type TLIB.LOG
goto error
:L07038
echo BASEENVS.LIB Adding BUILDTC\CSGRAYCL.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGRAYCL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07039
type TLIB.LOG
goto error
:L07039
echo BASEENVS.LIB Adding BUILDTC\CSRAEVBA.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSRAEVBA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07040
type TLIB.LOG
goto error
:L07040
echo BASEENVS.LIB Adding BUILDTC\CSRAEVCU.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSRAEVCU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07041
type TLIB.LOG
goto error
:L07041
echo BASEENVS.LIB Adding BUILDTC\CSRAEVGR.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSRAEVGR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07042
type TLIB.LOG
goto error
:L07042
echo BASEENVS.LIB Adding BUILDTC\CSRAEVQU.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSRAEVQU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07043
type TLIB.LOG
goto error
:L07043
echo BASEENVS.LIB Adding BUILDTC\CSRAEVRE.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSRAEVRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07044
type TLIB.LOG
goto error
:L07044
echo BASEENVS.LIB Adding BUILDTC\CSGRAYLE.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGRAYLE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07045
type TLIB.LOG
goto error
:L07045
echo BASEENVS.LIB Adding BUILDTC\CSRALEBA.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSRALEBA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07046
type TLIB.LOG
goto error
:L07046
echo BASEENVS.LIB Adding BUILDTC\CSRALEQU.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSRALEQU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07047
type TLIB.LOG
goto error
:L07047
echo BASEENVS.LIB Adding BUILDTC\CSGRAYPL.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGRAYPL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07048
type TLIB.LOG
goto error
:L07048
echo BASEENVS.LIB Adding BUILDTC\CSRASUEV.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSRASUEV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07049
type TLIB.LOG
goto error
:L07049
echo BASEENVS.LIB Adding BUILDTC\CSGRAYWO.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGRAYWO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07050
type TLIB.LOG
goto error
:L07050
echo BASEENVS.LIB Adding BUILDTC\CSRORACL.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSRORACL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07051
type TLIB.LOG
goto error
:L07051
echo BASEENVS.LIB Adding BUILDTC\CSGSOLBO.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGSOLBO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07052
type TLIB.LOG
goto error
:L07052
echo BASEENVS.LIB Adding BUILDTC\CSGSOLEQ.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGSOLEQ.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07053
type TLIB.LOG
goto error
:L07053
echo BASEENVS.LIB Adding BUILDTC\CSGTREE.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGTREE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07054
type TLIB.LOG
goto error
:L07054
echo BASEENVS.LIB Adding BUILDTC\CSGVERST.OBJ
tlib BUILD\BASEENVS.LIB /C /E /P64 +BUILDTC\CSGVERST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L07055
type TLIB.LOG
goto error
:L07055
del BUILD\BASEENVM.LIB > NUL
echo BASEENVM.LIB Adding BUILDTC\SIMPMATE.OBJ
tlib BUILD\BASEENVM.LIB /C /E /P64 +BUILDTC\SIMPMATE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L08000
type TLIB.LOG
goto error
:L08000
echo BASEENVM.LIB Adding BUILDTC\MICFACMA.OBJ
tlib BUILD\BASEENVM.LIB /C /E /P64 +BUILDTC\MICFACMA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L08001
type TLIB.LOG
goto error
:L08001
echo BASEENVM.LIB Adding BUILDTC\SHADTYPE.OBJ
tlib BUILD\BASEENVM.LIB /C /E /P64 +BUILDTC\SHADTYPE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L08002
type TLIB.LOG
goto error
:L08002
echo BASEENVM.LIB Adding BUILDTC\RENDCONF.OBJ
tlib BUILD\BASEENVM.LIB /C /E /P64 +BUILDTC\RENDCONF.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L08003
type TLIB.LOG
goto error
:L08003
echo BASEENVM.LIB Adding BUILDTC\PHONLOBE.OBJ
tlib BUILD\BASEENVM.LIB /C /E /P64 +BUILDTC\PHONLOBE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L08004
type TLIB.LOG
goto error
:L08004
echo BASEENVM.LIB Adding BUILDTC\PHONMATE.OBJ
tlib BUILD\BASEENVM.LIB /C /E /P64 +BUILDTC\PHONMATE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L08005
type TLIB.LOG
goto error
:L08005
echo BASEENVM.LIB Adding BUILDTC\SCATFRAM.OBJ
tlib BUILD\BASEENVM.LIB /C /E /P64 +BUILDTC\SCATFRAM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L08006
type TLIB.LOG
goto error
:L08006
echo BASEENVM.LIB Adding BUILDTC\TEXTURE.OBJ
tlib BUILD\BASEENVM.LIB /C /E /P64 +BUILDTC\TEXTURE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L08007
type TLIB.LOG
goto error
:L08007
del BUILD\BASEENG1.LIB > NUL
echo BASEENG1.LIB Adding BUILDTC\RAY.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAY.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09000
type TLIB.LOG
goto error
:L09000
echo BASEENG1.LIB Adding BUILDTC\RAYHIT.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAYHIT.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09001
type TLIB.LOG
goto error
:L09001
echo BASEENG1.LIB Adding BUILDTC\PLANFACE.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\PLANFACE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09002
type TLIB.LOG
goto error
:L09002
echo BASEENG1.LIB Adding BUILDTC\TRIANGLE.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\TRIANGLE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09003
type TLIB.LOG
goto error
:L09003
echo BASEENG1.LIB Adding BUILDTC\VERTEX.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\VERTEX.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09004
type TLIB.LOG
goto error
:L09004
echo BASEENG1.LIB Adding BUILDTC\VERTEX2D.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\VERTEX2D.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09005
type TLIB.LOG
goto error
:L09005
echo BASEENG1.LIB Adding BUILDTC\CURVE.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\CURVE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09006
type TLIB.LOG
goto error
:L09006
echo BASEENG1.LIB Adding BUILDTC\PARACURV.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\PARACURV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09007
type TLIB.LOG
goto error
:L09007
echo BASEENG1.LIB Adding BUILDTC\GEOMETRY.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\GEOMETRY.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09008
type TLIB.LOG
goto error
:L09008
echo BASEENG1.LIB Adding BUILDTC\SURFACE.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\SURFACE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09009
type TLIB.LOG
goto error
:L09009
echo BASEENG1.LIB Adding BUILDTC\HALFSPAC.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\HALFSPAC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09010
type TLIB.LOG
goto error
:L09010
echo BASEENG1.LIB Adding BUILDTC\INFIPLAN.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\INFIPLAN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09011
type TLIB.LOG
goto error
:L09011
echo BASEENG1.LIB Adding BUILDTC\FUNEXPSU.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\FUNEXPSU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09012
type TLIB.LOG
goto error
:L09012
echo BASEENG1.LIB Adding BUILDTC\MD2MESH.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\MD2MESH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09013
type TLIB.LOG
goto error
:L09013
echo BASEENG1.LIB Adding BUILDTC\PABICUPA.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\PABICUPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09014
type TLIB.LOG
goto error
:L09014
echo BASEENG1.LIB Adding BUILDTC\_PABICPI.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\_PABICPI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09015
type TLIB.LOG
goto error
:L09015
echo BASEENG1.LIB Adding BUILDTC\TRISTRME.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\TRISTRME.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09016
type TLIB.LOG
goto error
:L09016
echo BASEENG1.LIB Adding BUILDTC\TRIAMESH.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\TRIAMESH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09017
type TLIB.LOG
goto error
:L09017
echo BASEENG1.LIB Adding BUILDTC\QUADMESH.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\QUADMESH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09018
type TLIB.LOG
goto error
:L09018
echo BASEENG1.LIB Adding BUILDTC\TRIMESGR.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\TRIMESGR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09019
type TLIB.LOG
goto error
:L09019
echo BASEENG1.LIB Adding BUILDTC\_POL2DCO.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\_POL2DCO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09020
type TLIB.LOG
goto error
:L09020
echo BASEENG1.LIB Adding BUILDTC\POLYGO2D.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\POLYGO2D.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09021
type TLIB.LOG
goto error
:L09021
echo BASEENG1.LIB Adding BUILDTC\RAYCROSS.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAYCROSS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09022
type TLIB.LOG
goto error
:L09022
echo BASEENG1.LIB Adding BUILDTC\RAYCROQU.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAYCROQU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09023
type TLIB.LOG
goto error
:L09023
echo BASEENG1.LIB Adding BUILDTC\RAYCROSI.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAYCROSI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09024
type TLIB.LOG
goto error
:L09024
echo BASEENG1.LIB Adding BUILDTC\RAYBOUND.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAYBOUND.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09025
type TLIB.LOG
goto error
:L09025
echo BASEENG1.LIB Adding BUILDTC\RAYSOLBO.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAYSOLBO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09026
type TLIB.LOG
goto error
:L09026
echo BASEENG1.LIB Adding BUILDTC\RAYSOLCL.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAYSOLCL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09027
type TLIB.LOG
goto error
:L09027
echo BASEENG1.LIB Adding BUILDTC\RAYINSPA.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAYINSPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09028
type TLIB.LOG
goto error
:L09028
echo BASEENG1.LIB Adding BUILDTC\RAYINSST.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\RAYINSST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09029
type TLIB.LOG
goto error
:L09029
echo BASEENG1.LIB Adding BUILDTC\GEOMBOUN.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\GEOMBOUN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09030
type TLIB.LOG
goto error
:L09030
echo BASEENG1.LIB Adding BUILDTC\GEOQUEWO.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\GEOQUEWO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09031
type TLIB.LOG
goto error
:L09031
echo BASEENG1.LIB Adding BUILDTC\SUBBEZPA.OBJ
tlib BUILD\BASEENG1.LIB /C /E /P64 +BUILDTC\SUBBEZPA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L09032
type TLIB.LOG
goto error
:L09032
del BUILD\BASEENG2.LIB > NUL
echo BASEENG2.LIB Adding BUILDTC\VOXELIZA.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\VOXELIZA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10000
type TLIB.LOG
goto error
:L10000
echo BASEENG2.LIB Adding BUILDTC\TRIMESVO.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\TRIMESVO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10001
type TLIB.LOG
goto error
:L10001
echo BASEENG2.LIB Adding BUILDTC\TRMEGRVO.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\TRMEGRVO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10002
type TLIB.LOG
goto error
:L10002
echo BASEENG2.LIB Adding BUILDTC\FUEXSUVO.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\FUEXSUVO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10003
type TLIB.LOG
goto error
:L10003
echo BASEENG2.LIB Adding BUILDTC\SURRAYIN.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\SURRAYIN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10004
type TLIB.LOG
goto error
:L10004
echo BASEENG2.LIB Adding BUILDTC\CONWINCL.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\CONWINCL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10005
type TLIB.LOG
goto error
:L10005
echo BASEENG2.LIB Adding BUILDTC\GEOMTRIA.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\GEOMTRIA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10006
type TLIB.LOG
goto error
:L10006
echo BASEENG2.LIB Adding BUILDTC\GEOCALEX.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\GEOCALEX.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10007
type TLIB.LOG
goto error
:L10007
echo BASEENG2.LIB Adding BUILDTC\_POL2DWA.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\_POL2DWA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10008
type TLIB.LOG
goto error
:L10008
echo BASEENG2.LIB Adding BUILDTC\POLTOPME.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\POLTOPME.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10009
type TLIB.LOG
goto error
:L10009
echo BASEENG2.LIB Adding BUILDTC\WEATPOCL.OBJ
tlib BUILD\BASEENG2.LIB /C /E /P64 +BUILDTC\WEATPOCL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L10010
type TLIB.LOG
goto error
:L10010
del BUILD\BASEENG3.LIB > NUL
echo BASEENG3.LIB Adding BUILDTC\PRIRAYTE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\PRIRAYTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11000
type TLIB.LOG
goto error
:L11000
echo BASEENG3.LIB Adding BUILDTC\SPATINDE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\SPATINDE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11001
type TLIB.LOG
goto error
:L11001
echo BASEENG3.LIB Adding BUILDTC\SPINWORK.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\SPINWORK.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11002
type TLIB.LOG
goto error
:L11002
echo BASEENG3.LIB Adding BUILDTC\LINSPAIN.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\LINSPAIN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11003
type TLIB.LOG
goto error
:L11003
echo BASEENG3.LIB Adding BUILDTC\BISASPIN.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\BISASPIN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11004
type TLIB.LOG
goto error
:L11004
echo BASEENG3.LIB Adding BUILDTC\SPAGRTRE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\SPAGRTRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11005
type TLIB.LOG
goto error
:L11005
echo BASEENG3.LIB Adding BUILDTC\GRSPAIND.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\GRSPAIND.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11006
type TLIB.LOG
goto error
:L11006
echo BASEENG3.LIB Adding BUILDTC\VOLUME.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\VOLUME.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11007
type TLIB.LOG
goto error
:L11007
echo BASEENG3.LIB Adding BUILDTC\SOLID.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\SOLID.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11008
type TLIB.LOG
goto error
:L11008
echo BASEENG3.LIB Adding BUILDTC\SPHERE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\SPHERE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11009
type TLIB.LOG
goto error
:L11009
echo BASEENG3.LIB Adding BUILDTC\BOX.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\BOX.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11010
type TLIB.LOG
goto error
:L11010
echo BASEENG3.LIB Adding BUILDTC\CONE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\CONE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11011
type TLIB.LOG
goto error
:L11011
echo BASEENG3.LIB Adding BUILDTC\ARROW.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\ARROW.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11012
type TLIB.LOG
goto error
:L11012
echo BASEENG3.LIB Adding BUILDTC\TORUS.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\TORUS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11013
type TLIB.LOG
goto error
:L11013
echo BASEENG3.LIB Adding BUILDTC\TUBE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\TUBE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11014
type TLIB.LOG
goto error
:L11014
echo BASEENG3.LIB Adding BUILDTC\PRISM.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\PRISM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11015
type TLIB.LOG
goto error
:L11015
echo BASEENG3.LIB Adding BUILDTC\VOXEVOLU.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\VOXEVOLU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11016
type TLIB.LOG
goto error
:L11016
echo BASEENG3.LIB Adding BUILDTC\POLBOUSO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POLBOUSO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11017
type TLIB.LOG
goto error
:L11017
echo BASEENG3.LIB Adding BUILDTC\POBOSOEO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOEO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11018
type TLIB.LOG
goto error
:L11018
echo BASEENG3.LIB Adding BUILDTC\POBOSONP.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSONP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11019
type TLIB.LOG
goto error
:L11019
echo BASEENG3.LIB Adding BUILDTC\POBOSOPR.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOPR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11020
type TLIB.LOG
goto error
:L11020
echo BASEENG3.LIB Adding BUILDTC\POBOSOGV.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOGV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11021
type TLIB.LOG
goto error
:L11021
echo BASEENG3.LIB Adding BUILDTC\POBOSOVE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOVE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11022
type TLIB.LOG
goto error
:L11022
echo BASEENG3.LIB Adding BUILDTC\POBOSOTE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOTE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11023
type TLIB.LOG
goto error
:L11023
echo BASEENG3.LIB Adding BUILDTC\POBOSOFG.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOFG.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11024
type TLIB.LOG
goto error
:L11024
echo BASEENG3.LIB Adding BUILDTC\POBOSORE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSORE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11025
type TLIB.LOG
goto error
:L11025
echo BASEENG3.LIB Adding BUILDTC\_POBOSTV.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\_POBOSTV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11026
type TLIB.LOG
goto error
:L11026
echo BASEENG3.LIB Adding BUILDTC\_POBSBTP.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\_POBSBTP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11027
type TLIB.LOG
goto error
:L11027
echo BASEENG3.LIB Adding BUILDTC\_POBOSVS.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\_POBOSVS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11028
type TLIB.LOG
goto error
:L11028
echo BASEENG3.LIB Adding BUILDTC\POBOSOTS.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOTS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11029
type TLIB.LOG
goto error
:L11029
echo BASEENG3.LIB Adding BUILDTC\_POBOSOE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\_POBOSOE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11030
type TLIB.LOG
goto error
:L11030
echo BASEENG3.LIB Adding BUILDTC\_POBOSHE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\_POBOSHE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11031
type TLIB.LOG
goto error
:L11031
echo BASEENG3.LIB Adding BUILDTC\_POBOSOL.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\_POBOSOL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11032
type TLIB.LOG
goto error
:L11032
echo BASEENG3.LIB Adding BUILDTC\_POBOSOF.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\_POBOSOF.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11033
type TLIB.LOG
goto error
:L11033
echo BASEENG3.LIB Adding BUILDTC\_POBSNTS.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\_POBSNTS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11034
type TLIB.LOG
goto error
:L11034
echo BASEENG3.LIB Adding BUILDTC\POBOSOSC.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOSC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11035
type TLIB.LOG
goto error
:L11035
echo BASEENG3.LIB Adding BUILDTC\AFFELLDI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\AFFELLDI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11036
type TLIB.LOG
goto error
:L11036
echo BASEENG3.LIB Adding BUILDTC\AFELDIBO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\AFELDIBO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11037
type TLIB.LOG
goto error
:L11037
echo BASEENG3.LIB Adding BUILDTC\AFELDUBO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\AFELDUBO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11038
type TLIB.LOG
goto error
:L11038
echo BASEENG3.LIB Adding BUILDTC\AFELMIDI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\AFELMIDI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11039
type TLIB.LOG
goto error
:L11039
echo BASEENG3.LIB Adding BUILDTC\ORTELLDI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\ORTELLDI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11040
type TLIB.LOG
goto error
:L11040
echo BASEENG3.LIB Adding BUILDTC\QUAINTBO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\QUAINTBO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11041
type TLIB.LOG
goto error
:L11041
echo BASEENG3.LIB Adding BUILDTC\POBOSOEU.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOEU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11042
type TLIB.LOG
goto error
:L11042
echo BASEENG3.LIB Adding BUILDTC\POBOSOFC.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOFC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11043
type TLIB.LOG
goto error
:L11043
echo BASEENG3.LIB Adding BUILDTC\POBOSOMC.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POBOSOMC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11044
type TLIB.LOG
goto error
:L11044
echo BASEENG3.LIB Adding BUILDTC\AABBINHI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\AABBINHI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11045
type TLIB.LOG
goto error
:L11045
echo BASEENG3.LIB Adding BUILDTC\TRIACCST.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\TRIACCST.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11046
type TLIB.LOG
goto error
:L11046
echo BASEENG3.LIB Adding BUILDTC\BINSAHHI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\BINSAHHI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11047
type TLIB.LOG
goto error
:L11047
echo BASEENG3.LIB Adding BUILDTC\BISATRHI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\BISATRHI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11048
type TLIB.LOG
goto error
:L11048
echo BASEENG3.LIB Adding BUILDTC\BISAINHI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\BISAINHI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11049
type TLIB.LOG
goto error
:L11049
echo BASEENG3.LIB Adding BUILDTC\GRTRIHIE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\GRTRIHIE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11050
type TLIB.LOG
goto error
:L11050
echo BASEENG3.LIB Adding BUILDTC\BINSAHTW.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\BINSAHTW.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11051
type TLIB.LOG
goto error
:L11051
echo BASEENG3.LIB Adding BUILDTC\GRTRAVWO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\GRTRAVWO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11052
type TLIB.LOG
goto error
:L11052
echo BASEENG3.LIB Adding BUILDTC\RAYQUEWO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\RAYQUEWO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11053
type TLIB.LOG
goto error
:L11053
echo BASEENG3.LIB Adding BUILDTC\AABBOUVO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\AABBOUVO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11054
type TLIB.LOG
goto error
:L11054
echo BASEENG3.LIB Adding BUILDTC\AXALBOBO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\AXALBOBO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11055
type TLIB.LOG
goto error
:L11055
echo BASEENG3.LIB Adding BUILDTC\BOUVOLHI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\BOUVOLHI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11056
type TLIB.LOG
goto error
:L11056
echo BASEENG3.LIB Adding BUILDTC\PRRAHIEL.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\PRRAHIEL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11057
type TLIB.LOG
goto error
:L11057
echo BASEENG3.LIB Adding BUILDTC\RAYSLARE.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\RAYSLARE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11058
type TLIB.LOG
goto error
:L11058
echo BASEENG3.LIB Adding BUILDTC\BLOBCOMP.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\BLOBCOMP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11059
type TLIB.LOG
goto error
:L11059
echo BASEENG3.LIB Adding BUILDTC\BLOBSOLI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\BLOBSOLI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11060
type TLIB.LOG
goto error
:L11060
echo BASEENG3.LIB Adding BUILDTC\HEIFIESO.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\HEIFIESO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11061
type TLIB.LOG
goto error
:L11061
echo BASEENG3.LIB Adding BUILDTC\IMPLSOLI.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\IMPLSOLI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11062
type TLIB.LOG
goto error
:L11062
echo BASEENG3.LIB Adding BUILDTC\PLAHALSP.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\PLAHALSP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11063
type TLIB.LOG
goto error
:L11063
echo BASEENG3.LIB Adding BUILDTC\POLYSURF.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\POLYSURF.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11064
type TLIB.LOG
goto error
:L11064
echo BASEENG3.LIB Adding BUILDTC\QUADSURF.OBJ
tlib BUILD\BASEENG3.LIB /C /E /P64 +BUILDTC\QUADSURF.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L11065
type TLIB.LOG
goto error
:L11065
del BUILD\BASEENG4.LIB > NUL
echo BASEENG4.LIB Adding BUILDTC\POBOSOMO.OBJ
tlib BUILD\BASEENG4.LIB /C /E /P64 +BUILDTC\POBOSOMO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L12000
type TLIB.LOG
goto error
:L12000
echo BASEENG4.LIB Adding BUILDTC\_POBOSOO.OBJ
tlib BUILD\BASEENG4.LIB /C /E /P64 +BUILDTC\_POBOSOO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L12001
type TLIB.LOG
goto error
:L12001
echo BASEENG4.LIB Adding BUILDTC\_POBOSIN.OBJ
tlib BUILD\BASEENG4.LIB /C /E /P64 +BUILDTC\_POBOSIN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L12002
type TLIB.LOG
goto error
:L12002
echo BASEENG4.LIB Adding BUILDTC\_POBOSVN.OBJ
tlib BUILD\BASEENG4.LIB /C /E /P64 +BUILDTC\_POBOSVN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L12003
type TLIB.LOG
goto error
:L12003
echo BASEENG4.LIB Adding BUILDTC\_POBOSOS.OBJ
tlib BUILD\BASEENG4.LIB /C /E /P64 +BUILDTC\_POBOSOS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L12004
type TLIB.LOG
goto error
:L12004
echo BASEENG4.LIB Adding BUILDTC\SITEGELI.OBJ
tlib BUILD\BASEENG4.LIB /C /E /P64 +BUILDTC\SITEGELI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L12005
type TLIB.LOG
goto error
:L12005
echo BASEENG4.LIB Adding BUILDTC\CSKUBOFI.OBJ
tlib BUILD\BASEENG4.LIB /C /E /P64 +BUILDTC\CSKUBOFI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L12006
type TLIB.LOG
goto error
:L12006
echo BASEENG4.LIB Adding BUILDTC\_POBOSFV.OBJ
tlib BUILD\BASEENG4.LIB /C /E /P64 +BUILDTC\_POBOSFV.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L12007
type TLIB.LOG
goto error
:L12007
del BUILD\BASEENG5.LIB > NUL
echo BASEENG5.LIB Adding BUILDTC\_POBOSIO.OBJ
tlib BUILD\BASEENG5.LIB /C /E /P64 +BUILDTC\_POBOSIO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L13000
type TLIB.LOG
goto error
:L13000
echo BASEENG5.LIB Adding BUILDTC\_PBSSOSC.OBJ
tlib BUILD\BASEENG5.LIB /C /E /P64 +BUILDTC\_PBSSOSC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L13001
type TLIB.LOG
goto error
:L13001
echo BASEENG5.LIB Adding BUILDTC\_PBSSVFC.OBJ
tlib BUILD\BASEENG5.LIB /C /E /P64 +BUILDTC\_PBSSVFC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L13002
type TLIB.LOG
goto error
:L13002
echo BASEENG5.LIB Adding BUILDTC\_PBSSVVC.OBJ
tlib BUILD\BASEENG5.LIB /C /E /P64 +BUILDTC\_PBSSVVC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L13003
type TLIB.LOG
goto error
:L13003
echo BASEENG5.LIB Adding BUILDTC\_POBOSSC.OBJ
tlib BUILD\BASEENG5.LIB /C /E /P64 +BUILDTC\_POBOSSC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L13004
type TLIB.LOG
goto error
:L13004
echo BASEENG5.LIB Adding BUILDTC\_PBSSNIC.OBJ
tlib BUILD\BASEENG5.LIB /C /E /P64 +BUILDTC\_PBSSNIC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L13005
type TLIB.LOG
goto error
:L13005
del BUILD\BASEENG6.LIB > NUL
echo BASEENG6.LIB Adding BUILDTC\_PBSSONE.OBJ
tlib BUILD\BASEENG6.LIB /C /E /P64 +BUILDTC\_PBSSONE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L14000
type TLIB.LOG
goto error
:L14000
echo BASEENG6.LIB Adding BUILDTC\_PBSSNEC.OBJ
tlib BUILD\BASEENG6.LIB /C /E /P64 +BUILDTC\_PBSSNEC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L14001
type TLIB.LOG
goto error
:L14001
echo BASEENG6.LIB Adding BUILDTC\_POBOSSF.OBJ
tlib BUILD\BASEENG6.LIB /C /E /P64 +BUILDTC\_POBOSSF.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L14002
type TLIB.LOG
goto error
:L14002
echo BASEENG6.LIB Adding BUILDTC\_PBSSICB.OBJ
tlib BUILD\BASEENG6.LIB /C /E /P64 +BUILDTC\_PBSSICB.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L14003
type TLIB.LOG
goto error
:L14003
echo BASEENG6.LIB Adding BUILDTC\_POBOSSI.OBJ
tlib BUILD\BASEENG6.LIB /C /E /P64 +BUILDTC\_POBOSSI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L14004
type TLIB.LOG
goto error
:L14004
echo BASEENG6.LIB Adding BUILDTC\_PBSSGPP.OBJ
tlib BUILD\BASEENG6.LIB /C /E /P64 +BUILDTC\_PBSSGPP.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L14005
type TLIB.LOG
goto error
:L14005
del BUILD\BASEENG7.LIB > NUL
echo BASEENG7.LIB Adding BUILDTC\_PBSSOA.OBJ
tlib BUILD\BASEENG7.LIB /C /E /P64 +BUILDTC\_PBSSOA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L15000
type TLIB.LOG
goto error
:L15000
echo BASEENG7.LIB Adding BUILDTC\_SETOPTR.OBJ
tlib BUILD\BASEENG7.LIB /C /E /P64 +BUILDTC\_SETOPTR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L15001
type TLIB.LOG
goto error
:L15001
echo BASEENG7.LIB Adding BUILDTC\_POBOSSO.OBJ
tlib BUILD\BASEENG7.LIB /C /E /P64 +BUILDTC\_POBOSSO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L15002
type TLIB.LOG
goto error
:L15002
del BUILD\BASEENG8.LIB > NUL
echo BASEENG8.LIB Adding BUILDTC\POLTRIAN.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\POLTRIAN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16000
type TLIB.LOG
goto error
:L16000
echo BASEENG8.LIB Adding BUILDTC\_BOUEXTR.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_BOUEXTR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16001
type TLIB.LOG
goto error
:L16001
echo BASEENG8.LIB Adding BUILDTC\_CONMESH.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_CONMESH.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16002
type TLIB.LOG
goto error
:L16002
echo BASEENG8.LIB Adding BUILDTC\_CONMETR.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_CONMETR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16003
type TLIB.LOG
goto error
:L16003
echo BASEENG8.LIB Adding BUILDTC\_CODETR2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_CODETR2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16004
type TLIB.LOG
goto error
:L16004
echo BASEENG8.LIB Adding BUILDTC\_CONTRI2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_CONTRI2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16005
type TLIB.LOG
goto error
:L16005
echo BASEENG8.LIB Adding BUILDTC\_COTRPL2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_COTRPL2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16006
type TLIB.LOG
goto error
:L16006
echo BASEENG8.LIB Adding BUILDTC\_MARDOTR.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_MARDOTR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16007
type TLIB.LOG
goto error
:L16007
echo BASEENG8.LIB Adding BUILDTC\_TRIANG2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRIANG2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16008
type TLIB.LOG
goto error
:L16008
echo BASEENG8.LIB Adding BUILDTC\_TRLIFC2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRLIFC2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16009
type TLIB.LOG
goto error
:L16009
echo BASEENG8.LIB Adding BUILDTC\_ENSULBA.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_ENSULBA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16010
type TLIB.LOG
goto error
:L16010
echo BASEENG8.LIB Adding BUILDTC\_ENSULCL.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_ENSULCL.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16011
type TLIB.LOG
goto error
:L16011
echo BASEENG8.LIB Adding BUILDTC\_SUBCLUS.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_SUBCLUS.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16012
type TLIB.LOG
goto error
:L16012
echo BASEENG8.LIB Adding BUILDTC\_TRICON2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRICON2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16013
type TLIB.LOG
goto error
:L16013
echo BASEENG8.LIB Adding BUILDTC\_DELHOFI.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_DELHOFI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16014
type TLIB.LOG
goto error
:L16014
echo BASEENG8.LIB Adding BUILDTC\_PLANBOX.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_PLANBOX.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16015
type TLIB.LOG
goto error
:L16015
echo BASEENG8.LIB Adding BUILDTC\_PLANCON.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_PLANCON.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16016
type TLIB.LOG
goto error
:L16016
echo BASEENG8.LIB Adding BUILDTC\_PLANLIN.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_PLANLIN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16017
type TLIB.LOG
goto error
:L16017
echo BASEENG8.LIB Adding BUILDTC\_PLANPRE.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_PLANPRE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16018
type TLIB.LOG
goto error
:L16018
echo BASEENG8.LIB Adding BUILDTC\_PLANSEG.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_PLANSEG.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16019
type TLIB.LOG
goto error
:L16019
echo BASEENG8.LIB Adding BUILDTC\_PLANTRI.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_PLANTRI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16020
type TLIB.LOG
goto error
:L16020
echo BASEENG8.LIB Adding BUILDTC\_POINLOC.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_POINLOC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16021
type TLIB.LOG
goto error
:L16021
echo BASEENG8.LIB Adding BUILDTC\_TRIDAS2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRIDAS2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16022
type TLIB.LOG
goto error
:L16022
echo BASEENG8.LIB Adding BUILDTC\_TRDSCI2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRDSCI2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16023
type TLIB.LOG
goto error
:L16023
echo BASEENG8.LIB Adding BUILDTC\_TRDSFB2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRDSFB2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16024
type TLIB.LOG
goto error
:L16024
echo BASEENG8.LIB Adding BUILDTC\_TRDSIT2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRDSIT2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16025
type TLIB.LOG
goto error
:L16025
echo BASEENG8.LIB Adding BUILDTC\_TRIUTI2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRIUTI2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16026
type TLIB.LOG
goto error
:L16026
echo BASEENG8.LIB Adding BUILDTC\OPTTRIAN.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\OPTTRIAN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16027
type TLIB.LOG
goto error
:L16027
echo BASEENG8.LIB Adding BUILDTC\_BOUVODI.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_BOUVODI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16028
type TLIB.LOG
goto error
:L16028
echo BASEENG8.LIB Adding BUILDTC\_CENRELO.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_CENRELO.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16029
type TLIB.LOG
goto error
:L16029
echo BASEENG8.LIB Adding BUILDTC\_LLOYITE.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_LLOYITE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16030
type TLIB.LOG
goto error
:L16030
echo BASEENG8.LIB Adding BUILDTC\_LLOYMET.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_LLOYMET.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16031
type TLIB.LOG
goto error
:L16031
echo BASEENG8.LIB Adding BUILDTC\_MESSIFI.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_MESSIFI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16032
type TLIB.LOG
goto error
:L16032
echo BASEENG8.LIB Adding BUILDTC\CONTRIAN.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\CONTRIAN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16033
type TLIB.LOG
goto error
:L16033
echo BASEENG8.LIB Adding BUILDTC\_CIRTECR.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_CIRTECR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16034
type TLIB.LOG
goto error
:L16034
echo BASEENG8.LIB Adding BUILDTC\DELTRIAN.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\DELTRIAN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16035
type TLIB.LOG
goto error
:L16035
echo BASEENG8.LIB Adding BUILDTC\REFTRIAN.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\REFTRIAN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16036
type TLIB.LOG
goto error
:L16036
echo BASEENG8.LIB Adding BUILDTC\_BADTRQU.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_BADTRQU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16037
type TLIB.LOG
goto error
:L16037
echo BASEENG8.LIB Adding BUILDTC\_BADTRLE.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_BADTRLE.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16038
type TLIB.LOG
goto error
:L16038
echo BASEENG8.LIB Adding BUILDTC\_DEMSCR2.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_DEMSCR2.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16039
type TLIB.LOG
goto error
:L16039
echo BASEENG8.LIB Adding BUILDTC\_DELTERM.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_DELTERM.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16040
type TLIB.LOG
goto error
:L16040
echo BASEENG8.LIB Adding BUILDTC\_ENSULVI.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_ENSULVI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16041
type TLIB.LOG
goto error
:L16041
echo BASEENG8.LIB Adding BUILDTC\GABTRIAN.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\GABTRIAN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16042
type TLIB.LOG
goto error
:L16042
echo BASEENG8.LIB Adding BUILDTC\MONDECTR.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\MONDECTR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16043
type TLIB.LOG
goto error
:L16043
echo BASEENG8.LIB Adding BUILDTC\EARCLTRI.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\EARCLTRI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16044
type TLIB.LOG
goto error
:L16044
echo BASEENG8.LIB Adding BUILDTC\_FILREFI.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_FILREFI.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16053
type TLIB.LOG
goto error
:L16053
echo BASEENG8.LIB Adding BUILDTC\_CONSTRU.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_CONSTRU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16045
type TLIB.LOG
goto error
:L16045
echo BASEENG8.LIB Adding BUILDTC\_INCSEIN.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_INCSEIN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16046
type TLIB.LOG
goto error
:L16046
echo BASEENG8.LIB Adding BUILDTC\_INSBASC.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_INSBASC.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16047
type TLIB.LOG
goto error
:L16047
echo BASEENG8.LIB Adding BUILDTC\_MONOTON.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_MONOTON.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16048
type TLIB.LOG
goto error
:L16048
echo BASEENG8.LIB Adding BUILDTC\_RANSEOR.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_RANSEOR.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16049
type TLIB.LOG
goto error
:L16049
echo BASEENG8.LIB Adding BUILDTC\_SEGTABU.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_SEGTABU.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16050
type TLIB.LOG
goto error
:L16050
echo BASEENG8.LIB Adding BUILDTC\_TRIATRA.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRIATRA.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16051
type TLIB.LOG
goto error
:L16051
echo BASEENG8.LIB Adding BUILDTC\_TRTRQUN.OBJ
tlib BUILD\BASEENG8.LIB /C /E /P64 +BUILDTC\_TRTRQUN.OBJ > TLIB.LOG
find "Error:" TLIB.LOG > NUL
if errorlevel 1 goto L16052
type TLIB.LOG
goto error
:L16052
echo Base libraries created successfully.
goto end
:error
type TLIB.LOG
echo Library build failed. See the output above.
:end

