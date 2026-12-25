#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/scene/SceneSolid.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExactArithmetic.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExactPlane.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExactQuadric.h"
#include "vsdk/toolkit/environment/scene/csg/CsgDyadicSolid.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSolidEquivalence.h"

BOOLEAN CsgSolidEquivalence::sameEllipsoidLinear(const Matrix4x4d& a, double radiusA,
    const Matrix4x4d& b, double radiusB)
{ int i; int j;
    double x[3][3], y[3][3];
    for (i =0;i<3;++i) for (j =0;j<3;++j) {
        x[i][j]=a.get(i,j)*radiusA; y[i][j]=b.get(i,j)*radiusB;
        if (!Double::isFinite(x[i][j]) || !Double::isFinite(y[i][j]) ||
            !CsgExactArithmetic::equalProducts(a.get(i,j),radiusA,x[i][j],1) ||
            !CsgExactArithmetic::equalProducts(b.get(i,j),radiusB,y[i][j],1))
            return CsgDyadicSolid::sameEllipsoids(radiusA,a,radiusB,b);
    }
    // Equal Gram matrices describe the same affine image of a sphere.
    for (i =0;i<3;++i) for (j =i;j<3;++j)
        if (!CsgExactArithmetic::equalSumProducts(x[i],x[j],y[i],y[j],3))
            return CsgDyadicSolid::sameEllipsoids(radiusA,a,radiusB,b);
    return TRUE;
}

BOOLEAN CsgSolidEquivalence::sameTranslation(const Matrix4x4d& a, const Matrix4x4d& b)
{ for (int i=0;i<3;++i) if (a.get(i,3)!=b.get(i,3)) return FALSE; return TRUE; }

BOOLEAN CsgSolidEquivalence::signedPermutation(const Matrix4x4d& a, const Matrix4x4d& b,
    int* axesRef, int* signsRef)
{
    if (!sameTranslation(a,b)) return FALSE;
    BOOLEAN used[3]={FALSE,FALSE,FALSE};
    for (int j=0;j<3;++j) {
        BOOLEAN found=FALSE;
        for (int k=0;k<3 && !found;++k) if (!used[k]) {
            BOOLEAN same=TRUE, reverse=TRUE;
            for (int i=0;i<3;++i) {
                if (a.get(i,k)!=b.get(i,j)) same=FALSE;
                if (a.get(i,k)!=-b.get(i,j)) reverse=FALSE;
            }
            if (same || reverse) { axesRef[j]=k; signsRef[j]=same?1:-1; used[k]=TRUE; found=TRUE; }
        }
        if (!found) return FALSE;
    }
    return TRUE;
}

BOOLEAN CsgSolidEquivalence::proportional(const double* aRef, const double* bRef, int count)
{ int i;
    int pivot=-1;
    for (i =0;i<count;++i) {
        if (!Double::isFinite(aRef[i]) || !Double::isFinite(bRef[i])) return FALSE;
        if (pivot<0 && (aRef[i]!=0 || bRef[i]!=0)) pivot=i;
    }
    if (pivot<0 || aRef[pivot]==0 || bRef[pivot]==0 || (aRef[pivot]<0)!=(bRef[pivot]<0)) return FALSE;
    for (i =0;i<count;++i)
        if (!CsgExactArithmetic::equalProducts(aRef[i],bRef[pivot],bRef[i],aRef[pivot])) return FALSE;
    return TRUE;
}

