#ifndef __POLYHEDRAL_BOUNDED_SOLID_BOOLEAN_TOPOLOGY_PREDICATES__
#define __POLYHEDRAL_BOUNDED_SOLID_BOOLEAN_TOPOLOGY_PREDICATES__

#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
class InfinitePlane;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidLoop;

/**
Utility predicates for Boolean topology support on polyhedral bounded solids.
*/
class _PolyhedralBoundedSolidBooleanTopologyPredicates {
public:
    /**
    @param aRef first plane, can be null
    @param bRef second plane, can be null
    @param tolerance comparison tolerance over normalized plane equations
    @return true when both planes are the same, in any orientation
    */
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static bool planesCoincidentIgnoringOrientation(
        const InfinitePlane* aRef,
        const InfinitePlane* bRef,
        double tolerance);

    /**
    @param startARef starting half-edge over first loop
    @param startBRef starting half-edge over second loop
    @param reverse true to traverse second loop backwards
    @param numericContext numeric tolerance context
    @return true when both loops visit coincident vertex positions
    */
    /// BORROW: `startARef`, `startBRef`: valid during the call; never deleted here.
    static bool loopsCoincidentFrom(
        _PolyhedralBoundedSolidHalfEdge* startARef,
        _PolyhedralBoundedSolidHalfEdge* startBRef,
        bool reverse,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext);

    /**
    @param aRef first loop
    @param bRef second loop
    @param numericContext numeric tolerance context
    @return true when both loops have the same vertex positions sequence, in
    any orientation and from any starting vertex
    */
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static bool loopsCoincident(
        _PolyhedralBoundedSolidLoop* aRef,
        _PolyhedralBoundedSolidLoop* bRef,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext);

private:
    _PolyhedralBoundedSolidBooleanTopologyPredicates();
};

#endif
