#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/scene/csg/CsgDyadicTransform.h"
BOOLEAN CsgDyadicTransform::dot(const CsgDyadic* aRef, const CsgDyadic* bRef, int count, CsgDyadic& result)
{
    if (!aRef || !bRef || count<=0 || count>4) return FALSE;
    CsgDyadic sum;
    for (int i=0;i<count;++i) {
        CsgDyadic product,next;
        if (!CsgDyadic::multiply(aRef[i],bRef[i],product) || !CsgDyadic::add(sum,product,next)) return FALSE;
        sum=next;
    }
    result=sum; return TRUE;
}
BOOLEAN CsgDyadicTransform::inverseNumerator(const Matrix4x4d& forward, CsgDyadic resultRef[4][4])
{ int i; int j;
    if (!resultRef || forward.get(3,0)!=0 || forward.get(3,1)!=0 || forward.get(3,2)!=0 || forward.get(3,3)!=1) return FALSE;
    CsgDyadic matrix[3][3], translation[3], cofactors[3][3], candidate[4][4];
    for (i =0;i<3;++i) {
        if (!CsgDyadic::fromDouble(-forward.get(i,3),translation[i])) return FALSE;
        for (int j=0;j<3;++j) if (!CsgDyadic::fromDouble(forward.get(i,j),matrix[i][j])) return FALSE;
    }
    for (i =0;i<3;++i) for (j =0;j<3;++j) {
        const int r=(i+1)%3,s=(i+2)%3,c=(j+1)%3,d=(j+2)%3;
        CsgDyadic first,second;
        if (!CsgDyadic::multiply(matrix[r][c],matrix[s][d],first) ||
            !CsgDyadic::multiply(matrix[r][d],matrix[s][c],second) ||
            !CsgDyadic::subtract(first,second,cofactors[i][j])) return FALSE;
    }
    CsgDyadic determinant;
    if (!dot(matrix[0],cofactors[0],3,determinant) || determinant.getSign()==0) return FALSE;
    for (i =0;i<3;++i) {
        for (int j=0;j<3;++j) candidate[i][j]=cofactors[j][i];
        if (!dot(candidate[i],translation,3,candidate[i][3])) return FALSE;
    }
    candidate[3][3]=determinant;
    for (i =0;i<4;++i) for (j =0;j<4;++j) resultRef[i][j]=candidate[i][j];
    return TRUE;
}