BOOLEAN CsgSolidEquivalence::sameBox(const Box& a, const Matrix4x4d& pa, const Box& b, const Matrix4x4d& pb)
{ int i;
    /// BORROW: `abRef`, `bbRef`: result of `Box::getRawBounds`; valid in this function; never
    /// deleted here.
    const Vector3Dd* abRef=a.getRawBounds(); const Vector3Dd* bbRef=b.getRawBounds();
    const double amin[3]={abRef[0].x(),abRef[0].y(),abRef[0].z()}, amax[3]={abRef[1].x(),abRef[1].y(),abRef[1].z()};
    const double bmin[3]={bbRef[0].x(),bbRef[0].y(),bbRef[0].z()}, bmax[3]={bbRef[1].x(),bbRef[1].y(),bbRef[1].z()};
    for (i =0;i<3;++i)
        if (!Double::isFinite(amin[i]) || !Double::isFinite(amax[i]) ||
            !Double::isFinite(bmin[i]) || !Double::isFinite(bmax[i]) ||
            !(amin[i]<amax[i]) || !(bmin[i]<bmax[i])) return FALSE;
    // Axis-aligned world boxes: compare exact dyadic affine endpoints, including
    // translations, scales, reflections and permutations without rounded sums.
    int ai[3],bi[3]; BOOLEAN usedA[3]={FALSE,FALSE,FALSE}, usedB[3]={FALSE,FALSE,FALSE};
    BOOLEAN axisAligned=TRUE;
    for (i =0;i<3;++i) {
        ai[i]=-1; bi[i]=-1;
        for (int j=0;j<3;++j) {
            if (pa.get(i,j)!=0) { if (ai[i]>=0) axisAligned=FALSE; ai[i]=j; }
            if (pb.get(i,j)!=0) { if (bi[i]>=0) axisAligned=FALSE; bi[i]=j; }
        }
        if (ai[i]<0 || bi[i]<0) axisAligned=FALSE;
        else { if (usedA[ai[i]] || usedB[bi[i]]) axisAligned=FALSE; usedA[ai[i]]=TRUE; usedB[bi[i]]=TRUE; }
    }
    if (axisAligned) {
        for (int i=0;i<3;++i) {
            const double sa=pa.get(i,ai[i]), sb=pb.get(i,bi[i]);
            if (!CsgExactArithmetic::equalAffine(sa,sa>0?amin[ai[i]]:amax[ai[i]],pa.get(i,3),
                sb,sb>0?bmin[bi[i]]:bmax[bi[i]],pb.get(i,3)) ||
                !CsgExactArithmetic::equalAffine(sa,sa>0?amax[ai[i]]:amin[ai[i]],pa.get(i,3),
                sb,sb>0?bmax[bi[i]]:bmin[bi[i]],pb.get(i,3))) return FALSE;
        }
        return TRUE;
    }
    // For general affine boxes, match parallel edge directions and compare
    // their exact edge vectors and a corresponding world-space corner.
    BOOLEAN used[3]={FALSE,FALSE,FALSE};
    BOOLEAN reversed[3]={FALSE,FALSE,FALSE};
    for (int j=0;j<3;++j) {
        BOOLEAN found=FALSE;
        for (int k=0;k<3 && !found;++k) if (!used[k]) { int i;
            int pivot=-1;
            for (i =0;i<3;++i) if (pa.get(i,k)!=0) { pivot=i; break; }
            if (pivot<0 || pb.get(pivot,j)==0) continue;
            BOOLEAN same=TRUE;
            for (i =0;i<3;++i)
                if (!CsgExactArithmetic::equalProducts(pa.get(i,k),pb.get(pivot,j),pb.get(i,j),pa.get(pivot,k))) same=FALSE;
            const BOOLEAN reverse=(pa.get(pivot,k)<0)!=(pb.get(pivot,j)<0);
            for (i =0;i<3 && same;++i) {
                const double ac[2]={pa.get(i,k),-pa.get(i,k)};
                const double av[2]={amax[k],amin[k]};
                const double bc[2]={pb.get(i,j),-pb.get(i,j)};
                const double bv[2]={reverse?bmin[j]:bmax[j],reverse?bmax[j]:bmin[j]};
                if (!CsgExactArithmetic::equalSumProducts(ac,av,bc,bv,2)) same=FALSE;
            }
            if (same) { used[k]=TRUE; reversed[j]=reverse; found=TRUE; }
        }
        if (!found) return FALSE;
    }
    for (i =0;i<3;++i) {
        const double ac[4]={pa.get(i,0),pa.get(i,1),pa.get(i,2),pa.get(i,3)};
        const double av[4]={amin[0],amin[1],amin[2],1};
        const double bc[4]={pb.get(i,0),pb.get(i,1),pb.get(i,2),pb.get(i,3)};
        const double bv[4]={reversed[0]?bmax[0]:bmin[0],reversed[1]?bmax[1]:bmin[1],
            reversed[2]?bmax[2]:bmin[2],1};
        if (!CsgExactArithmetic::equalSumProducts(ac,av,bc,bv,4)) return FALSE;
    }
    return TRUE;
}

