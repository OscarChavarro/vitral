#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintEvaluator.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadTransform3D.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadUnits.h"

typedef SketchpadConstraintType T;

static const double RATIOS[] = {1.0 / 3.0, 0.5, 1.0, 2.0, 3.0};
static const double SIZES[] = {1.0 / 32.0, 1.0 / 16.0, 1.0 / 8.0, 1.0 / 4.0, 1.0 / 2.0, 1.0};
static const double EPSILON = 1e-12;

static double
distance(const SketchpadEntity &a, const SketchpadEntity &b)
{
    const double dx = a.getX() - b.getX();
    const double dy = a.getY() - b.getY();
    return std::sqrt(dx * dx + dy * dy);
}

static Vector3Dd
position3(const SketchpadEntity &point)
{
    return Vector3Dd(point.getValue(0), point.getValue(1), point.getValue(2));
}

static double
ratioResidual(double a, double b, int variation)
{
    const double ratio = RATIOS[variation];
    return (a - ratio * b) / java::Math::max(1.0, ratio);
}

static int
setVector(const Vector3Dd &vector, double *outRef)
{
    outRef[0] = vector.x();
    outRef[1] = vector.y();
    outRef[2] = vector.z();
    return 3;
}

bool
SketchpadConstraintEvaluator::hasVariables(const SketchpadModel &model, const SketchpadEntity &constraint)
{
    const int type = constraint.getConstraintType();
    for ( int i = 0; i < constraint.getReferences().size(); i++ ) {
        const SketchpadEntity *entityRef = model.get(constraint.getReference(i));
        if ( entityRef == nullptr || entityRef->getKind() == SketchpadEntityKind::DUMMY ||
            !SketchpadConstraintCatalog::accepts(type, i, entityRef->getKind()) ) {
            return false;
        }
    }
    return true;
}

bool
SketchpadConstraintEvaluator::isActive(const SketchpadModel &model, const SketchpadEntity &constraint)
{
    return constraint.getVariation() >= 0 && hasVariables(model, constraint);
}

