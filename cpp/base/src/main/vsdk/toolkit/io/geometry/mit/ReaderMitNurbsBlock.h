#ifndef __READER_MIT_NURBS_BLOCK__
#define __READER_MIT_NURBS_BLOCK__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class Geometry;

/**
One MIT nurbs block, a curve or a surface:

    nurbs curve <degree>             nurbs surface <uDegree> <vDegree>
    knots <k1> <k2> ...              uknots <k1> <k2> ...
    control <x> <y> <z> [<weight>]   vknots <k1> <k2> ...
    ...                              control <x> <y> <z> [<weight>]
    end                              ...
                                     end

The knots do not decrease, a repeated knot is written as many times as its
multiplicity, and a long list can go on in other lines with the same name. There
are as many control points as knots less the degree and one. In a surface, all
the control points of the first index of u come first, in the order of v.
*/
class ReaderMitNurbsBlock {
private:
    bool open;
    bool surface;
    int uDegree;
    int vDegree;
    java::ArrayList<double> uKnots;
    java::ArrayList<double> vKnots;
    java::ArrayList<Vector3Dd> poles;
    java::ArrayList<double> weights;

    /// BORROW: `numbersRef`: valid during the call; never deleted here.
    static bool addKnots(const char* numbersRef, java::ArrayList<double>& outKnots);
    /// BORROW: `numbersRef`: valid during the call; never deleted here.
    bool addControl(const char* numbersRef);
public:
    ReaderMitNurbsBlock();
    bool isOpen() const { return open; }
    /// Starts a block with the line `nurbs ...`; false when it is malformed.
    bool begin(const java::String& line);
    /// True for the commands that a block holds, without its end.
    static bool isCommand(const java::String& command);
    /// Reads a line of the block; false when it is malformed or belongs to the other kind of block.
    bool addLine(const java::String& command, const java::String& line);
    /// Ends the block and builds its curve or surface; null when its numbers do not make one.
    /// OWN (return): new geometry; the caller deletes it.
    Geometry* end();
};
#endif
