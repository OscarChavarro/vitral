#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LinkEvaluatorElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LinkEvaluatorSettings.h"

LinkEvaluatorElement::LinkEvaluatorElement(const GalerkinElement *elementRef, const GalerkinState *galerkinStateRef) :
    cluster(elementRef->isCluster()),
    lightSource((elementRef->getFlags() & GalerkinElementFlags::IS_LIGHT_SOURCE_MASK) != 0),
    basisSize(cluster ? 1 : elementRef->getBasisSize()),
    receiverRule(LinkEvaluatorSettings::CLUSTER),
    sourceRule(LinkEvaluatorSettings::CLUSTER),
    numberOfReceiverNodes(0),
    numberOfSourceNodes(0),
    area(elementRef->getArea()),
    normal(0.0, 0.0, 0.0),
    reflectivity(1.0, 1.0, 1.0),
    bounds(AxisAlignedBoundingBox::empty()),
    face(-1),
    twin(-1),
    firstFace(0),
    lastFace(-1),
    receiverNodes(),
    sourceNodes()
{
    elementRef->bounds(&bounds);
    if ( !cluster ) {
        const bool triangle = elementRef->getFace().getNumberOfVertices() == 3;
        receiverRule = triangle ? LinkEvaluatorSettings::RECEIVER_TRIANGLE : LinkEvaluatorSettings::RECEIVER_QUAD;
        sourceRule = triangle ? LinkEvaluatorSettings::SOURCE_TRIANGLE : LinkEvaluatorSettings::SOURCE_QUAD;
        normal = elementRef->getFace().getNormal();
        reflectivity = galerkinStateRef->topLevelElement(elementRef->getFaceIndex())->getRd();
    }

    // Its exclusions are the ones of the first element of a pair
    const GalerkinRayExclusions exclusions = FormFactorStrategy::exclusionsOf(elementRef, elementRef, galerkinStateRef);
    face = exclusions.getExcludedFace(0);
    twin = exclusions.getExcludedFace(1);
    firstFace = exclusions.getExcludedFirstFace1();
    lastFace = exclusions.getExcludedLastFace1();

    /// BORROW: cubature rule of the state; valid in this function; never deleted here.
    const CubatureRule *ruleRef = nullptr;
    FormFactorStrategy::determineNodes(elementRef, GalerkinRole::RECEIVER, galerkinStateRef, &ruleRef, receiverNodes);
    numberOfReceiverNodes = ruleRef->getNumberOfNodes();
    FormFactorStrategy::determineNodes(elementRef, GalerkinRole::SOURCE, galerkinStateRef, &ruleRef, sourceNodes);
    numberOfSourceNodes = ruleRef->getNumberOfNodes();
}
