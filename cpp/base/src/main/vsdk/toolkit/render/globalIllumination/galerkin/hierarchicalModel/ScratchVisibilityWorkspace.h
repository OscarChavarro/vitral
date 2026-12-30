#ifndef __SCRATCH_VISIBILITY_WORKSPACE__
#define __SCRATCH_VISIBILITY_WORKSPACE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/render/raster/polygonScanConverter/PolygonVisibilityBuffer.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ElementSamples.h"

class GalerkinElement;

/**
Frame buffer of the scratch renderer: each pixel holds the surface element
seen there, borrowed for the current solve. A null sample is background.
*/
// Instantiated once, in ScratchVisibilityWorkspace.cpp
extern template class PolygonVisibilityBuffer<const GalerkinElement *>;
using ScratchVisibilityBuffer = PolygonVisibilityBuffer<const GalerkinElement *>;

/**
Scratch of the Z-visibility clustering strategy: the software renderer the
elements of a cluster are rendered into, seen from a sample point, with the
virtual screen of the last rendering and the samples each element covers in
it, as a list of the visible elements in the order they first appear.

Workspace: mutable, owned by the solver (the serial one) or by a parallel
Jacobi worker, and passed explicitly to ScratchVisibilityStrategy, so that
workers render at the same time. The last cluster and eye point are kept to
reuse a rendering; they must match exactly, so that the result never depends
on which rendering a workspace did before. The lists keep their storage from
one counting to the next.
*/
class ScratchVisibilityWorkspace final {
  private:
    ScratchVisibilityBuffer buffer;
    /// ARENA: cluster of the last rendering, kept only to compare its address; never deleted here.
    const GalerkinElement *lastClusterRef;
    Vector3Dd lastEye;
    AxisAlignedBoundingBox bounds;

    // Visible elements of the last counting, and for each element id the
    // counting that last saw it (countingStamp) and its index in the list
    java::ArrayList<ElementSamples> visibleElements;
    java::ArrayList<int> countingStamps;
    java::ArrayList<int> visibleIndices;
    int countingStamp;

    // Not copyable: declared, not defined
    ScratchVisibilityWorkspace(const ScratchVisibilityWorkspace &);
    ScratchVisibilityWorkspace &operator=(const ScratchVisibilityWorkspace &);

  public:
    explicit ScratchVisibilityWorkspace(int frameBufferSize);

    ScratchVisibilityBuffer &getBuffer();
    const ScratchVisibilityBuffer &getBuffer() const;

    /** True when the buffer holds the rendering of this cluster seen from exactly this eye */
    /// BORROW: `clusterRef`: valid during the call; never deleted here.
    bool
    holdsRendering(const GalerkinElement *clusterRef, const Vector3Dd &eye) const;

    /// ARENA: `clusterRef`: element of the `GalerkinElementTable` of the state; deleted with its
    /// tree by the solver.
    void
    setRendering(const GalerkinElement *clusterRef, const Vector3Dd &eye);

    /** Virtual screen of the last rendering, in the coordinates of its eye */
    AxisAlignedBoundingBox &getBounds();

    /** Starts a new counting: no element is visible */
    void startCounting();

    /** Adds samples to the element of the given id */
    /// ARENA: `elementRef`: element of the `GalerkinElementTable` of the state; deleted with its
    /// tree by the solver.
    void addSamples(GalerkinElement *elementRef, int elementId, int samples);

    /** The elements of the last counting, each with its samples */
    const java::ArrayList<ElementSamples> &getVisibleElements() const;
};

inline ScratchVisibilityBuffer &
ScratchVisibilityWorkspace::getBuffer() {
    return buffer;
}

inline const ScratchVisibilityBuffer &
ScratchVisibilityWorkspace::getBuffer() const {
    return buffer;
}

inline bool
ScratchVisibilityWorkspace::holdsRendering(const GalerkinElement *clusterRef, const Vector3Dd &eye) const {
    return clusterRef == lastClusterRef && eye.x() == lastEye.x() && eye.y() == lastEye.y() && eye.z() == lastEye.z();
}

inline void
ScratchVisibilityWorkspace::setRendering(const GalerkinElement *clusterRef, const Vector3Dd &eye) {
    lastClusterRef = clusterRef;
    lastEye = eye;
}

inline AxisAlignedBoundingBox &
ScratchVisibilityWorkspace::getBounds() {
    return bounds;
}

inline const java::ArrayList<ElementSamples> &
ScratchVisibilityWorkspace::getVisibleElements() const {
    return visibleElements;
}

#endif
