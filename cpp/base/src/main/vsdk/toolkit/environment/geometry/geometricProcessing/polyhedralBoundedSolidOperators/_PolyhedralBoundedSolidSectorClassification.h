//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___POLYHEDRAL_BOUNDED_SOLID_SECTOR_CLASSIFICATION__
#define ___POLYHEDRAL_BOUNDED_SOLID_SECTOR_CLASSIFICATION__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"

class _PolyhedralBoundedSolidHalfEdge;

/**
One entry of the neighbourhood of a vertex classified against a plane, as
in section [MANT1988].14.5 and program [MANT1988].14.3: the splitter and the
vertex/face classifier of the set operations ([MANT1988].15.6.1, problem
[MANT1988].15.4) use the same entries and differ only in their
reclassification rules. Built by `_PolyhedralBoundedSolidVertexNeighborhood`.

C++ port note: entries are values held in `java::ArrayList`s, so they are
default constructible and copyable.
*/
class _PolyhedralBoundedSolidSectorClassification
    : public _PolyhedralBoundedSolidOperator
{
public:
    static const int ABOVE = 1;
    static const int BELOW = -1;
    static const int ON = 0;

    static const int COPLANAR_FACE = 10;
    static const int INPLANE_EDGE = 20;
    static const int CROSSING_EDGE = 30;
    static const int UNDEFINED = 40;

private:
    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* sectorRef;
    int classification;

    // Following attributes are not taken from [MANT1988], and all operations
    // on them are fine tunning options aditional to original algorithm.
    bool wide;
    Vector3Dd position;
    int situation;

public:

    _PolyhedralBoundedSolidSectorClassification()
        : sectorRef(nullptr), classification(0), wide(false),
          situation(UNDEFINED) {}

    virtual ~_PolyhedralBoundedSolidSectorClassification() {}

    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge *getSector() const { return sectorRef; }
    /// ARENA: `valueRef`: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    void setSector(_PolyhedralBoundedSolidHalfEdge *valueRef) { sectorRef = valueRef; }
    int getClassification() const { return classification; }
    void setClassification(int value) { classification = value; }
    const Vector3Dd &getPosition() const { return position; }
    void setPosition(const Vector3Dd &value) { position = value; }
    int getSituation() const { return situation; }
    void setSituation(int value) { situation = value; }
    bool isWide() const { return wide; }
    void setWide(bool value) { wide = value; }
};

#endif