BOOLEAN CsgSolidEquivalence::axisPlane(const double* coefficientsRef, const Matrix4x4d& placement,
    int& axis, double& scale, double& offset, double& root, BOOLEAN& positive)
{ int i;
    int local=-1;
    for (i =0;i<4;++i) if (!Double::isFinite(coefficientsRef[i])) return FALSE;
    for (i =0;i<3;++i) if (coefficientsRef[i]!=0) { if (local>=0) return FALSE; local=i; }
    if (local<0) return FALSE;
    axis=-1;
    for (int row=0;row<3;++row) {
        if (placement.get(row,local)==0) continue;
        BOOLEAN single=TRUE;
        for (int column=0;column<3;++column)
            if (column!=local && placement.get(row,column)!=0) single=FALSE;
        if (single) { if (axis>=0) return FALSE; axis=row; }
    }
    if (axis<0) return FALSE;
    const double candidate=-coefficientsRef[3]/coefficientsRef[local];
    if (!Double::isFinite(candidate) ||
        !CsgExactArithmetic::equalProducts(candidate,coefficientsRef[local],-coefficientsRef[3],1)) return FALSE;
    scale=placement.get(axis,local); offset=placement.get(axis,3); root=candidate;
    positive=(coefficientsRef[local]<0)==(scale<0);
    return TRUE;
}

BOOLEAN CsgSolidEquivalence::sameOrientedPlane(const double* aRef, const Matrix4x4d& pa,
    const double* bRef, const Matrix4x4d& pb)
{
    int axisA=-1,axisB=-1; double scaleA=0,scaleB=0,offsetA=0,offsetB=0,rootA=0,rootB=0;
    BOOLEAN positiveA=FALSE,positiveB=FALSE;
    if (axisPlane(aRef,pa,axisA,scaleA,offsetA,rootA,positiveA) &&
        axisPlane(bRef,pb,axisB,scaleB,offsetB,rootB,positiveB))
        return axisA==axisB && positiveA==positiveB &&
            CsgExactArithmetic::equalAffine(scaleA,rootA,offsetA,scaleB,rootB,offsetB);
    double worldA[4],worldB[4];
    if (CsgExactPlane::world(aRef,pa,worldA) && CsgExactPlane::world(bRef,pb,worldB))
        return proportional(worldA,worldB,4);
    int axes[3],signs[3];
    if (!signedPermutation(pa,pb,axes,signs)) return CsgDyadicSolid::samePlanes(aRef,pa,bRef,pb);
    const double transformed[4]={signs[0]*aRef[axes[0]],signs[1]*aRef[axes[1]],signs[2]*aRef[axes[2]],aRef[3]};
    return proportional(transformed,bRef,4);
}

BOOLEAN CsgSolidEquivalence::sameHalfSpace(const PlanarHalfSpace& a, const Matrix4x4d& pa,
    const PlanarHalfSpace& b, const Matrix4x4d& pb)
{
    const InfinitePlane& x=a.getBoundaryPlane(); const InfinitePlane& y=b.getBoundaryPlane();
    const Vector3Dd nx=x.getCoefficients(), ny=y.getCoefficients();
    const double av[4]={nx.x(),nx.y(),nx.z(),x.getConstantCoefficient()};
    const double bv[4]={ny.x(),ny.y(),ny.z(),y.getConstantCoefficient()};
    if ((av[0]==0 && av[1]==0 && av[2]==0) || (bv[0]==0 && bv[1]==0 && bv[2]==0)) return FALSE;
    return sameOrientedPlane(av,pa,bv,pb);
}

