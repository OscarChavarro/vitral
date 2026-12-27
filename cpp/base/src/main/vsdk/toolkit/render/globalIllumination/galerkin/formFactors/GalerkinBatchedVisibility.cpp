#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/GalerkinBatchedVisibility.h"

GalerkinBatchedVisibility::GalerkinBatchedVisibility(const GalerkinState *inGalerkinStateRef, const double inEpsilon) :
    galerkinStateRef(inGalerkinStateRef),
    workspace(inGalerkinStateRef->getVisibility()->newWorkspace()),
    statistics(),
    epsilon(inEpsilon)
{
}

GalerkinBatchedVisibility::~GalerkinBatchedVisibility() {
    delete workspace;
}

void
GalerkinBatchedVisibility::query(VisibilityBatch *batchRef) {
    Ray ray;
    for ( int i = 0; i < batchRef->getNumberOfRequests(); i++ ) {
        const VisibilityRequest &request = batchRef->getRequest(i);
        // The clusters are known by their intervals of faces, not by their nodes
        const GalerkinRayExclusions exclusions(
            request.getExcludedFace(0),
            request.getExcludedFace(1),
            request.getExcludedFace(2),
            request.getExcludedFace(3),
            -1,
            request.getExcludedFirstFace(0),
            request.getExcludedLastFace(0),
            -1,
            request.getExcludedFirstFace(1),
            request.getExcludedLastFace(1));
        ShadowCache shadowCache;
        int pair = request.getFirstPair();
        for ( int r = 0; r < request.getNumberOfReceiverNodes(); r++ ) {
            const Vector3Dd &x = batchRef->getNode(request.getFirstReceiverNode() + r);
            for ( int s = 0; s < request.getNumberOfSourceNodes(); s++, pair++ ) {
                if ( !batchRef->isWanted(pair) ) {
                    continue;
                }
                const Vector3Dd &y = batchRef->getNode(request.getFirstSourceNode() + s);
                Vector3Dd direction;
                const double distance = FormFactorStrategy::directionBetweenNodes(x, y, &direction, epsilon);
                ray.setOriginAndDirection(y, direction);
                if ( FormFactorStrategy::shadowTestDiscretization(
                        &ray,
                        nullptr,
                        workspace,
                        &statistics,
                        &shadowCache,
                        distance * (1.0 - epsilon),
                        false,
                        true,
                        galerkinStateRef,
                        exclusions,
                        epsilon) < 0 ) {
                    batchRef->setVisible(pair);
                }
            }
        }
    }
}

const RenderRayStatistics &
GalerkinBatchedVisibility::getStatistics() const {
    return statistics;
}
