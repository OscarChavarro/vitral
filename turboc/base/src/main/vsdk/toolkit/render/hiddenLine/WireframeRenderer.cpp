#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
#include "vsdk/toolkit/environment/geometry/volume/Volume.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryTriangulator.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/render/hiddenLine/WireframeRenderer.h"
static int calculateCanonicalOutcode(const Vector3Dd& p, double fpd)
{
    int bits = 0x0;
    if ( p.z() + p.x() - 1 > 0 ) bits |= Camera::OPCODE_RIGHT;
    if ( p.z() - p.x() - 1 > 0 ) bits |= Camera::OPCODE_LEFT;
    if ( p.z() + p.y() - 1 > 0 ) bits |= Camera::OPCODE_UP;
    if ( p.z() - p.y() - 1 > 0 ) bits |= Camera::OPCODE_DOWN;
    if ( p.z() > 0 ) bits |= Camera::OPCODE_NEAR;
    if ( p.z() < -fpd ) bits |= Camera::OPCODE_FAR;
    return bits;
}

/// BORROW: `cameraRef`: valid during the call; never deleted here.
static BOOLEAN clipLineCanonicVolume(const Vector3Dd& worldP0,
                                  const Vector3Dd& worldP1,
                                  const Camera* cameraRef,
                                  Vector3Dd& outP0,
                                  Vector3Dd& outP1)
{
    Matrix4x4d nt = cameraRef->getNormalizingTransformation();
    Vector3Dd p0 = nt.multiply(worldP0);
    Vector3Dd p1 = nt.multiply(worldP1);
    const double fpd =
        (cameraRef->getFarPlaneDistance() - cameraRef->getNearPlaneDistance()) /
        cameraRef->getNearPlaneDistance();

    int outcode0 = calculateCanonicalOutcode(p0, fpd);
    int outcode1 = calculateCanonicalOutcode(p1, fpd);

    while ( TRUE ) {
        if ( outcode0 == 0x0 && outcode1 == 0x0 ) {
            outP0 = p0;
            outP1 = p1;
            return TRUE;
        }
        if ( (outcode0 & outcode1) != 0x0 ) {
            return FALSE;
        }

        int outcodeout = (outcode0 != 0) ? outcode0 : outcode1;
        Vector3Dd dir = p1.subtract(p0);
        const double l = dir.length();
        if ( l < VSDK::EPSILON ) return FALSE;
        dir = dir.multiply(1.0 / l);
        const double de = (outcodeout == outcode1) ? -VSDK::EPSILON : VSDK::EPSILON;

        Vector3Dd m;
        if ( (Camera::OPCODE_UP & outcodeout) != 0x0 ) {
            const double t = (l * (1 - p0.z() - p0.y())) /
                             (p1.z() - p0.z() + p1.y() - p0.y());
            m = p0.add(dir.multiply(t + de));
        }
        else if ( (Camera::OPCODE_DOWN & outcodeout) != 0x0 ) {
            const double t = (l * (p0.y() - p0.z() + 1)) /
                             (p1.z() - p0.z() - p1.y() + p0.y());
            m = p0.add(dir.multiply(t + de));
        }
        else if ( (Camera::OPCODE_LEFT & outcodeout) != 0x0 ) {
            const double t = (l * (p0.x() - p0.z() + 1)) /
                             (p1.z() - p0.z() - p1.x() + p0.x());
            m = p0.add(dir.multiply(t + de));
        }
        else if ( (Camera::OPCODE_RIGHT & outcodeout) != 0x0 ) {
            const double t = (l * (1 - p0.z() - p0.x())) /
                             (p1.z() - p0.z() + p1.x() - p0.x());
            m = p0.add(dir.multiply(t + de));
        }
        else if ( (Camera::OPCODE_NEAR & outcodeout) != 0x0 ) {
            const double t = (-p0.z() * l) / (p1.z() - p0.z());
            m = p0.add(dir.multiply(t + de));
        }
        else if ( (Camera::OPCODE_FAR & outcodeout) != 0x0 ) {
            const double t = ((-fpd - p0.z()) * l) / (p1.z() - p0.z());
            m = p0.add(dir.multiply(t + de));
        }

        if ( outcodeout == outcode0 ) {
            p0 = m;
            outcode0 = calculateCanonicalOutcode(p0, fpd);
        }
        else {
            p1 = m;
            outcode1 = calculateCanonicalOutcode(p1, fpd);
        }
    }
}

/// BORROW: `lineSetRef`: valid during the call; never deleted here.
static void addLine(Calligraphic2DBuffer* lineSetRef,
                    const Vector3Dd& cp0, const Vector3Dd& cp1,
                    const Matrix4x4d& proj)
{
    Vector4Dd hp0(cp0);
    Vector4Dd hp1(cp1);
    Vector4Dd pp0 = proj.multiply(hp0).dividedByW();
    Vector4Dd pp1 = proj.multiply(hp1).dividedByW();
    lineSetRef->add2DLine(pp0.x(), pp0.y(), pp1.x(), pp1.y());
}

