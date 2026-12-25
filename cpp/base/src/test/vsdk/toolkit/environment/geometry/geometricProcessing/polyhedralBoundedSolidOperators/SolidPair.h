#ifndef __SOLID_PAIR__
#define __SOLID_PAIR__

#include <memory>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

/// A solid owned by a test, released also when an assertion ends the test
typedef std::unique_ptr<PolyhedralBoundedSolid> SolidPtr;

/**
The two operands that a fixture creates, owned by the test. Java tests use the
array of the fixture; in C++ a set operation leaves its operands to the caller.
*/
class SolidPair
{
public:
    SolidPtr first;
    SolidPtr second;

    explicit SolidPair(const java::ArrayList<PolyhedralBoundedSolid*>& operands)
        : first(operands.get(0)), second(operands.get(1))
    {
    }

    SolidPtr setOp(int op, bool maximizeResultFaces = true,
        bool doStrictValidation = true) const
    {
        return SolidPtr(PolyhedralBoundedSolidModeler::setOp(first.get(), second.get(),
            op, false, maximizeResultFaces, doStrictValidation));
    }

    /// The operation with the operands in the opposite order
    SolidPtr swappedSetOp(int op, bool maximizeResultFaces = true,
        bool doStrictValidation = true) const
    {
        return SolidPtr(PolyhedralBoundedSolidModeler::setOp(second.get(), first.get(),
            op, false, maximizeResultFaces, doStrictValidation));
    }
};

#endif
