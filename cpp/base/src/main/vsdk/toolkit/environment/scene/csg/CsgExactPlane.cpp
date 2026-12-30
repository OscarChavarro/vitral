#include "java/lang/Double.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExactTransform.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExactPlane.h"
bool CsgExactPlane::world(const double* localRef, const Matrix4x4d& forward, double* resultRef)
{
    if (!localRef || !resultRef) return false;
    for (int i=0;i<4;++i) if (!java::Double::isFinite(localRef[i])) return false;
    if (localRef[0]==0 && localRef[1]==0 && localRef[2]==0) return false;
    double inverse[4][4];
    if (!CsgExactTransform::inverseNumerator(forward,inverse)) return false;
    double candidate[4];
    for (int i=0;i<4;++i) {
        const double column[4]={inverse[0][i],inverse[1][i],inverse[2][i],inverse[3][i]};
        if (!CsgExactTransform::exactSum(column,localRef,4,candidate[i])) return false;
    }
    const double sign=inverse[3][3]<0 ? -1 : 1;
    for (int i=0;i<4;++i) resultRef[i]=sign*candidate[i];
    return true;
}