int
SketchpadConstraintEvaluator::evaluate(const SketchpadModel &model, const SketchpadEntity &constraint,
    double *outResidualsRef)
{
    if ( !isActive(model, constraint) ) {
        return 0;
    }
    /// BORROW: entities of `model`; valid in this function; never deleted here.
    const SketchpadEntity *v[4] = {nullptr, nullptr, nullptr, nullptr};
    for ( int i = 0; i < constraint.getReferences().size(); i++ ) {
        v[i] = model.get(constraint.getReference(i));
    }
    const int variation = constraint.getVariation();
    double *out = outResidualsRef;

    switch ( constraint.getConstraintType() ) {
      case T::INSTANCE_POINT: {
        const SketchpadTransform2D transform = model.getInstanceTransform(*v[1]);
        out[0] = v[0]->getX() - transform.transformX(v[2]->getX(), v[2]->getY());
        out[1] = v[0]->getY() - transform.transformY(v[2]->getX(), v[2]->getY());
        return 2;
      }
      case T::COLLINEAR: {
        // Height of the triangle over its longest side
        const double longest = java::Math::max(distance(*v[0], *v[1]),
            java::Math::max(distance(*v[1], *v[2]), distance(*v[0], *v[2])));
        const double area = (v[1]->getX() - v[0]->getX()) * (v[2]->getY() - v[0]->getY()) -
            (v[1]->getY() - v[0]->getY()) * (v[2]->getX() - v[0]->getX());
        out[0] = longest < EPSILON ? 0.0 : area / longest;
        return 1;
      }
      case T::EQUAL_DISTANCE:
        out[0] = distance(*v[0], *v[1]) - distance(*v[0], *v[2]);
        return 1;
      case T::ERECT:
        out[0] = v[0]->getValue(variation == 0 ? 1 : 0);
        return 1;
      case T::HORIZONTAL_OR_VERTICAL:
        out[0] = variation == 0 ? v[0]->getY() - v[1]->getY() : v[0]->getX() - v[1]->getX();
        return 1;
      case T::PARALLEL_TO_THING: {
        const double length = distance(*v[1], *v[2]);
        out[0] = length < EPSILON ? 0.0 : (v[0]->getValue(0) * (v[2]->getY() - v[1]->getY()) +
            v[0]->getValue(1) * (v[2]->getX() - v[1]->getX())) / length;
        return 1;
      }
      case T::LENGTH_RATIO:
        out[0] = ratioResidual(distance(*v[0], *v[1]), distance(*v[2], *v[3]), variation);
        return 1;
      case T::SIZE_RATIO:
        out[0] = ratioResidual(v[0]->getSize(), v[1]->getSize(), variation);
        return 1;
      case T::SCALAR_DISTANCE:
        out[0] = v[0]->getValue(0) - distance(*v[1], *v[2]);
        return 1;
      case T::SCALAR_SIZE:
        out[0] = v[0]->getValue(0) - v[1]->getSize();
        return 1;
      case T::NATURAL_SIZE: {
        const SketchpadPicture *masterRef = model.getPicture(v[0]->getMasterPictureId());
        const double size = masterRef == nullptr ? 0.0 : masterRef->getNaturalSize();
        out[0] = v[0]->getSize() - (size > 0.0 ? size : 1.0);
        return 1;
      }
      case T::MIDPOINT:
        out[0] = v[0]->getX() - 0.5 * (v[1]->getX() + v[2]->getX());
        out[1] = v[0]->getY() - 0.5 * (v[1]->getY() + v[2]->getY());
        return 2;
      case T::ABSOLUTE_SIZE:
        out[0] = v[0]->getSize() - SIZES[variation];
        return 1;
      case T::PARALLEL_OR_PERPENDICULAR: {
        // How far the end of the shorter line is from its place
        const double ax = v[1]->getX() - v[0]->getX();
        const double ay = v[1]->getY() - v[0]->getY();
        const double bx = v[3]->getX() - v[2]->getX();
        const double by = v[3]->getY() - v[2]->getY();
        const double longest = std::sqrt(java::Math::max(ax * ax + ay * ay, bx * bx + by * by));
        const double product = variation == 0 ? ax * by - ay * bx : ax * bx + ay * by;
        out[0] = longest < EPSILON ? 0.0 : product / longest;
        return 1;
      }
      case T::NUMBER_GAP: {
        const double size = v[1]->getSize();
        const double along = size < EPSILON ? 0.0 : ((v[0]->getX() - v[1]->getX()) * v[1]->getValue(0) -
            (v[0]->getY() - v[1]->getY()) * v[1]->getValue(1)) / size;
        out[0] = java::Math::abs(along) -
            0.5 * size * SketchpadUnits::DIGITS_LENGTH * SketchpadUnits::CHARACTER_ADVANCE;
        return 1;
      }
      case T::FIXED_DISTANCE:
        out[0] = distance(*v[0], *v[1]) - constraint.getSnapshotLength();
        return 1;
      case T::DISTANCE_CHANGE:
        out[0] = v[0]->getValue(0) - (distance(*v[1], *v[2]) - constraint.getSnapshotLength());
        return 1;
      case T::INSTANCE_POINT3:
        return setVector(position3(*v[0]).subtract(SketchpadTransform3D(*v[1]).transform(v[2]->getValue(0),
            v[2]->getValue(1), v[2]->getValue(2))), out);
      case T::FIXED_DISTANCE3:
        out[0] = position3(*v[0]).subtract(position3(*v[1])).length() - constraint.getSnapshotLength();
        return 1;
      case T::EQUAL_LENGTH3:
        out[0] = position3(*v[0]).subtract(position3(*v[1])).length() -
            position3(*v[2]).subtract(position3(*v[3])).length();
        return 1;
      case T::POINT_ON_LINE3: {
        const Vector3Dd direction = position3(*v[2]).subtract(position3(*v[1]));
        const double length = direction.length();
        if ( length < EPSILON ) {
            return setVector(Vector3Dd(0, 0, 0), out);
        }
        return setVector(direction.crossProduct(position3(*v[0]).subtract(position3(*v[1]))).multiply(1.0 / length),
            out);
      }
      case T::POINT_ON_PLANE3: {
        const Vector3Dd normal = position3(*v[2]).subtract(position3(*v[1])).crossProduct(
            position3(*v[3]).subtract(position3(*v[1])));
        const double length = normal.length();
        out[0] = length < EPSILON ? 0.0 :
            normal.dotProduct(position3(*v[0]).subtract(position3(*v[1]))) / length;
        return 1;
      }
      case T::PARALLEL_OR_PERPENDICULAR3: {
        const Vector3Dd a = position3(*v[1]).subtract(position3(*v[0]));
        const Vector3Dd b = position3(*v[3]).subtract(position3(*v[2]));
        const double longest = java::Math::max(a.length(), b.length());
        if ( longest < EPSILON ) {
            return setVector(Vector3Dd(0, 0, 0), out);
        }
        if ( variation == 0 ) {
            return setVector(a.crossProduct(b).multiply(1.0 / longest), out);
        }
        return setVector(Vector3Dd(a.dotProduct(b) / longest, 0, 0), out);
      }
      case T::AXIS_ALIGNED3:
        out[0] = v[0]->getValue(variation) - v[1]->getValue(variation);
        return 1;
      case T::SCALAR_DISTANCE3:
        out[0] = v[0]->getValue(0) - position3(*v[1]).subtract(position3(*v[2])).length();
        return 1;
      default:
        return 0;
    }
}

double
SketchpadConstraintEvaluator::evaluateError(const SketchpadModel &model, const SketchpadEntity &constraint)
{
    double residuals[MAXIMUM_RESIDUALS];
    const int count = evaluate(model, constraint, residuals);
    double error = 0.0;
    for ( int i = 0; i < count; i++ ) {
        error = java::Math::max(error, java::Math::abs(residuals[i]));
    }
    return error;
}

int
SketchpadConstraintEvaluator::findNearestVariation(const SketchpadModel &model, const SketchpadEntity &constraint)
{
    SketchpadEntity candidate(constraint);
    const int count = SketchpadConstraintCatalog::get(constraint.getConstraintType()).variationCount;
    int best = 0;
    double bestError = 1e300;
    for ( int i = 0; i < count; i++ ) {
        candidate.setVariation(i);
        const double error = evaluateError(model, candidate);
        if ( error < bestError - EPSILON ) {
            bestError = error;
            best = i;
        }
    }
    return best;
}

double
SketchpadConstraintEvaluator::measureSnapshot(const SketchpadModel &model, const SketchpadEntity &constraint)
{
    switch ( constraint.getConstraintType() ) {
      case T::FIXED_DISTANCE:
        return distance(*model.get(constraint.getReference(0)), *model.get(constraint.getReference(1)));
      case T::DISTANCE_CHANGE:
        return distance(*model.get(constraint.getReference(1)), *model.get(constraint.getReference(2)));
      case T::FIXED_DISTANCE3:
        return position3(*model.get(constraint.getReference(0))).subtract(
            position3(*model.get(constraint.getReference(1)))).length();
      default:
        return 0.0;
    }
}
