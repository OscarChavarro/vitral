#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/element/LipschitzField.h"
#include "vsdk/toolkit/render/raymarching/RayRootSearch.h"

RayRootSearch::RayRootSearch(const LipschitzField& field, const Vector3Dd& origin,
    const Vector3Dd& direction, double startT, int maximumSteps)
    : field(field), origin(origin), direction(direction), speed(direction.length()), inside(false),
      maximumSteps(maximumSteps), steps(0), evaluations(0), hitT(java::Double::POSITIVE_INFINITY),
      abandonedT(java::Double::POSITIVE_INFINITY)
{
    inside = valueAt(startT) < 0;
}

double RayRootSearch::valueAt(double t)
{
    evaluations++;
    return field.fieldAt(pointAt(t));
}

/** g(t) of [KALR1989], equation 2 */
double RayRootSearch::slopeAt(double t)
{
    evaluations++;
    return field.fieldGradientAt(pointAt(t)).dotProduct(direction);
}

/** The only crossing of a segment: Newton, with bisection when it leaves the segment */
double RayRootSearch::refine(double lowT, double highT)
{
    double t = 0.5 * (lowT + highT);
    for ( int i = 0; i < STACK_SIZE; i++ ) {
        const double value = valueAt(t);
        if ( value == 0 ) {
            return t;
        }
        if ( (value < 0) == inside ) {
            lowT = t;
        }
        else {
            highT = t;
        }
        double nextT = t - value / slopeAt(t);
        if ( !(nextT > lowT && nextT < highT) ) {
            nextT = 0.5 * (lowT + highT);
        }
        if ( java::Math::abs(nextT - t) <= TOLERANCE * java::Math::abs(t) * 1e-3 || nextT == t ) {
            return nextT;
        }
        t = nextT;
    }
    return t;
}

bool RayRootSearch::search(double fromT, double toT)
{
    double ends[STACK_SIZE]; // The nearest one is the last one
    double values[STACK_SIZE];
    int count = 1;
    double lowT = fromT;
    if ( (valueAt(lowT) < 0) != inside ) {
        hitT = lowT; // Between the last segment and this one
        return true;
    }
    ends[0] = toT;
    values[0] = valueAt(toT);

    while ( count > 0 ) {
        if ( steps >= maximumSteps ) {
            abandonedT = lowT;
            return true;
        }
        steps++;
        const double highT = ends[count - 1];
        const double highValue = values[count - 1];
        const bool crosses = (highValue < 0) != inside;
        const double middleT = 0.5 * (lowT + highT);
        bool divide = false;

        if ( count == STACK_SIZE || highT - lowT <= TOLERANCE * java::Math::max(1.0, java::Math::abs(highT)) ) {
            // Too short to prove anything: only the sides of its ends count
            if ( crosses ) {
                hitT = middleT;
                return true;
            }
        }
        else {
            double middleValue = java::Double::NaN;
            const Inclusion inclusion = test(lowT, highT, crosses, middleValue);
            if ( inclusion == Inclusion::UNKNOWN ) {
                ends[count] = middleT;
                values[count] = java::Double::isNaN(middleValue) ? valueAt(middleT) : middleValue;
                count++;
                divide = true;
            }
            else if ( crosses ) {
                hitT = refine(lowT, highT);
                return true;
            }
        }
        if ( !divide ) {
            lowT = highT;
            count--;
        }
    }
    return false;
}
