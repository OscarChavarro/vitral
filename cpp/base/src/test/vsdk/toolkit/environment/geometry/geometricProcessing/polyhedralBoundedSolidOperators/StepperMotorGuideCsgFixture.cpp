#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/StepperMotorGuideCsgFixture.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef StepperMotorGuideCsgFixture Fixture;

const double BASE_TOP_Z = Fixture::mm(3.0);
const double TRANSITION_Z = BASE_TOP_Z + Fixture::mm(4.2);
const double SLEEVE_BASE_Z = BASE_TOP_Z - Fixture::mm(1.0);
const double SLEEVE_TOP_Z = BASE_TOP_Z + Fixture::mm(7.06);
const double D_BORE_DIAMETER = Fixture::mm(5.05);
const double D_FLAT_AXIS = Fixture::mm(4.6);
const double SLEEVE_INNER_DIAMETER = Fixture::mm(9.02);
const double LEGACY_COUPLER_OUTER_DIAMETER = Fixture::mm(9.02);
const double CORRECTED_COUPLER_OUTER_DIAMETER = Fixture::mm(10.02);
const double SLEEVE_WALL = Fixture::mm(1.6);
const double AXIAL_OVERLAP = Fixture::mm(0.1);
const double CENTER_X = Fixture::mm(20.0);
const double CENTER_Y = Fixture::mm(20.0);
const int CYLINDER_SIDES = 32;
const int D_PROFILE_SIDES = 64;

SolidPtr strictSetOp(const SolidPtr& a, const SolidPtr& b, int op)
{
    return SolidPtr(Modeler::setOp(a.get(), b.get(), op, false, true, true));
}

SolidPtr createCylinder(double radius, double height, double baseZ)
{
    SolidPtr solid(Cone(radius, radius, height)
        .exportToPolyhedralBoundedSolid(CYLINDER_SIDES, 1));
    Modeler::applyTransformation(solid.get(),
        Matrix4x4d().translation(CENTER_X, CENTER_Y, baseZ));
    return solid;
}

SolidPtr extrudePolygon(const java::ArrayList<Vector3Dd>& polygon, double height)
{
    SolidPtr solid(new PolyhedralBoundedSolid());
    PolyhedralBoundedSolidEulerOperators::mvfs(solid.get(), polygon.get(0), 1, 1);
    for ( int i = 1; i < (int)polygon.size(); i++ ) {
        PolyhedralBoundedSolidEulerOperators::smev(solid.get(), 1, i, i + 1,
            polygon.get(i));
    }
    PolyhedralBoundedSolidEulerOperators::smef(solid.get(), 1,
        (int)polygon.size(), 1, 2);
    PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
        solid.get(), solid->findFace(1), Matrix4x4d().translation(0.0, 0.0, height));
    return solid;
}

void appendUnique(java::ArrayList<Vector3Dd>& polygon, const Vector3Dd& candidate)
{
    if ( polygon.size() == 0 ||
         polygon.get(polygon.size() - 1).subtract(candidate).length() > 1.0e-9 ) {
        polygon.add(candidate);
    }
}

SolidPtr createDProfile(double baseZ, double height)
{
    double radius = D_BORE_DIAMETER * 0.5;
    double flatX = D_FLAT_AXIS - radius;
    java::ArrayList<Vector3Dd> polygon;

    for ( int i = 0; i < D_PROFILE_SIDES; i++ ) {
        double angleA = 2.0 * java::Math::PI * i / D_PROFILE_SIDES;
        double angleB = 2.0 * java::Math::PI * (i + 1) / D_PROFILE_SIDES;
        Vector3Dd a(radius * java::Math::cos(angleA),
            radius * java::Math::sin(angleA), baseZ);
        Vector3Dd b(radius * java::Math::cos(angleB),
            radius * java::Math::sin(angleB), baseZ);
        bool aInside = a.x() <= flatX + 1.0e-9;
        bool bInside = b.x() <= flatX + 1.0e-9;
        if ( aInside ) {
            appendUnique(polygon,
                Vector3Dd(CENTER_X + a.x(), CENTER_Y + a.y(), baseZ));
        }
        if ( aInside != bInside ) {
            double factor = (flatX - a.x()) / (b.x() - a.x());
            double y = a.y() + factor * (b.y() - a.y());
            appendUnique(polygon,
                Vector3Dd(CENTER_X + flatX, CENTER_Y + y, baseZ));
        }
    }
    return extrudePolygon(polygon, height);
}

SolidPtr createArrowBase()
{
    const double outline[][2] = { {0, 0}, {40, 0}, {40, 15}, {45, 15}, {55, 20},
        {45, 25}, {40, 25}, {40, 40}, {0, 40} };
    java::ArrayList<Vector3Dd> polygon;

    for ( const double (&p)[2] : outline ) {
        polygon.add(Vector3Dd(Fixture::mm(p[0]), Fixture::mm(p[1]), 0.0));
    }
    return extrudePolygon(polygon, BASE_TOP_Z);
}