/// BORROW: `mgRef`, `bodyRef`, `lineSetRef`, `cameraRef`: valid during the call; never deleted
/// here.
static void processTriangleMeshGroup(TriangleMeshGroup* mgRef,
                        SimpleBody* bodyRef, const Matrix4x4d& proj,
                        Calligraphic2DBuffer* lineSetRef, const Camera* cameraRef)
{
    Matrix4x4d M = bodyRef->getTransformationMatrix();
    ArrayList<TriangleMesh>& meshes = mgRef->getMeshes();
    for (long int j = 0; j < meshes.size(); j++) {
        TriangleMesh& mesh = meshes.get(j);
        ArrayList<double>& v = mesh.getVertexPositions();
        ArrayList<int>& tr = mesh.getTriangleIndexes();
        for (int t = 0; t < mesh.getNumTriangles(); t++) {
            int p0 = tr.get(3*t);
            int p1 = tr.get(3*t+1);
            int p2 = tr.get(3*t+2);

            Vector3Dd a = M.multiply(Vector3Dd(v.get(3*p0), v.get(3*p0+1), v.get(3*p0+2)));
            Vector3Dd b = M.multiply(Vector3Dd(v.get(3*p1), v.get(3*p1+1), v.get(3*p1+2)));
            Vector3Dd c = M.multiply(Vector3Dd(v.get(3*p2), v.get(3*p2+1), v.get(3*p2+2)));

            Vector3Dd cp0, cp1;
            if ( clipLineCanonicVolume(a, b, cameraRef, cp0, cp1) ) addLine(lineSetRef, cp0, cp1, proj);
            if ( clipLineCanonicVolume(b, c, cameraRef, cp0, cp1) ) addLine(lineSetRef, cp0, cp1, proj);
            if ( clipLineCanonicVolume(c, a, cameraRef, cp0, cp1) ) addLine(lineSetRef, cp0, cp1, proj);
        }
    }
}

/// BORROW: `bodyRef`, `lineSetRef`, `cameraRef`: valid during the call; never deleted here.
static void processBrep(SimpleBody* bodyRef, const Matrix4x4d& proj,
                        Calligraphic2DBuffer* lineSetRef, const Camera* cameraRef)
{
    /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
    Volume* volumeRef = (bodyRef->getGeometry() != NULL && bodyRef->getGeometry()->instanceOf(Volume::CLASS) ? (Volume*)bodyRef->getGeometry() : NULL);
    if ( volumeRef == 0 ) return;

    /// OWN: solid exported by the other volumes, deleted at the end of this function; null when the
    /// geometry is a B-rep.
    PolyhedralBoundedSolid* exported = 0;
    /// BORROW: geometry of the body or `exported`; never deleted here.
    PolyhedralBoundedSolid* brepRef = 0;
    if ( volumeRef->instanceOf(PolyhedralBoundedSolid::CLASS) ) {
        brepRef = (PolyhedralBoundedSolid*)volumeRef;
    }
    else {
        exported = volumeRef->exportToPolyhedralBoundedSolid();
        brepRef = exported;
    }
    if ( brepRef == 0 ) return;

    Matrix4x4d M = bodyRef->getTransformationMatrix();
    for (size_t i = 0; i < (size_t)brepRef->getEdgesList().size(); i++) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* eRef = brepRef->getEdgesList().get(i);
        if ( eRef == 0 || eRef->getRightHalf() == 0 || eRef->getLeftHalf() == 0 ||
             eRef->getRightHalf()->getStartingVertex() == 0 || eRef->getLeftHalf()->getStartingVertex() == 0 ) {
            continue;
        }
        Vector3Dd a = M.multiply(eRef->getRightHalf()->getStartingVertex()->getPosition());
        Vector3Dd b = M.multiply(eRef->getLeftHalf()->getStartingVertex()->getPosition());
        Vector3Dd cp0, cp1;
        if ( clipLineCanonicVolume(a, b, cameraRef, cp0, cp1) ) {
            addLine(lineSetRef, cp0, cp1, proj);
        }
    }

    delete exported;
}

void WireframeRenderer::execute(Calligraphic2DBuffer* outLineSetRef,
                                ArrayList<SimpleBody*>& simpleBodies,
                                const Camera* cameraRef)
{
    if ( outLineSetRef == 0 || cameraRef == 0 ) return;

    Matrix4x4d proj;
    proj = proj.canonicalPerspectiveProjection();

    for (long int i = 0; i < simpleBodies.size(); i++) {
        /// BORROW: element of `simpleBodies`; valid in this function; never deleted here.
        SimpleBody* bodyRef = simpleBodies.get(i);
        if ( bodyRef == 0 || bodyRef->getGeometry() == 0 ) continue;
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* gRef = bodyRef->getGeometry();
        if ( (gRef != NULL && gRef->instanceOf(Solid::CLASS)) ) {
            processBrep(bodyRef, proj, outLineSetRef, cameraRef);
        }
        else {
            TriangleMeshGroup mg;
            if ( GeometryTriangulator::exportToTriangleMeshGroup(gRef, mg) ) {
                processTriangleMeshGroup(&mg, bodyRef, proj, outLineSetRef, cameraRef);
            }
        }
    }
}
