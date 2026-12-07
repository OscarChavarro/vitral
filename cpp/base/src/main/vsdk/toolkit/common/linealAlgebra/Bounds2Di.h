#ifndef __BOUNDS_2_DI__
#define __BOUNDS_2_DI__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
An axis aligned rectangle of the plane with integer corners: the points
whose coordinates are between those of `minimum` and those of `maximum`,
both included.

As `Vector2Di`, the class does not know the unit of the coordinates. It does
not check that the minimum is below the maximum: a rectangle read from a file
is kept as it was written.
*/
class Bounds2Di {
    Vector2Di minimum_;
    Vector2Di maximum_;

public:
    inline Bounds2Di() : minimum_(), maximum_() {}
    inline Bounds2Di(const Vector2Di& minimum, const Vector2Di& maximum) : minimum_(minimum), maximum_(maximum) {}

    inline const Vector2Di& getMinimum() const { return minimum_; }
    inline const Vector2Di& getMaximum() const { return maximum_; }
    inline int getWidth() const { return maximum_.x() - minimum_.x(); }
    inline int getHeight() const { return maximum_.y() - minimum_.y(); }

    inline bool contains(const Vector2Di& point) const
    {
        return point.x() >= minimum_.x() && point.x() <= maximum_.x() && point.y() >= minimum_.y() &&
               point.y() <= maximum_.y();
    }

    inline bool operator==(const Bounds2Di& other) const
    {
        return minimum_ == other.minimum_ && maximum_ == other.maximum_;
    }
    inline bool operator!=(const Bounds2Di& other) const { return !(*this == other); }
    inline bool equals(const Bounds2Di& other) const { return (*this) == other; }
    inline int hashCode() const { return 31 * minimum_.hashCode() + maximum_.hashCode(); }
    java::String* toString() const;
};

#endif
