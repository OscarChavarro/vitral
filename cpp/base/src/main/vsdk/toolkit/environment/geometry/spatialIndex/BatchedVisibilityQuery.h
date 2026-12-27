#ifndef __BATCHED_VISIBILITY_QUERY__
#define __BATCHED_VISIBILITY_QUERY__

#include "vsdk/toolkit/environment/geometry/spatialIndex/VisibilityBatch.h"

/**
Answers the visibility questions of a VisibilityBatch, all of them in one call,
as a device needs. The pair (x, y) of a receiver point and a source point is
visible when no face that is not excluded is hit, on its front side, by the ray
from y to x, at a distance in [epsilon * d, d], where d is the distance between
the points shortened by the factor (1 - epsilon). The implementation gives the
faces and epsilon.

Workspace: an instance is used by one thread at a time.
*/
class BatchedVisibilityQuery {
  public:
    virtual ~BatchedVisibilityQuery() {}

    /**
    Sets the visible bit of the wanted pairs that are visible. The bits of the
    other pairs mean nothing.
    */
    /// BORROW: `batchRef`: valid during the call; never deleted here.
    virtual void
    query(VisibilityBatch *batchRef) = 0;
};

#endif