BOOLEAN CsgSolidEquivalence::sphereQuadric(const Sphere& sphere, const Matrix4x4d& ps,
    const QuadricSurface& quadric, const Matrix4x4d& pq)
{
    const double sphereRadius=sphere.getRadius();
    if (!Double::isFinite(sphereRadius) || !(sphereRadius>0)) return FALSE;
    const double squared=sphereRadius*sphereRadius;
    if (Double::isFinite(squared) && CsgExactArithmetic::equalProducts(sphereRadius,sphereRadius,squared,1)) {
        const double local[10]={1,1,1,0,0,0,0,0,0,-squared};
        double worldA[10],worldB[10];
        if (CsgExactQuadric::world(local,ps,worldA) && worldQuadric(quadric,pq,worldB) &&
            proportional(worldA,worldB,10)) return TRUE;
    }
    const Vector3Dd sq=quadric.squareCoefficients(), mixed=quadric.mixedCoefficients(), lin=quadric.linearCoefficients();
    const double coefficients[10]={sq.x(),sq.y(),sq.z(),mixed.x(),mixed.y(),mixed.z(),
        lin.x(),lin.y(),lin.z(),quadric.constantCoefficient()};
    if (CsgDyadicSolid::sphereQuadric(sphereRadius,ps,coefficients,pq)) return TRUE;
    int axes[3],signs[3];
    if (!sameTranslation(ps,pq) ||
        (!signedPermutation(ps,pq,axes,signs) && !sameEllipsoidLinear(ps,1,pq,1))) return FALSE;
    const double q=sq.x(), radius=sphere.getRadius(), constant=quadric.constantCoefficient();
    if (!Double::isFinite(q) || !Double::isFinite(radius) || !Double::isFinite(constant) ||
        !(q>0) || !(radius>0) || sq.y()!=q || sq.z()!=q || mixed.x()!=0 || mixed.y()!=0 || mixed.z()!=0 ||
        lin.x()!=0 || lin.y()!=0 || lin.z()!=0) return FALSE;
    // The intermediate must itself be exact; otherwise conservatively decline.
    const double intermediate=q*radius;
    if (!Double::isFinite(intermediate) || !CsgExactArithmetic::equalProducts(q,radius,intermediate,1)) return FALSE;
    return CsgExactArithmetic::equalProducts(intermediate,radius,-constant,1);
}

BOOLEAN CsgSolidEquivalence::halfSpaceQuadric(const PlanarHalfSpace& plane, const Matrix4x4d& pp,
    const QuadricSurface& quadric, const Matrix4x4d& pq)
{
    const Vector3Dd sq=quadric.squareCoefficients(), mixed=quadric.mixedCoefficients(), lin=quadric.linearCoefficients();
    if (sq.x()!=0 || sq.y()!=0 || sq.z()!=0 || mixed.x()!=0 || mixed.y()!=0 || mixed.z()!=0) return FALSE;
    const InfinitePlane& boundary=plane.getBoundaryPlane();
    const Vector3Dd n=boundary.getCoefficients();
    if ((n.x()==0 && n.y()==0 && n.z()==0) || (lin.x()==0 && lin.y()==0 && lin.z()==0)) return FALSE;
    const double a[4]={n.x(),n.y(),n.z(),boundary.getConstantCoefficient()};
    const double b[4]={lin.x(),lin.y(),lin.z(),quadric.constantCoefficient()};
    return sameOrientedPlane(a,pp,b,pq);
}

BOOLEAN CsgSolidEquivalence::worldQuadric(const QuadricSurface& quadric, const Matrix4x4d& placement, double* resultRef)
{
    const Vector3Dd sq=quadric.squareCoefficients(), mixed=quadric.mixedCoefficients(), lin=quadric.linearCoefficients();
    const double local[10]={sq.x(),sq.y(),sq.z(),mixed.x(),mixed.y(),mixed.z(),lin.x(),lin.y(),lin.z(),quadric.constantCoefficient()};
    return CsgExactQuadric::world(local,placement,resultRef);
}

