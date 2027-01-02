#include "vsdk/toolkit/render/auralization/AcousticPath.h"

static Vector3Dd
directionOf(const Vector3Dd &start, const Vector3Dd &end)
{
    const Vector3Dd way = end.subtract(start);
    const double length = way.length();
    return length > 0 ? way.multiply(1/length) : Vector3Dd();
}

double
AcousticPath::getLength() const
{
    double length = 0;
    for ( int i = 1; i < points.size(); i++ ) {
        length += points.get(i).distance(points.get(i - 1));
    }
    return length;
}

Vector3Dd
AcousticPath::getDeparture() const
{
    return directionOf(points.get(0), points.get(1));
}

Vector3Dd
AcousticPath::getArrival() const
{
    return directionOf(points.get(points.size() - 2), points.get(points.size() - 1));
}
