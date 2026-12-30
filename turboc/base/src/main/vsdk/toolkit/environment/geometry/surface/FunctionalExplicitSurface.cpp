#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpression.h"
#include "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpressionException.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
FunctionalExplicitSurface::FunctionalExplicitSurface(const String& fxy)
    : xyFunction(0), internalTriangleMesh(0)
{
    init(fxy);
}

FunctionalExplicitSurface::~FunctionalExplicitSurface()
{
    if (internalTriangleMesh != 0) delete internalTriangleMesh;
    delete xyFunction;
}

void FunctionalExplicitSurface::init(const String& fxy)
{
    functionExpression = fxy;
    delete xyFunction;
    xyFunction = new AlgebraicExpression();
    try {
        xyFunction->setExpression(fxy);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (const AlgebraicExpressionException& e) {
        Logger::reportMessage("FunctionalExplicitSurface", Logger::WARNING,
            "constructor",
            String("Cannot create algebraic expression for \"") + fxy +
            "\":\n" + e.getMessage());
        try {
            xyFunction->setExpression("0");
        }
        catch (const AlgebraicExpressionException& e2) {
            Logger::reportMessage("FunctionalExplicitSurface", Logger::FATAL_ERROR,
                "constructor",
                String("So bad. Something is wrong with algebraic expressions!:\n") +
                e2.getMessage());
        }
    }
#endif
    minXBound = minYBound = minZBound = -1.0;
    maxXBound = maxYBound = maxZBound = 1.0;
    tesselationHintX = 10;
    tesselationHintY = 10;
    updateInternalGeometry();
}

String FunctionalExplicitSurface::getFunctionExpression() const { return functionExpression; }

void FunctionalExplicitSurface::setBounds(double minXBound, double minYBound, double minZBound,
                                          double maxXBound, double maxYBound, double maxZBound)
{
    this->minXBound = minXBound; this->minYBound = minYBound; this->minZBound = minZBound;
    this->maxXBound = maxXBound; this->maxYBound = maxYBound; this->maxZBound = maxZBound;
    updateInternalGeometry();
}

void FunctionalExplicitSurface::setTesselationHint(int tesx, int tesy) { tesselationHintX = tesx; tesselationHintY = tesy; updateInternalGeometry(); }
int FunctionalExplicitSurface::getTesselationHintX() const { return tesselationHintX; }
int FunctionalExplicitSurface::getTesselationHintY() const { return tesselationHintY; }
double FunctionalExplicitSurface::getMinXBound() const { return minXBound; }
double FunctionalExplicitSurface::getMinYBound() const { return minYBound; }
double FunctionalExplicitSurface::getMinZBound() const { return minZBound; }
double FunctionalExplicitSurface::getMaxXBound() const { return maxXBound; }
double FunctionalExplicitSurface::getMaxYBound() const { return maxYBound; }
double FunctionalExplicitSurface::getMaxZBound() const { return maxZBound; }

int FunctionalExplicitSurface::coord(int tesselationHintX, int, int ix, int iy) { return ((tesselationHintX+1)*iy) + ix; }

void FunctionalExplicitSurface::updateInternalGeometry()
{
    if (tesselationHintX <= 0 || tesselationHintY <= 0) return;
    if (internalTriangleMesh != 0) delete internalTriangleMesh;
    internalTriangleMesh = new TriangleMesh();

    double dx = (maxXBound - minXBound) / ((double)tesselationHintX);
    double dy = (maxYBound - minYBound) / ((double)tesselationHintY);

    internalTriangleMesh->initVertexPositionsArray((tesselationHintX+1)*(tesselationHintY+1));
    ArrayList<double>& v = internalTriangleMesh->getVertexPositions();

    // As the Java version, coordinates are accumulated (x += dx), and an
    // evaluation error leaves the mesh without triangles
    int index = 0;
    int ix;
    int iy;
    double x;
    double y;
    double z;
    try {
        for (iy = 0, y = minYBound; iy <= tesselationHintY; iy++, y += dy) {
            xyFunction->defineValue("y", y);
            for (ix = 0, x = minXBound; ix <= tesselationHintX; ix++, x += dx) {
                xyFunction->defineValue("x", x);
                z = xyFunction->eval();
                if (z > maxZBound) z = maxZBound;
                if (z < minZBound) z = minZBound;
                v.get(3*index+0) = x;
                v.get(3*index+1) = y;
                v.get(3*index+2) = z;
                index++;
            }
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (const AlgebraicExpressionException& e) {
        Logger::reportMessage("FunctionalExplicitSurface", Logger::WARNING, "constructor",
            String("Cannot evaluate algebraic expression!") + e.getMessage());
        return;
    }
#endif

    internalTriangleMesh->initTriangleArrays(tesselationHintX*tesselationHintY*2);
    ArrayList<int>& t = internalTriangleMesh->getTriangleIndexes();

    index = 0;
    for (iy = 0; iy < tesselationHintY; iy++) {
        for (ix = 0; ix < tesselationHintX; ix++) {
            t.get(3*index+0) = coord(tesselationHintX, tesselationHintY, ix, iy);
            t.get(3*index+1) = coord(tesselationHintX, tesselationHintY, ix+1, iy);
            t.get(3*index+2) = coord(tesselationHintX, tesselationHintY, ix+1, iy+1);
            index++;

            t.get(3*index+0) = coord(tesselationHintX, tesselationHintY, ix, iy);
            t.get(3*index+1) = coord(tesselationHintX, tesselationHintY, ix+1, iy+1);
            t.get(3*index+2) = coord(tesselationHintX, tesselationHintY, ix, iy+1);
            index++;
        }
    }

    internalTriangleMesh->calculateNormals();
}

TriangleMesh* FunctionalExplicitSurface::getInternalTriangleMesh() const { return internalTriangleMesh; }

/*
Check the general interface contract in superclass method
Geometry.getMinMax.
@return a new 6 valued double array containing the coordinates of a min-max
bounding box for current geometry.
*/
void FunctionalExplicitSurface::getBounds(GeometryBounds& result) const
{
    if (internalTriangleMesh == 0) { result.setEmpty(); return; }
    internalTriangleMesh->getBounds(result);
}

double* FunctionalExplicitSurface::getMinMax() const { return internalTriangleMesh ? internalTriangleMesh->getMinMax() : 0; }

/*
Check the general interface contract in superclass method
Geometry.doIntersectionFirstHit.

\todo  Should not delegate work over tesselated geometry version. Should
evaluate directly from algebraic function surface!
@param inOut_Ray
@return true if given ray intersects current FunctionalExplicitSurface
*/
Ray* FunctionalExplicitSurface::doIntersectionFirstHit(const Ray& inOut_Ray) const
{
    if (internalTriangleMesh == 0) return 0;
    RayHit hit;
    if (internalTriangleMesh->doIntersectionFirstHit(inOut_Ray, &hit) && hit.getRay() != 0) return new Ray(*hit.getRay());
    return 0;
}

BOOLEAN FunctionalExplicitSurface::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    return internalTriangleMesh ? internalTriangleMesh->doIntersectionFirstHit(inRay, outHitRef) : FALSE;
}

/*
Check the general interface contract in superclass method
Geometry.doExtraInformation.
@param inRay
@param inT
@param outDataRef
*/
void FunctionalExplicitSurface::doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const
{
    if (internalTriangleMesh == 0 || outDataRef == 0) return;
    RayHit hit;
    if (internalTriangleMesh->doIntersectionFirstHit(inRay.withT(inT), &hit)) outDataRef->clone(hit);
}

/*
Check the general interface contract in superclass method
Geometry.doContainmentTest.
\todo  Check efficiency for this implementation. Note that for the
special application of volume rendering generation, it is better
to provide another method, to add voxels after a path following
over the line.
@return INSIDE, OUTSIDE or LIMIT constant value
*/
int FunctionalExplicitSurface::doContainmentTest(const Vector3Dd& p, double distanceTolerance)
{
    return internalTriangleMesh ? internalTriangleMesh->doContainmentTest(p, distanceTolerance) : OUTSIDE;
}

const Class FunctionalExplicitSurface::CLASS = { "FunctionalExplicitSurface", &Surface::CLASS };

const Class *
FunctionalExplicitSurface::getClass() const
{
    return &CLASS;
}

/**
C++ port note: the arrays of the internal mesh are never null, so an
uninitialized one is an empty one.
*/
QuadMesh* FunctionalExplicitSurface::exportToQuadMesh()
{
    if ( internalTriangleMesh == NULL ||
         internalTriangleMesh->getVertexPositions().size() == 0 ||
         internalTriangleMesh->getTriangleIndexes().size() == 0 ) {
        return NULL;
    }
    ArrayList<double>& source = internalTriangleMesh->getVertexPositions();
    int n = (tesselationHintX+1)*(tesselationHintY+1);
    /// OWN: returned to the caller.
    QuadMesh* mesh;
    int ix;
    int iy;
    int index;
    long i;

    if ( source.size() < 3L*n ) {
        return NULL;
    }
    mesh = new QuadMesh();
    mesh->initVertexPositionsArray(n);
    ArrayList<double>& positions = mesh->getVertexPositions();
    for ( i = 0; i < 3L*n; i++ ) {
        positions.get(i) = source.get(i);
    }
    mesh->initQuadArrays(tesselationHintX*tesselationHintY);
    index = 0;
    for ( iy = 0; iy < tesselationHintY; iy++ ) {
        for ( ix = 0; ix < tesselationHintX; ix++ ) {
            mesh->setQuadAt(index,
                coord(tesselationHintX, tesselationHintY, ix, iy),
                coord(tesselationHintX, tesselationHintY, ix+1, iy),
                coord(tesselationHintX, tesselationHintY, ix+1, iy+1),
                coord(tesselationHintX, tesselationHintY, ix, iy+1));
            index++;
        }
    }
    return mesh;
}
