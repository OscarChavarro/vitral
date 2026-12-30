#ifndef __LINK_EVALUATOR_ELEMENT__
#define __LINK_EVALUATOR_ELEMENT__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class GalerkinElement;
class GalerkinState;

/**
What a QueuedLinkEvaluator needs to know of an element, and does not change
while it exists: all but its radiance. It is a copy, without pointers to the
hierarchy.
*/
class LinkEvaluatorElement final {
  private:
    bool cluster;
    bool lightSource;
    int basisSize; // Of its links: 1 for a cluster
    int receiverRule;
    int sourceRule;
    int numberOfReceiverNodes;
    int numberOfSourceNodes;
    double area;
    Vector3Dd normal;
    ColorRgb reflectivity;
    AxisAlignedBoundingBox bounds;
    int face;
    int twin;
    int firstFace;
    int lastFace;
    Vector3Dd receiverNodes[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    Vector3Dd sourceNodes[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];

  public:
    /// BORROW: `elementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    LinkEvaluatorElement(const GalerkinElement *elementRef, const GalerkinState *galerkinStateRef);

    bool isCluster() const { return cluster; }
    /** Whether it emits light, or some element below it */
    bool isLightSource() const { return lightSource; }
    int getBasisSize() const { return basisSize; }
    /** A LinkEvaluatorSettings::Rule */
    int getReceiverRule() const { return receiverRule; }
    int getSourceRule() const { return sourceRule; }
    double getArea() const { return area; }
    /** Zero for a cluster */
    const Vector3Dd &getNormal() const { return normal; }
    /** One for a cluster */
    const ColorRgb &getReflectivity() const { return reflectivity; }
    const AxisAlignedBoundingBox &getBounds() const { return bounds; }

    /** The face that its shadow rays ignore, or -1 for a cluster, and the one at its back, or -1 */
    int getFace() const { return face; }
    int getTwin() const { return twin; }
    /** The faces of a cluster, that its shadow rays ignore: an empty interval for the others */
    int getFirstFace() const { return firstFace; }
    int getLastFace() const { return lastFace; }

    int getNumberOfReceiverNodes() const { return numberOfReceiverNodes; }
    const Vector3Dd &getReceiverNode(int i) const { return receiverNodes[i]; }
    int getNumberOfSourceNodes() const { return numberOfSourceNodes; }
    const Vector3Dd &getSourceNode(int i) const { return sourceNodes[i]; }
};

#endif
