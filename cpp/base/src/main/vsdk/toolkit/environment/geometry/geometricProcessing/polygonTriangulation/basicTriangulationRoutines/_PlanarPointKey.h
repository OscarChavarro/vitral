#ifndef PLANAR_POINT_KEY_H
#define PLANAR_POINT_KEY_H

// Orders points by x, and then by y. Positive and negative zeros are equal.
class _PlanarPointKey {
private:
    double x;
    double y;

public:
    // For the unused elements of java::ArrayList
    _PlanarPointKey() : x(0.0), y(0.0) {}
    _PlanarPointKey(double x, double y) : x(x), y(y) {}

    int compareTo(const _PlanarPointKey& other) const
    {
        if (x != other.x) {
            return x < other.x ? -1 : 1;
        }
        if (y != other.y) {
            return y < other.y ? -1 : 1;
        }
        return 0;
    }

    double getX() const { return x; }
    double getY() const { return y; }
};

#endif
