#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"

#include <float.h>
#include <stdio.h>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobComponent.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/ImplicitSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/processing/BezierPatchTessellator.h"
#include "vsdk/toolkit/processing/SolidBoundaryTessellator.h"

const double GeometryTessellator::INFINITE_PLANE_SIZE = 20.0;

//= Dispatch ===============================================================

String GeometryTessellator::meshKey(Geometry* geometry)
{
    if ( geometry != NULL && geometry->instanceOf(Cone::CLASS) ) {
        return coneMeshKey((Cone*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(Arrow::CLASS) ) {
        return arrowMeshKey((Arrow*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(Box::CLASS) ) {
        return boxMeshKey((Box*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(Torus::CLASS) ) {
        return torusMeshKey((Torus*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(Tube::CLASS) ) {
        return tubeMeshKey((Tube*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(Prism::CLASS) ) {
        return prismMeshKey((Prism*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(TriangleMesh::CLASS) ) {
        return triangleMeshMeshKey((TriangleMesh*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(QuadMesh::CLASS) ) {
        return quadMeshMeshKey((QuadMesh*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(TriangleStripMesh::CLASS) ) {
        return triangleStripMeshMeshKey((TriangleStripMesh*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(FunctionalExplicitSurface::CLASS) ) {
        return functionalExplicitSurfaceMeshKey((FunctionalExplicitSurface*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(ParametricBiCubicPatch::CLASS) ) {
        return parametricBiCubicPatchMeshKey((ParametricBiCubicPatch*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(SubdividedBezierPatch::CLASS) ) {
        return subdividedBezierPatchMeshKey((SubdividedBezierPatch*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(InfinitePlane::CLASS) ) {
        return infinitePlaneMeshKey((InfinitePlane*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(VoxelVolume::CLASS) ) {
        return voxelVolumeMeshKey((VoxelVolume*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(QuadricSurface::CLASS) ) {
        return quadricSurfaceMeshKey((QuadricSurface*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(ImplicitSolid::CLASS) ) {
        return implicitSolidMeshKey((ImplicitSolid*)geometry);
    }
    if ( geometry != NULL && geometry->instanceOf(HeightFieldSolid::CLASS) ) {
        return heightFieldSolidMeshKey((HeightFieldSolid*)geometry);
    }
    return String();
}

TriangleArrayBuilder::TriangleArrays* GeometryTessellator::tessellate(
    Geometry* geometry, BOOLEAN withTangentFrames)
{
    if ( geometry != NULL && geometry->instanceOf(Cone::CLASS) ) {
        return tessellateCone((Cone*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(Arrow::CLASS) ) {
        return tessellateArrow((Arrow*)geometry, SLICES, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(Box::CLASS) ) {
        return tessellateBox((Box*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(Torus::CLASS) ) {
        return tessellateTorus((Torus*)geometry, TORUS_MAJOR_SEGMENTS, TORUS_MINOR_SEGMENTS,
            withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(Tube::CLASS) ) {
        return tessellateTube((Tube*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(Prism::CLASS) ) {
        return tessellatePrism((Prism*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(TriangleMesh::CLASS) ) {
        return tessellateTriangleMesh((TriangleMesh*)geometry,
            ((TriangleMesh*)geometry)->isDoubleSided(), withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(QuadMesh::CLASS) ) {
        return tessellateQuadMesh((QuadMesh*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(TriangleStripMesh::CLASS) ) {
        return tessellateTriangleStripMesh((TriangleStripMesh*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(FunctionalExplicitSurface::CLASS) ) {
        return tessellateFunctionalExplicitSurface((FunctionalExplicitSurface*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(ParametricBiCubicPatch::CLASS) ) {
        return tessellateParametricBiCubicPatch((ParametricBiCubicPatch*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(SubdividedBezierPatch::CLASS) ) {
        return tessellateSubdividedBezierPatch((SubdividedBezierPatch*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(InfinitePlane::CLASS) ) {
        return tessellateInfinitePlane((InfinitePlane*)geometry, withTangentFrames);
    }
    if ( geometry != NULL && geometry->instanceOf(VoxelVolume::CLASS) ) {
        return tessellateVoxelVolume((VoxelVolume*)geometry, withTangentFrames);
    }
    if ( geometry != NULL &&
         (geometry->instanceOf(QuadricSurface::CLASS) ||
          geometry->instanceOf(ImplicitSolid::CLASS) ||
          geometry->instanceOf(HeightFieldSolid::CLASS)) ) {
        return tessellateSolidBoundary(geometry, withTangentFrames);
    }
    return NULL;
}

/** Exact text of a number, as Java writes it */
String GeometryTessellator::keyOf(double value)
{
    return Double::toString(value);
}

/** Exact text of the coordinates, separated by commas */
String GeometryTessellator::keyOf(const Vector3Dd& v)
{
    return keyOf(v.x()) + "," + keyOf(v.y()) + "," + keyOf(v.z());
}

/** C++ counterpart of Java's `System.identityHashCode` in a key */
String GeometryTessellator::identityOf(const void* object)
{
    char text[32];

    snprintf(text, sizeof(text), "%p", object);
    return String(text);
}

TriangleArrayBuilder::TriangleArrays* GeometryTessellator::newArrays(
    const TriangleArrayBuilder& builder)
{
    return new TriangleArrayBuilder::TriangleArrays(builder.buildArrays());
}

//= Volumes ================================================================

String GeometryTessellator::coneMeshKey(const Cone* cone)
{
    return String("cone/") + keyOf(cone->getBottomRadius()) + "/" +
        keyOf(cone->getTopRadius()) + "/" + keyOf(cone->getHeight());
}

TriangleArrayBuilder::TriangleArrays* GeometryTessellator::tessellateCone(
    const Cone* cone, BOOLEAN withTangentFrames)
{
    double r1 = cone->getBottomRadius();
    double r2 = cone->getTopRadius();
    double h = cone->getHeight();
    TriangleArrayBuilder builder(
        Math::max(Math::max(r1, r2), h), withTangentFrames);

    builder.addFrustum(0, r1, h, r2, SLICES);
    builder.addDisk(0, 0, r1, FALSE, SLICES);
    if ( r2 > 0.0 ) {
        builder.addDisk(h, 0, r2, TRUE, SLICES);
    }
    return newArrays(builder);
}

String GeometryTessellator::arrowMeshKey(const Arrow* arrow)
{
    return String("arrow/") + keyOf(arrow->getBaseLength()) + "/" +
        keyOf(arrow->getHeadLength()) + "/" + keyOf(arrow->getBaseRadius()) +
        "/" + keyOf(arrow->getHeadRadius());
}

TriangleArrayBuilder::TriangleArrays* GeometryTessellator::tessellateArrow(
    const Arrow* arrow, int slices, BOOLEAN withTangentFrames)
{
    double h1 = arrow->getBaseLength();
    double h2 = arrow->getHeadLength();
    double r1 = arrow->getBaseRadius();
    double r2 = arrow->getHeadRadius();
    TriangleArrayBuilder builder(h1 + h2, withTangentFrames);

    builder.addFrustum(0, r1, h1, r1, slices);
    builder.addDisk(0, 0, r1, FALSE, slices);
    builder.addFrustum(h1, r2, h1 + h2, 0, slices);
    builder.addDisk(h1, r1, r2, FALSE, slices);
    return newArrays(builder);
}

/**
C++ port note: keyed by both corners of the box, as a C++ box may be off
center.
*/
String GeometryTessellator::boxMeshKey(const Box* box)
{
    const Vector3Dd* bounds = box->getRawBounds();
    return String("box/") + keyOf(bounds[0].x()) + "/" +
        keyOf(bounds[0].y()) + "/" + keyOf(bounds[0].z()) + "/" +
        keyOf(bounds[1].x()) + "/" + keyOf(bounds[1].y()) + "/" +
        keyOf(bounds[1].z());
}

TriangleArrayBuilder::TriangleArrays* GeometryTessellator::tessellateBox(
    const Box* box, BOOLEAN withTangentFrames)
{
    Vector3Dd size = box->getSize();
    const Vector3Dd* bounds = box->getRawBounds();
    const double x0 = bounds[0].x(), y0 = bounds[0].y(), z0 = bounds[0].z();
    const double x1 = bounds[1].x(), y1 = bounds[1].y(), z1 = bounds[1].z();
    TriangleArrayBuilder builder(Math::max(size.x(),
        Math::max(size.y(), size.z())), withTangentFrames);

    // Each face is given counterclockwise seen from outside
    addBoxFace(builder, Vector3Dd(0, 0, -1),
        Vector3Dd(x0, y0, z0), Vector3Dd(x0, y1, z0),
        Vector3Dd(x1, y1, z0), Vector3Dd(x1, y0, z0));
    addBoxFace(builder, Vector3Dd(0, 0, 1),
        Vector3Dd(x0, y0, z1), Vector3Dd(x1, y0, z1),
        Vector3Dd(x1, y1, z1), Vector3Dd(x0, y1, z1));
    addBoxFace(builder, Vector3Dd(0, -1, 0),
        Vector3Dd(x0, y0, z1), Vector3Dd(x0, y0, z0),
        Vector3Dd(x1, y0, z0), Vector3Dd(x1, y0, z1));
    addBoxFace(builder, Vector3Dd(-1, 0, 0),
        Vector3Dd(x0, y1, z1), Vector3Dd(x0, y1, z0),
        Vector3Dd(x0, y0, z0), Vector3Dd(x0, y0, z1));
    addBoxFace(builder, Vector3Dd(0, 1, 0),
        Vector3Dd(x1, y1, z1), Vector3Dd(x1, y1, z0),
        Vector3Dd(x0, y1, z0), Vector3Dd(x0, y1, z1));
    addBoxFace(builder, Vector3Dd(1, 0, 0),
        Vector3Dd(x1, y0, z1), Vector3Dd(x1, y0, z0),
        Vector3Dd(x1, y1, z0), Vector3Dd(x1, y1, z1));
    return newArrays(builder);
}

/**
Adds a face whose vertices are given in the order upper left, lower left,
lower right, upper right as seen from outside (the Jogl2 texture layout),
and which is wound so its front side looks outside.
*/
void GeometryTessellator::addBoxFace(TriangleArrayBuilder& builder,
    const Vector3Dd& n, const Vector3Dd& a, const Vector3Dd& b,
    const Vector3Dd& c, const Vector3Dd& d)
{
    Vector3Dd winding = b.subtract(a).crossProduct(c.subtract(b));

    if ( winding.dotProduct(n) >= 0 ) {
        builder.addQuad(a, n, 0, 1, b, n, 0, 0, c, n, 1, 0, d, n, 1, 1);
    }
    else {
        builder.addQuad(d, n, 1, 1, c, n, 1, 0, b, n, 0, 0, a, n, 0, 1);
    }
}

String GeometryTessellator::torusMeshKey(const Torus* torus)
{
    return String("torus/") + keyOf(torus->getMajorRadius()) + "/" +
        keyOf(torus->getMinorRadius());
}

TriangleArrayBuilder::TriangleArrays* GeometryTessellator::tessellateTorus(
    const Torus* torus, int majorSegments, int minorSegments,
    BOOLEAN withTangentFrames)
{
    double bigR = torus->getMajorRadius();
    double smallR = torus->getMinorRadius();
    TriangleArrayBuilder builder(bigR + smallR, withTangentFrames);
    int nw = majorSegments;
    int nv = minorSegments;

    for ( int i = 0; i < nw; i++ ) {
        double w0 = 2 * Math::PI * i / nw;
        double w1 = 2 * Math::PI * (i + 1) / nw;

        for ( int j = 0; j < nv; j++ ) {
            double v0 = 2 * Math::PI * j / nv;
            double v1 = 2 * Math::PI * (j + 1) / nv;

            builder.addQuad(
                torusPoint(bigR, smallR, w0, v0), torusNormal(w0, v0),
                (double)i / nw, (double)j / nv,
                torusPoint(bigR, smallR, w1, v0), torusNormal(w1, v0),
                (double)(i + 1) / nw, (double)j / nv,
                torusPoint(bigR, smallR, w1, v1), torusNormal(w1, v1),
                (double)(i + 1) / nw, (double)(j + 1) / nv,
                torusPoint(bigR, smallR, w0, v1), torusNormal(w0, v1),
                (double)i / nw, (double)(j + 1) / nv);
        }
    }
    return newArrays(builder);
}

Vector3Dd GeometryTessellator::torusPoint(double bigR, double smallR,
                                         double w, double v)
{
    return Vector3Dd(
        (bigR + smallR * Math::cos(v)) * Math::cos(w),
        (bigR + smallR * Math::cos(v)) * Math::sin(w),
        smallR * Math::sin(v));
}

Vector3Dd GeometryTessellator::torusNormal(double w, double v)
{
    return Vector3Dd(Math::cos(v) * Math::cos(w),
        Math::cos(v) * Math::sin(w), Math::sin(v));
}

String GeometryTessellator::tubeMeshKey(const Tube* tube)
{
    return String("tube/") + keyOf(tube->getInternalRadius()) + "/" +
        keyOf(tube->getExternalRadius()) + "/" + keyOf(tube->getHeight());
}

TriangleArrayBuilder::TriangleArrays* GeometryTessellator::tessellateTube(
    const Tube* tube, BOOLEAN withTangentFrames)
{
    double ri = tube->getInternalRadius();
    double re = tube->getExternalRadius();
    double h = tube->getHeight();
    TriangleArrayBuilder builder(Math::max(re, h), withTangentFrames);

    if ( tube->isWasher() ) {
        builder.addDisk(0, ri, re, TRUE, SLICES);
        builder.setDoubleSided(TRUE);
        return newArrays(builder);
    }
    builder.addFrustum(0, re, h, re, SLICES);
    if ( ri > 0.0 ) {
        addTubeInternalWall(builder, ri, h);
    }
    builder.addDisk(0, ri, re, FALSE, SLICES);
    builder.addDisk(h, ri, re, TRUE, SLICES);
    return newArrays(builder);
}

/**
The internal wall faces the axis: its quads go clockwise seen from
outside the hole, with normals pointing to the axis.
*/
void GeometryTessellator::addTubeInternalWall(TriangleArrayBuilder& builder,
                                              double r, double h)
{
    for ( int i = 0; i < SLICES; i++ ) {
        double a0 = 2 * Math::PI * i / SLICES;
        double a1 = 2 * Math::PI * (i + 1) / SLICES;
        double c0 = Math::cos(a0);
        double s0 = Math::sin(a0);
        double c1 = Math::cos(a1);
        double s1 = Math::sin(a1);
        Vector3Dd n0(-c0, -s0, 0);
        Vector3Dd n1(-c1, -s1, 0);
        double u0 = (double)i / SLICES;
        double u1 = (double)(i + 1) / SLICES;

        builder.addQuad(
            Vector3Dd(r * c1, r * s1, 0), n1, u1, 0,
            Vector3Dd(r * c0, r * s0, 0), n0, u0, 0,
            Vector3Dd(r * c0, r * s0, h), n0, u0, 1,
            Vector3Dd(r * c1, r * s1, h), n1, u1, 1);
    }
}

String GeometryTessellator::prismMeshKey(const Prism* prism)
{
    const ArrayList<Vector2Dd>& base = prism->getBase();
    String key = String("prism/") + keyOf(prism->getHeight()) +
        "/" + String::valueOf((long)base.size());

    for ( long i = 0; i < base.size(); i++ ) {
        key = key + "/" + keyOf(base.get(i).x()) + "/" + keyOf(base.get(i).y());
    }
    return key;
}

TriangleArrayBuilder::TriangleArrays* GeometryTessellator::tessellatePrism(
    const Prism* prism, BOOLEAN withTangentFrames)
{
    ArrayList<int> triangles;
    if ( !prism->hasValidParameters() ||
         prism->triangulateBase(triangles) <= 0 ) {
        return NULL;
    }
    const ArrayList<Vector2Dd>& base = prism->getBase();
    long n = base.size();
    double h = prism->getHeight();
    double r = prism->getCircumradius();
    TriangleArrayBuilder builder(Math::max(2 * r, h),
        withTangentFrames);

    // Texture coordinates as `Prism::doExtraInformation`: the caps are
    // mapped from the box of the base, the walls around the perimeter
    double minX = base.get(0).x();
    double minY = base.get(0).y();
    double maxX = minX;
    double maxY = minY;
    long i;
    for ( i = 1; i < n; i++ ) {
        minX = Math::min(minX, base.get(i).x());
        minY = Math::min(minY, base.get(i).y());
        maxX = Math::max(maxX, base.get(i).x());
        maxY = Math::max(maxY, base.get(i).y());
    }
    double width = maxX - minX;
    double depth = maxY - minY;

    //- Walls: the base is counterclockwise, the exterior on the right ---
    for ( i = 0; i < n; i++ ) {
        const Vector2Dd& a = base.get(i);
        const Vector2Dd& b = base.get((i + 1) % n);
        double ex = b.x() - a.x();
        double ey = b.y() - a.y();
        double length = Math::sqrt(ex * ex + ey * ey);
        Vector3Dd normal(ey / length, -ex / length, 0);
        double u0 = ((double)i) / ((double)n);
        double u1 = ((double)(i + 1)) / ((double)n);
        builder.addQuad(
            Vector3Dd(a.x(), a.y(), 0), normal, u0, 0,
            Vector3Dd(b.x(), b.y(), 0), normal, u1, 0,
            Vector3Dd(b.x(), b.y(), h), normal, u1, 1,
            Vector3Dd(a.x(), a.y(), h), normal, u0, 1);
    }

    //- Caps -------------------------------------------------------------
    Vector3Dd up(0, 0, 1);
    Vector3Dd down(0, 0, -1);
    for ( i = 0; i < triangles.size(); i += 3 ) {
        const Vector2Dd& a = base.get(triangles.get(i));
        const Vector2Dd& b = base.get(triangles.get(i + 1));
        const Vector2Dd& c = base.get(triangles.get(i + 2));
        double ua = (a.x() - minX) / width;
        double va = (a.y() - minY) / depth;
        double ub = (b.x() - minX) / width;
        double vb = (b.y() - minY) / depth;
        double uc = (c.x() - minX) / width;
        double vc = (c.y() - minY) / depth;
        builder.addTriangle(
            Vector3Dd(a.x(), a.y(), h), up, ua, va,
            Vector3Dd(b.x(), b.y(), h), up, ub, vb,
            Vector3Dd(c.x(), c.y(), h), up, uc, vc);
        builder.addTriangle(
            Vector3Dd(a.x(), a.y(), 0), down, ua, va,
            Vector3Dd(c.x(), c.y(), 0), down, uc, vc,
            Vector3Dd(b.x(), b.y(), 0), down, ub, vb);
    }
    return newArrays(builder);
}

String GeometryTessellator::voxelVolumeMeshKey(
    const VoxelVolume* volume)
{
    return String("voxelvolume/") + identityOf(volume) + "/" +
        String::valueOf(volume->getThreshold());
}

TriangleArrayBuilder::TriangleArrays*
GeometryTessellator::tessellateVoxelVolume(const VoxelVolume* volume,
                                           BOOLEAN withTangentFrames)
{
    int size[3] = { volume->getXSize(), volume->getYSize(),
                    volume->getZSize() };
    double step[3] = { 2.0 / size[0], 2.0 / size[1], 2.0 / size[2] };
    TriangleArrayBuilder builder(2.0, withTangentFrames);
    int faceCount = 0;

    for ( int z = 0; z < size[2]; z++ ) {
        for ( int y = 0; y < size[1]; y++ ) {
            for ( int x = 0; x < size[0]; x++ ) {
                if ( !volume->isFilled(x, y, z) ) {
                    continue;
                }
                int cell[3] = { x, y, z };
                for ( int axis = 0; axis < 3; axis++ ) {
                    for ( int side = -1; side <= 1; side += 2 ) {
                        int neighbor[3] = { x, y, z };
                        neighbor[axis] += side;
                        if ( !volume->isFilled(neighbor[0], neighbor[1],
                                 neighbor[2]) ) {
                            addVoxelFace(builder, cell, step, axis,
                                side > 0);
                            faceCount++;
                        }
                    }
                }
            }
        }
    }
    if ( faceCount == 0 ) {
        return NULL;
    }
    return newArrays(builder);
}

/**
Adds the face of a voxel perpendicular to an axis (0: x, 1: y, 2: z),
on its positive side or not, counterclockwise seen from outside.
*/
void GeometryTessellator::addVoxelFace(TriangleArrayBuilder& builder,
    const int cell[3], const double step[3], int axis, BOOLEAN positive)
{
    // The other two axes, in cyclic order, so u x v points along +axis
    int uAxis = (axis + 1) % 3;
    int vAxis = (axis + 2) % 3;
    double base[3];
    double u[3] = { 0, 0, 0 };
    double v[3] = { 0, 0, 0 };
    double n[3] = { 0, 0, 0 };

    for ( int i = 0; i < 3; i++ ) {
        base[i] = cell[i] * step[i] - 1;
    }
    if ( positive ) {
        base[axis] += step[axis];
    }
    u[uAxis] = step[uAxis];
    v[vAxis] = step[vAxis];
    n[axis] = positive ? 1 : -1;

    Vector3Dd p0(base[0], base[1], base[2]);
    Vector3Dd p1(base[0] + u[0], base[1] + u[1], base[2] + u[2]);
    Vector3Dd p2(base[0] + u[0] + v[0], base[1] + u[1] + v[1],
        base[2] + u[2] + v[2]);
    Vector3Dd p3(base[0] + v[0], base[1] + v[1], base[2] + v[2]);
    Vector3Dd normal(n[0], n[1], n[2]);

    if ( positive ) {
        builder.addQuad(p0, normal, 0, 0, p1, normal, 1, 0,
            p2, normal, 1, 1, p3, normal, 0, 1);
    }
    else {
        builder.addQuad(p0, normal, 0, 0, p3, normal, 0, 1,
            p2, normal, 1, 1, p1, normal, 1, 0);
    }
}

String GeometryTessellator::quadricSurfaceMeshKey(
    const QuadricSurface* quadric)
{
    return String("quadric/") + keyOf(quadric->squareCoefficients()) +
        "/" + keyOf(quadric->mixedCoefficients()) + "/" +
        keyOf(quadric->linearCoefficients()) + "/" +
        keyOf(quadric->constantCoefficient()) + "/" +
        String::valueOf(SOLID_BOUNDARY_RESOLUTION);
}

String GeometryTessellator::implicitSolidMeshKey(ImplicitSolid* solid)
{
    if ( solid->instanceOf(BlobSolid::CLASS) ) {
        BlobSolid* b = (BlobSolid*)solid;
        String key = String("blob/") + keyOf(b->getThreshold());
        for ( long i = 0; i < b->getComponentCount(); i++ ) {
            const BlobComponent& c = b->getComponent(i);
            key = key + "/" + keyOf(c.getCenter()) + "/" +
                keyOf(c.getRadius()) + "/" + keyOf(c.getStrength());
        }
        return key + "/" + String::valueOf(SOLID_BOUNDARY_RESOLUTION);
    }
    if ( solid->instanceOf(PolynomialSurface::CLASS) ) {
        PolynomialSurface* p = (PolynomialSurface*)solid;
        // C++ port note: Java's `Arrays.toString` of every coefficient
        String key = String("polynomial/") +
            String::valueOf(p->getOrder()) + "/[";
        for ( int i = 0; i < PolynomialSurface::MAXIMUM_TERMS; i++ ) {
            if ( i > 0 ) {
                key = key + ", ";
            }
            key = key + keyOf(p->getCoefficients()[i]);
        }
        return key + "]/" + String::valueOf(SOLID_BOUNDARY_RESOLUTION);
    }
    return String("tessellatedsolid/") + identityOf(solid) + "/" +
        String::valueOf(SOLID_BOUNDARY_RESOLUTION);
}

String GeometryTessellator::heightFieldSolidMeshKey(
    const HeightFieldSolid* solid)
{
    return String("tessellatedsolid/") + identityOf(solid) + "/" +
        String::valueOf(SOLID_BOUNDARY_RESOLUTION);
}

TriangleArrayBuilder::TriangleArrays*
GeometryTessellator::tessellateSolidBoundary(Geometry* geometry,
                                             BOOLEAN withTangentFrames)
{
    GeometryBounds bounds;
    geometry->getBounds(bounds);
    if ( bounds.getKind() == GeometryBounds::Kind::Unbounded ) {
        double c = ImplicitSolid::DEFAULT_CLIPPING_HALF_SIZE;
        bounds.setFinite(Vector3Dd(-c, -c, -c), Vector3Dd(c, c, c));
    }
    if ( bounds.getKind() != GeometryBounds::Kind::Finite ) {
        return NULL;
    }
    SimpleBody body;
    body.setGeometryReference(geometry);
    SolidBoundaryTessellationReport report;
    double minmax[6] = {
        bounds.getMinimum().x(), bounds.getMinimum().y(),
        bounds.getMinimum().z(), bounds.getMaximum().x(),
        bounds.getMaximum().y(), bounds.getMaximum().z()};
    double size = TriangleArrayBuilder::characteristicSize(minmax);
    // The margin keeps the extreme points of the solid inside the region
    TriangleMesh* mesh = SolidBoundaryTessellator::tessellate(body,
        bounds.inflated(1e-3 * size), SOLID_BOUNDARY_RESOLUTION, report);
    if ( mesh == NULL ) {
        return NULL;
    }
    TriangleArrayBuilder::TriangleArrays* arrays =
        tessellateTriangleMesh(mesh, mesh->isDoubleSided(), withTangentFrames);
    delete mesh;
    return arrays;
}

//= Surfaces ===============================================================

/**
C++ port note: also keyed by its sizes, as a mesh may be replaced by
another one at the same address.
*/
String GeometryTessellator::triangleMeshMeshKey(TriangleMesh* mesh)
{
    return String("trianglemesh/") + identityOf(mesh) + "/" +
        String::valueOf(mesh->getNumVertices()) + "/" +
        String::valueOf(mesh->getNumTriangles());
}

TriangleArrayBuilder::TriangleArrays*
GeometryTessellator::tessellateTriangleMesh(TriangleMesh* mesh,
                                            BOOLEAN doubleSided,
                                            BOOLEAN withTangentFrames)
{
    if ( mesh->getVertexPositions().size() == 0 ||
         mesh->getTriangleIndexes().size() == 0 ) {
        return NULL;
    }
    double* minmax = mesh->getMinMax();
    TriangleArrayBuilder builder(
        TriangleArrayBuilder::characteristicSize(minmax), withTangentFrames);
    delete[] minmax;
    ArrayList<double>& p = mesh->getVertexPositions();
    ArrayList<double>& n = mesh->getVertexNormals();
    ArrayList<double>& uv = mesh->getVertexUvs();
    ArrayList<int>& idx = mesh->getTriangleIndexes();

    builder.setDoubleSided(doubleSided);
    for ( long t = 0; t + 2 < idx.size(); t += 3 ) {
        Vector3Dd pos[3];
        Vector3Dd nor[3];
        double u[3] = { 0, 0, 0 };
        double v[3] = { 0, 0, 0 };

        for ( int k = 0; k < 3; k++ ) {
            long i = idx.get(t + k);
            pos[k] = Vector3Dd(p.get(3 * i), p.get(3 * i + 1),
                p.get(3 * i + 2));
            nor[k] = n.size() >= 3 * i + 3 ?
                Vector3Dd(n.get(3 * i), n.get(3 * i + 1), n.get(3 * i + 2)) :
                Vector3Dd(0, 0, 1);
            if ( uv.size() >= 2 * i + 2 ) {
                u[k] = uv.get(2 * i);
                v[k] = uv.get(2 * i + 1);
            }
        }
        builder.addTriangle(pos[0], nor[0], u[0], v[0], pos[1], nor[1],
            u[1], v[1], pos[2], nor[2], u[2], v[2]);
    }
    return newArrays(builder);
}

String GeometryTessellator::quadMeshMeshKey(const QuadMesh* mesh)
{
    return String("quadmesh/") + identityOf(mesh);
}

TriangleArrayBuilder::TriangleArrays* GeometryTessellator::tessellateQuadMesh(
    QuadMesh* mesh, BOOLEAN withTangentFrames)
{
    ArrayList<double>& p = mesh->getVertexPositions();
    ArrayList<double>& n = mesh->getVertexNormals();
    ArrayList<double>& uv = mesh->getVertexUvs();
    ArrayList<int>& idx = mesh->getQuadIndices();
    long numVertices = p.size() / 3;

    if ( p.size() == 0 || idx.size() == 0 || mesh->getNumQuads() <= 0 ) {
        return NULL;
    }
    double* minmax = mesh->getMinMax();
    TriangleArrayBuilder builder(
        TriangleArrayBuilder::characteristicSize(minmax), withTangentFrames);
    delete[] minmax;
    builder.setDoubleSided(TRUE);
    for ( long q = 0; q < mesh->getNumQuads() && 4 * q + 3 < idx.size();
          q++ ) {
        Vector3Dd pos[4];
        Vector3Dd nor[4];
        BOOLEAN hasNormal[4] = { FALSE, FALSE, FALSE, FALSE };
        double u[4] = { 0, 0, 0, 0 };
        double v[4] = { 0, 0, 0, 0 };
        BOOLEAN valid = TRUE;

        int k;
        for ( k = 0; k < 4; k++ ) {
            long i = idx.get(4 * q + k);
            if ( i < 0 || i >= numVertices ) {
                valid = FALSE;
                break;
            }
            pos[k] = Vector3Dd(p.get(3 * i), p.get(3 * i + 1),
                p.get(3 * i + 2));
            hasNormal[k] = n.size() >= 3 * i + 3;
            if ( hasNormal[k] ) {
                nor[k] = Vector3Dd(n.get(3 * i), n.get(3 * i + 1),
                    n.get(3 * i + 2));
            }
            if ( uv.size() >= 2 * i + 2 ) {
                u[k] = uv.get(2 * i);
                v[k] = uv.get(2 * i + 1);
            }
        }
        if ( !valid ) {
            continue;
        }
        // Normal of the quad: cross product of its diagonals
        Vector3Dd face = pos[2].subtract(pos[0]).crossProduct(
            pos[3].subtract(pos[1]));
        if ( !(face.length() > 0) ) {
            face = Vector3Dd(0, 0, 1);
        }
        for ( k = 0; k < 4; k++ ) {
            if ( !hasNormal[k] || !(nor[k].length() > 0) ) {
                nor[k] = face;
            }
        }
        builder.addQuad(pos[0], nor[0], u[0], v[0], pos[1], nor[1], u[1],
            v[1], pos[2], nor[2], u[2], v[2], pos[3], nor[3], u[3], v[3]);
    }
    return newArrays(builder);
}

String GeometryTessellator::triangleStripMeshMeshKey(
    const TriangleStripMesh* strips)
{
    return String("trianglestripmesh/") + identityOf(strips);
}

TriangleArrayBuilder::TriangleArrays*
GeometryTessellator::tessellateTriangleStripMesh(TriangleStripMesh* strips,
                                                 BOOLEAN withTangentFrames)
{
    TriangleMesh* mesh = strips->exportToTriangleMesh();
    if ( mesh == NULL || mesh->getNumTriangles() <= 0 ) {
        delete mesh;
        return NULL;
    }
    ArrayList<double>& p = mesh->getVertexPositions();
    ArrayList<int>& idx = mesh->getTriangleIndexes();
    double* minmax = strips->getMinMax();
    TriangleArrayBuilder builder(
        TriangleArrayBuilder::characteristicSize(minmax), withTangentFrames);
    delete[] minmax;
    builder.setDoubleSided(TRUE);
    for ( long t = 0; t + 2 < idx.size(); t += 3 ) {
        Vector3Dd pos[3];
        Vector3Dd nor[3];

        int k;
        for ( k = 0; k < 3; k++ ) {
            int i = idx.get(t + k);
            pos[k] = Vector3Dd(p.get(3 * i), p.get(3 * i + 1),
                p.get(3 * i + 2));
            nor[k] = strips->getVertexAt(i).normal;
        }
        Vector3Dd face = pos[1].subtract(pos[0]).crossProduct(
            pos[2].subtract(pos[0]));
        if ( !(face.length() > 0) ) {
            continue;
        }
        for ( k = 0; k < 3; k++ ) {
            if ( !(nor[k].length() > 0) ) {
                nor[k] = face;
            }
        }
        builder.addTriangle(pos[0], nor[0], 0, 0, pos[1], nor[1], 0, 0,
            pos[2], nor[2], 0, 0);
    }
    delete mesh;
    return newArrays(builder);
}

/**
C++ port note: keyed by the bounds, tessellation hints and expression of
the surface, which give its internal mesh.
*/
String GeometryTessellator::functionalExplicitSurfaceMeshKey(
    const FunctionalExplicitSurface* surface)
{
    return String("functionalexplicitsurface/") +
        keyOf(surface->getMinXBound()) + "/" +
        keyOf(surface->getMinYBound()) + "/" +
        keyOf(surface->getMinZBound()) + "/" +
        keyOf(surface->getMaxXBound()) + "/" +
        keyOf(surface->getMaxYBound()) + "/" +
        keyOf(surface->getMaxZBound()) + "/" +
        String::valueOf(surface->getTesselationHintX()) + "/" +
        String::valueOf(surface->getTesselationHintY()) + "/" +
        surface->getFunctionExpression();
}

TriangleArrayBuilder::TriangleArrays*
GeometryTessellator::tessellateFunctionalExplicitSurface(
    const FunctionalExplicitSurface* surface, BOOLEAN withTangentFrames)
{
    TriangleMesh* mesh = surface->getInternalTriangleMesh();
    if ( mesh == NULL ) {
        return NULL;
    }
    ArrayList<double>& p = mesh->getVertexPositions();
    ArrayList<double>& n = mesh->getVertexNormals();
    ArrayList<int>& idx = mesh->getTriangleIndexes();
    if ( p.size() == 0 || idx.size() < 3 ) {
        return NULL;
    }
    double sizeX = surface->getMaxXBound() - surface->getMinXBound();
    double sizeY = surface->getMaxYBound() - surface->getMinYBound();
    double sizeZ = surface->getMaxZBound() - surface->getMinZBound();
    TriangleArrayBuilder builder(Math::max(Math::abs(sizeX),
        Math::max(Math::abs(sizeY), Math::abs(sizeZ))),
        withTangentFrames);
    Vector3Dd pos[3];
    Vector3Dd nor[3];
    BOOLEAN hasNormal[3];
    double u[3];
    double v[3];

    builder.setDoubleSided(TRUE);
    for ( long t = 0; t + 2 < idx.size(); t += 3 ) {
        int k;
        for ( k = 0; k < 3; k++ ) {
            long i = idx.get(t + k);

            pos[k] = Vector3Dd(p.get(3 * i), p.get(3 * i + 1),
                p.get(3 * i + 2));
            hasNormal[k] = n.size() >= 3 * i + 3;
            if ( hasNormal[k] ) {
                nor[k] = Vector3Dd(n.get(3 * i), n.get(3 * i + 1),
                    n.get(3 * i + 2));
            }
            u[k] = sizeX != 0 ?
                (pos[k].x() - surface->getMinXBound()) / sizeX : 0;
            v[k] = sizeY != 0 ?
                (pos[k].y() - surface->getMinYBound()) / sizeY : 0;
        }
        Vector3Dd face = pos[1].subtract(pos[0]).crossProduct(
            pos[2].subtract(pos[0]));

        if ( face.length() < 1e-15 ) {
            continue;
        }
        for ( k = 0; k < 3; k++ ) {
            if ( !hasNormal[k] || !(nor[k].length() > 1e-12) ) {
                nor[k] = face;
            }
        }
        // The front side is the one the normals point to
        if ( nor[0].add(nor[1]).add(nor[2]).dotProduct(face) >= 0 ) {
            builder.addTriangle(pos[0], nor[0], u[0], v[0], pos[1], nor[1],
                u[1], v[1], pos[2], nor[2], u[2], v[2]);
        }
        else {
            builder.addTriangle(pos[2], nor[2], u[2], v[2], pos[1], nor[1],
                u[1], v[1], pos[0], nor[0], u[0], v[0]);
        }
    }
    return newArrays(builder);
}

/**
C++ port note: the hash codes of the geometry matrices of Java are a
weighted sum of their elements.
*/
String GeometryTessellator::parametricBiCubicPatchMeshKey(
    const ParametricBiCubicPatch* patch)
{
    double hash = 0;
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            hash += (i * 4 + j + 1) * (patch->getGeometryMatrixX().get(i, j) +
                3 * patch->getGeometryMatrixY().get(i, j) +
                7 * patch->getGeometryMatrixZ().get(i, j));
        }
    }
    return String("parametricbicubicpatch/") + identityOf(patch) + "/" +
        String::valueOf(patch->getType()) + "/" +
        String::valueOf(patch->getApproximationSteps()) + "/" +
        keyOf(hash);
}

TriangleArrayBuilder::TriangleArrays*
GeometryTessellator::tessellateParametricBiCubicPatch(
    ParametricBiCubicPatch* patch, BOOLEAN withTangentFrames)
{
    int steps = Math::max(1, patch->getApproximationSteps());
    int n = steps + 1;
    ArrayList<Vector3Dd> points =
        Collections<Vector3Dd>::nCopies((long)n * n, Vector3Dd());
    ArrayList<Vector3Dd> normals =
        Collections<Vector3Dd>::nCopies((long)n * n, Vector3Dd());

    int i;
    for ( i = 0; i < n; i++ ) {
        double s = (double)i / steps;

        for ( int j = 0; j < n; j++ ) {
            double t = (double)j / steps;
            patch->evaluate(points.get((long)i * n + j), s, t);
            normals.get((long)i * n + j) = patch->evaluateNormal(s, t);
        }
    }

    double* minmax = patch->getMinMax();
    TriangleArrayBuilder builder(
        TriangleArrayBuilder::characteristicSize(minmax), withTangentFrames);
    delete[] minmax;

    builder.setDoubleSided(TRUE);
    for ( i = 0; i < steps; i++ ) {
        for ( int j = 0; j < steps; j++ ) {
            addPatchCell(builder, points, normals, i, j, steps);
        }
    }
    return newArrays(builder);
}

/**
Adds the cell between the grid points (i, j) and (i + 1, j + 1). Normals
that the patch can not give (degenerate points, i.e. a corner with null
tangents) are replaced by the normal of the cell, and the cell is wound so
its front side is the one its normals point to.
*/
void GeometryTessellator::addPatchCell(TriangleArrayBuilder& builder,
    const ArrayList<Vector3Dd>& points,
    const ArrayList<Vector3Dd>& normals, int i, int j, int steps)
{
    long n = (long)steps + 1;
    Vector3Dd p00 = points.get(i * n + j);
    Vector3Dd p10 = points.get((i + 1) * n + j);
    Vector3Dd p11 = points.get((i + 1) * n + j + 1);
    Vector3Dd p01 = points.get(i * n + j + 1);
    Vector3Dd face = p11.subtract(p00).crossProduct(p01.subtract(p10));

    if ( !(face.length() > 1e-15) ) {
        return;
    }
    Vector3Dd n00 = validNormal(normals.get(i * n + j), face);
    Vector3Dd n10 = validNormal(normals.get((i + 1) * n + j), face);
    Vector3Dd n11 = validNormal(normals.get((i + 1) * n + j + 1), face);
    Vector3Dd n01 = validNormal(normals.get(i * n + j + 1), face);
    double u0 = (double)i / steps;
    double u1 = (double)(i + 1) / steps;
    double v0 = (double)j / steps;
    double v1 = (double)(j + 1) / steps;
    Vector3Dd average = n00.add(n10).add(n11).add(n01);

    if ( average.dotProduct(face) >= 0 ) {
        builder.addQuad(p00, n00, u0, v0, p10, n10, u1, v0,
            p11, n11, u1, v1, p01, n01, u0, v1);
    }
    else {
        builder.addQuad(p01, n01, u0, v1, p11, n11, u1, v1,
            p10, n10, u1, v0, p00, n00, u0, v0);
    }
}

Vector3Dd GeometryTessellator::validNormal(const Vector3Dd& normal,
                                           const Vector3Dd& fallback)
{
    if ( !(normal.length() > 1e-12) ) {
        return fallback.normalized();
    }
    return normal;
}

String GeometryTessellator::subdividedBezierPatchMeshKey(
    const SubdividedBezierPatch* patch)
{
    return String("subdividedbezierpatch/") + identityOf(patch) + "/" +
        String::valueOf(BEZIER_TESSELLATION_STEPS);
}

TriangleArrayBuilder::TriangleArrays*
GeometryTessellator::tessellateSubdividedBezierPatch(
    const SubdividedBezierPatch* patch, BOOLEAN withTangentFrames)
{
    TriangleMesh* mesh = BezierPatchTessellator::tessellate(*patch,
        BEZIER_TESSELLATION_STEPS, BEZIER_TESSELLATION_STEPS);
    if ( mesh == NULL ) {
        return NULL;
    }
    TriangleArrayBuilder::TriangleArrays* arrays =
        tessellateTriangleMesh(mesh, TRUE, withTangentFrames);
    delete mesh;
    return arrays;
}

String GeometryTessellator::infinitePlaneMeshKey(
    const InfinitePlane* plane)
{
    return String("infiniteplane/") + keyOf(plane->getA()) + "/" +
        keyOf(plane->getB()) + "/" + keyOf(plane->getC()) + "/" +
        keyOf(plane->getD());
}

void GeometryTessellator::calculateInfinitePlaneFrame(
    const InfinitePlane* plane, Vector3Dd outFrame[4])
{
    Vector3Dd n = plane->getNormal();
    double length = Math::sqrt(plane->getA() * plane->getA() +
        plane->getB() * plane->getB() + plane->getC() * plane->getC());
    // The plane is a x + b y + c z + d = 0; (a, b, c) may not be unitary
    Vector3Dd center = n.multiply(length > 0 ? -plane->getD() / length : 0);
    Vector3Dd reference = Math::abs(n.z()) < 0.9 ?
        Vector3Dd(0, 0, 1) : Vector3Dd(1, 0, 0);
    Vector3Dd u = reference.crossProduct(n).normalized();
    Vector3Dd v = n.crossProduct(u).normalized();

    outFrame[0] = center;
    outFrame[1] = u;
    outFrame[2] = v;
    outFrame[3] = n;
}

void GeometryTessellator::calculateInfinitePlaneShownMinMax(
    const InfinitePlane* plane, double outMinMax[6])
{
    Vector3Dd frame[4];
    calculateInfinitePlaneFrame(plane, frame);
    for ( int k = 0; k < 3; k++ ) {
        outMinMax[k] = DBL_MAX;
        outMinMax[k + 3] = -DBL_MAX;
    }
    double h = INFINITE_PLANE_SIZE / 2;

    for ( int i = -1; i <= 1; i += 2 ) {
        for ( int j = -1; j <= 1; j += 2 ) {
            Vector3Dd p = frame[0].add(frame[1].multiply(i * h))
                .add(frame[2].multiply(j * h));
            double c[3] = { p.x(), p.y(), p.z() };

            for ( int k = 0; k < 3; k++ ) {
                outMinMax[k] = Math::min(outMinMax[k], c[k]);
                outMinMax[k + 3] = Math::max(outMinMax[k + 3], c[k]);
            }
        }
    }
}

TriangleArrayBuilder::TriangleArrays*
GeometryTessellator::tessellateInfinitePlane(const InfinitePlane* plane,
                                             BOOLEAN withTangentFrames)
{
    Vector3Dd frame[4];
    calculateInfinitePlaneFrame(plane, frame);
    Vector3Dd center = frame[0];
    Vector3Dd u = frame[1];
    Vector3Dd v = frame[2];
    Vector3Dd n = frame[3];
    int tiles = INFINITE_PLANE_TILES;
    double h = INFINITE_PLANE_SIZE / 2;
    double d = INFINITE_PLANE_SIZE / tiles;
    TriangleArrayBuilder builder(INFINITE_PLANE_SIZE, withTangentFrames);

    builder.setDoubleSided(TRUE);
    for ( int i = 0; i < tiles; i++ ) {
        double a0 = -h + i * d;
        double a1 = a0 + d;

        for ( int j = 0; j < tiles; j++ ) {
            double b0 = -h + j * d;
            double b1 = b0 + d;

            // (u, v, n) is right handed: counterclockwise seen from n
            builder.addQuad(
                center.add(u.multiply(a0)).add(v.multiply(b0)), n,
                (double)i / tiles, (double)j / tiles,
                center.add(u.multiply(a1)).add(v.multiply(b0)), n,
                (double)(i + 1) / tiles, (double)j / tiles,
                center.add(u.multiply(a1)).add(v.multiply(b1)), n,
                (double)(i + 1) / tiles, (double)(j + 1) / tiles,
                center.add(u.multiply(a0)).add(v.multiply(b1)), n,
                (double)i / tiles, (double)(j + 1) / tiles);
        }
    }
    return newArrays(builder);
}