BOOLEAN CsgSolidEquivalence::sameQuadric(const QuadricSurface& a, const Matrix4x4d& pa,
    const QuadricSurface& b, const Matrix4x4d& pb)
{
    double worldA[10],worldB[10];
    if (worldQuadric(a,pa,worldA) && worldQuadric(b,pb,worldB)) return proportional(worldA,worldB,10);
    const Vector3Dd as=a.squareCoefficients(), am=a.mixedCoefficients(), al=a.linearCoefficients();
    const Vector3Dd bs=b.squareCoefficients(), bm=b.mixedCoefficients(), bl=b.linearCoefficients();
    const double localA[10]={as.x(),as.y(),as.z(),am.x(),am.y(),am.z(),al.x(),al.y(),al.z(),a.constantCoefficient()};
    const double localB[10]={bs.x(),bs.y(),bs.z(),bm.x(),bm.y(),bm.z(),bl.x(),bl.y(),bl.z(),b.constantCoefficient()};
    if (CsgDyadicSolid::sameQuadrics(localA,pa,localB,pb)) return TRUE;
    int axes[3],signs[3]; if (!signedPermutation(pa,pb,axes,signs)) return FALSE;
    const double sq[3]={as.x(),as.y(),as.z()}, lin[3]={al.x(),al.y(),al.z()};
    const double mixed[3][3]={{0,am.x(),am.y()},{am.x(),0,am.z()},{am.y(),am.z(),0}};
    const double av[10]={sq[axes[0]],sq[axes[1]],sq[axes[2]],
        signs[0]*signs[1]*mixed[axes[0]][axes[1]],signs[0]*signs[2]*mixed[axes[0]][axes[2]],
        signs[1]*signs[2]*mixed[axes[1]][axes[2]],signs[0]*lin[axes[0]],signs[1]*lin[axes[1]],
        signs[2]*lin[axes[2]],a.constantCoefficient()};
    const double bv[10]={bs.x(),bs.y(),bs.z(),bm.x(),bm.y(),bm.z(),bl.x(),bl.y(),bl.z(),b.constantCoefficient()};
    return proportional(av,bv,10);
}

