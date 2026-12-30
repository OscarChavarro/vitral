//= References:                                                             =
//= [MITC1990] Mitchell, Don P. "Robust Ray Intersection with Interval      =
//=     Arithmetic", Proceedings of Graphics Interface '90, 1990.           =
//=     PDF: doc/references/[MITC1990]_*.pdf                                =

#ifndef __INTERVAL_FIELD__
#define __INTERVAL_FIELD__

#include "vsdk/toolkit/mathCore/numerics/FloatingInterval.h"
#include "vsdk/toolkit/environment/geometry/element/LipschitzField.h"

/**
A field that can be evaluated with intervals in place of numbers: the results
contain all the values of the field and of its gradient in a box ([MITC1990],
section 3, equation 5). The geometries that have one give it in
`Geometry::getIntervalField`.

The limits are rounded to the outside, the safer option of the paper, so the
rounding errors are inside them too.

All the methods can be called by several threads.
*/
class IntervalField : public LipschitzField {
  public:
    /** @return the values of the field in the box; invalid when unknown */
    virtual FloatingInterval encloseField(const FloatingInterval& x, const FloatingInterval& y,
        const FloatingInterval& z) const = 0;

    /** @return false when the values of the gradient are unknown */
    virtual bool encloseFieldGradient(const FloatingInterval& x, const FloatingInterval& y, const FloatingInterval& z,
        FloatingInterval& gx, FloatingInterval& gy, FloatingInterval& gz) const = 0;

    /** @return true if the interval is valid and all its numbers have the same sign */
    static bool excludesZero(const FloatingInterval& values)
    {
        return values.isValid() && (values.getLower() > 0 || values.getUpper() < 0);
    }
};

#endif