SolidPtr createCombinedExterior()
{
    SolidPtr lowerExterior = createCylinder(
        CORRECTED_COUPLER_OUTER_DIAMETER * 0.5,
        TRANSITION_Z - (SLEEVE_BASE_Z + AXIAL_OVERLAP),
        SLEEVE_BASE_Z + AXIAL_OVERLAP);
    SolidPtr sleeveExterior = createCylinder(
        SLEEVE_INNER_DIAMETER * 0.5 + SLEEVE_WALL,
        SLEEVE_TOP_Z - SLEEVE_BASE_Z, SLEEVE_BASE_Z);
    return strictSetOp(lowerExterior, sleeveExterior, Modeler::UNION);
}

SolidPtr createUpperCutter()
{
    return createCylinder(SLEEVE_INNER_DIAMETER * 0.5,
        SLEEVE_TOP_Z - TRANSITION_Z + AXIAL_OVERLAP, TRANSITION_Z);
}

}

double StepperMotorGuideCsgFixture::baseTopZ()
{
    return BASE_TOP_Z;
}

double StepperMotorGuideCsgFixture::transitionZ()
{
    return TRANSITION_Z;
}

double StepperMotorGuideCsgFixture::centerX()
{
    return CENTER_X;
}

double StepperMotorGuideCsgFixture::centerY()
{
    return CENTER_Y;
}

SolidPtr StepperMotorGuideCsgFixture::createLegacyLowerCoupler()
{
    SolidPtr exterior = createCylinder(LEGACY_COUPLER_OUTER_DIAMETER * 0.5,
        TRANSITION_Z - SLEEVE_BASE_Z, SLEEVE_BASE_Z);
    SolidPtr dCutter = createDProfile(SLEEVE_BASE_Z - AXIAL_OVERLAP,
        TRANSITION_Z - SLEEVE_BASE_Z + 2.0 * AXIAL_OVERLAP);
    return strictSetOp(exterior, dCutter, Modeler::SUBTRACT);
}

SolidPtr StepperMotorGuideCsgFixture::createLegacyBearingSleeve()
{
    double innerRadius = SLEEVE_INNER_DIAMETER * 0.5;
    SolidPtr exterior = createCylinder(innerRadius + SLEEVE_WALL,
        SLEEVE_TOP_Z - SLEEVE_BASE_Z, SLEEVE_BASE_Z);
    SolidPtr circularCutter = createCylinder(innerRadius,
        SLEEVE_TOP_Z - SLEEVE_BASE_Z + 2.0 * AXIAL_OVERLAP,
        SLEEVE_BASE_Z - AXIAL_OVERLAP);
    return strictSetOp(exterior, circularCutter, Modeler::SUBTRACT);
}

SolidPtr StepperMotorGuideCsgFixture::createCorrectedSteppedTube()
{
    SolidPtr withUpperCavity = strictSetOp(createCombinedExterior(),
        createUpperCutter(), Modeler::SUBTRACT);
    SolidPtr lowerCutter = createDProfile(SLEEVE_BASE_Z - AXIAL_OVERLAP,
        TRANSITION_Z - SLEEVE_BASE_Z + 2.0 * AXIAL_OVERLAP);
    return strictSetOp(withUpperCavity, lowerCutter, Modeler::SUBTRACT);
}

SolidPtr StepperMotorGuideCsgFixture::createCorrectedFinalGuide()
{
    SolidPtr baseWithExterior = strictSetOp(createArrowBase(),
        createCombinedExterior(), Modeler::UNION);
    SolidPtr withUpperCavity = strictSetOp(baseWithExterior,
        createUpperCutter(), Modeler::SUBTRACT);
    SolidPtr lowerCutter = createDProfile(BASE_TOP_Z,
        TRANSITION_Z - BASE_TOP_Z + AXIAL_OVERLAP);
    return strictSetOp(withUpperCavity, lowerCutter, Modeler::SUBTRACT);
}

bool StepperMotorGuideCsgFixture::containsMaterialAt(const SolidPtr& solid,
    double x, double y, double z)
{
    double side = mm(0.02);
    SolidPtr probe(Box(Vector3Dd(side, side, side))
        .exportToPolyhedralBoundedSolid());
    Modeler::applyTransformation(probe.get(), Matrix4x4d().translation(x, y, z));
    SolidPtr intersection(Modeler::setOp(solid.get(), probe.get(),
        Modeler::INTERSECTION, false, true, false));
    return intersection->getPolygonsList().size() > 0;
}

bool StepperMotorGuideCsgFixture::hasLoopWithFewerThanThreeDistinctEdges(
    const SolidPtr& solid)
{
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        for ( int j = 0; j < face->getBoundariesList().size(); j++ ) {
            if ( face->getBoundariesList().get(j)->getHalfEdgesList().size() < 3 ) {
                return true;
            }
        }
    }
    return false;
}
