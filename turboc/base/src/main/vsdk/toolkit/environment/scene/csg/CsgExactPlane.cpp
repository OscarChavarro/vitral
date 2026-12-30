#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExactTransform.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExactPlane.h"
BOOLEAN CsgExactPlane::world(const double* localRef, const Matrix4x4d& forward, double* resultRef)
{ int i;
    if (!localRef || !resultRef) return FALSE;
    for (i =0;i<4;++i) if (!Double::isFinite(localRef[i])) return FALSE;
    if (localRef[0]==0 && localRef[1]==0 && localRef[2]==0) return FALSE;
    double inverse[4][4];
    if (!CsgExactTransform::inverseNumerator(forward,inverse)) return FALSE;
    double candidate[4];
    for (i =0;i<4;++i) {
        const double column[4]={inverse[0][i],inverse[1][i],inverse[2][i],inverse[3][i]};
        if (!CsgExactTransform::exactSum(column,localRef,4,candidate[i])) return FALSE;
    }
    const double sign=inverse[3][3]<0 ? -1 : 1;
    for (i =0;i<4;++i) resultRef[i]=sign*candidate[i];
    return TRUE;
}