BOOLEAN CsgSolidEquivalence::same(const SceneSolid& a, const SceneSolid& b)
{
    if (&a==&b) return TRUE;
    // Each scene specialization explicitly exposes its unmodified core solid.
    /// BORROW: result of `SceneSolid::getSolidEquivalenceGeometry`; valid in this function; never
    /// deleted here.
    const Geometry* gaRef=a.getSolidEquivalenceGeometry();
    /// BORROW: result of `SceneSolid::getSolidEquivalenceGeometry`; valid in this function; never
    /// deleted here.
    const Geometry* gbRef=b.getSolidEquivalenceGeometry();
    if (!gaRef || !gbRef) return FALSE;
    Matrix4x4d pa,ia,pb,ib;
    if (a.queryAffinePlacement(pa,ia)!=AffinePlacementStatus::Valid ||
        b.queryAffinePlacement(pb,ib)!=AffinePlacementStatus::Valid) return FALSE;
    /// BORROW: `gaRef`; valid in this function; never deleted here.
    /// BORROW: `gbRef`; valid in this function; never deleted here.
    const Sphere* saRef=(gaRef!=NULL && gaRef->instanceOf(Sphere::CLASS) ? (const Sphere*)gaRef : (const Sphere*)NULL); const Sphere* sbRef=(gbRef!=NULL && gbRef->instanceOf(Sphere::CLASS) ? (const Sphere*)gbRef : (const Sphere*)NULL);
    if (saRef && sbRef && saRef->getClass()==&Sphere::CLASS && sbRef->getClass()==&Sphere::CLASS) {
        const double ra=saRef->getRadius(), rb=sbRef->getRadius();
        if (!Double::isFinite(ra) || !Double::isFinite(rb) || ra<=0 || rb<=0 || !sameTranslation(pa,pb)) return FALSE;
        BOOLEAN used[3]={FALSE,FALSE,FALSE};
        for (int j=0;j<3;++j) {
            BOOLEAN found=FALSE;
            for (int k=0;k<3 && !found;++k) if (!used[k]) {
                BOOLEAN same=TRUE, reverse=TRUE;
                for (int i=0;i<3;++i) {
                    if (!CsgExactArithmetic::equalProducts(pa.get(i,k),ra,pb.get(i,j),rb)) same=FALSE;
                    if (!CsgExactArithmetic::equalProducts(pa.get(i,k),ra,-pb.get(i,j),rb)) reverse=FALSE;
                }
                if (same || reverse) { used[k]=TRUE; found=TRUE; }
            }
            if (!found) return sameEllipsoidLinear(pa,ra,pb,rb);
        }
        return TRUE;
    }
    /// BORROW: `gaRef`; valid in this function; never deleted here.
    /// BORROW: `gbRef`; valid in this function; never deleted here.
    const Box* baRef=(gaRef!=NULL && gaRef->instanceOf(Box::CLASS) ? (const Box*)gaRef : (const Box*)NULL); const Box* bbRef=(gbRef!=NULL && gbRef->instanceOf(Box::CLASS) ? (const Box*)gbRef : (const Box*)NULL);
    if (baRef && bbRef && baRef->getClass()==&Box::CLASS && bbRef->getClass()==&Box::CLASS) return sameBox(*baRef,pa,*bbRef,pb);
    /// BORROW: `gaRef`; valid in this function; never deleted here.
    /// BORROW: `gbRef`; valid in this function; never deleted here.
    const PlanarHalfSpace* haRef=(gaRef!=NULL && gaRef->instanceOf(PlanarHalfSpace::CLASS) ? (const PlanarHalfSpace*)gaRef : (const PlanarHalfSpace*)NULL); const PlanarHalfSpace* hbRef=(gbRef!=NULL && gbRef->instanceOf(PlanarHalfSpace::CLASS) ? (const PlanarHalfSpace*)gbRef : (const PlanarHalfSpace*)NULL);
    if (haRef && hbRef && haRef->getClass()==&PlanarHalfSpace::CLASS && hbRef->getClass()==&PlanarHalfSpace::CLASS) return sameHalfSpace(*haRef,pa,*hbRef,pb);
    /// BORROW: `gaRef`; valid in this function; never deleted here.
    /// BORROW: `gbRef`; valid in this function; never deleted here.
    const QuadricSurface* qaRef=(gaRef!=NULL && gaRef->instanceOf(QuadricSurface::CLASS) ? (const QuadricSurface*)gaRef : (const QuadricSurface*)NULL); const QuadricSurface* qbRef=(gbRef!=NULL && gbRef->instanceOf(QuadricSurface::CLASS) ? (const QuadricSurface*)gbRef : (const QuadricSurface*)NULL);
    if (qaRef && qbRef && qaRef->getClass()==&QuadricSurface::CLASS && qbRef->getClass()==&QuadricSurface::CLASS) return sameQuadric(*qaRef,pa,*qbRef,pb);
    if (saRef && qbRef && saRef->getClass()==&Sphere::CLASS && qbRef->getClass()==&QuadricSurface::CLASS) return sphereQuadric(*saRef,pa,*qbRef,pb);
    if (sbRef && qaRef && sbRef->getClass()==&Sphere::CLASS && qaRef->getClass()==&QuadricSurface::CLASS) return sphereQuadric(*sbRef,pb,*qaRef,pa);
    if (haRef && qbRef && haRef->getClass()==&PlanarHalfSpace::CLASS && qbRef->getClass()==&QuadricSurface::CLASS) return halfSpaceQuadric(*haRef,pa,*qbRef,pb);
    if (hbRef && qaRef && hbRef->getClass()==&PlanarHalfSpace::CLASS && qaRef->getClass()==&QuadricSurface::CLASS) return halfSpaceQuadric(*hbRef,pb,*qaRef,pa);
    return FALSE;
}
