#include <cmath>

#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterTransport.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"

static int sampleCount(const ClusterEndpoint &endpoint) {
    return endpoint.getCluster() != nullptr ? endpoint.getCluster()->getNumberOfSamples() : 4;
}

/// ARENA (return): element of the tree of its `PatchMesh`; deleted with the patch mesh.
static const TriangleElement *sampleTriangle(const ClusterEndpoint &endpoint, int index) {
    return endpoint.getCluster() != nullptr ? endpoint.getCluster()->getSample(index) : endpoint.getTriangle();
}

static double surfaceArea(const ClusterEndpoint &endpoint) {
    return endpoint.getCluster() != nullptr ? endpoint.getCluster()->getArea() : endpoint.getTriangle()->getArea();
}

/// BORROW: `triangleRef`: valid during the call; never deleted here.
static Vector3Dd samplePoint(const TriangleElement *triangleRef, int index) {
    // Distinct interior locations remain distinct when several area samples
    // select the same triangle; repeated centroids hide spatial variation.
    static const double u[] = { 0.2, 0.6, 0.2, 1.0 / 3.0 };
    static const double v[] = { 0.2, 0.2, 0.6, 1.0 / 3.0 };
    return triangleRef->spacePointAt(u[index % 4], v[index % 4]);
}

ClusterTransport::ClusterTransport(): formFactor(0.0), minimumFactor(0.0), maximumFactor(0.0),
    coincidentSamples(false) {}

void ClusterTransport::evaluate(const ClusterPair &pair, const GalerkinVisibilityQuery *visibilityQueryRef, WorkerScratch *scratchRef,
    double epsilon)
{
    const ClusterEndpoint &receiver = pair.getReceiver();
    const ClusterEndpoint &source = pair.getSource();
    const int nr = sampleCount(receiver);
    const int ns = sampleCount(source);
    formFactor = minimumFactor = maximumFactor = 0.0;
    coincidentSamples = false;
    if ( nr == 0 || ns == 0 ) return;
    for ( int i = 0; i < nr; i++ ) {
        /// BORROW: result of `sampleTriangle`; valid in this function; never deleted here.
        const TriangleElement *rRef = sampleTriangle(receiver, i);
        const Vector3Dd x = samplePoint(rRef, i);
        double point = 0.0;
        for ( int j = 0; j < ns; j++ ) {
            /// BORROW: result of `sampleTriangle`; valid in this function; never deleted here.
            const TriangleElement *sRef = sampleTriangle(source, j);
            const Vector3Dd y = samplePoint(sRef, j);
            Vector3Dd direction = x.subtract(y);
            const double distance = direction.length();
            if ( distance < epsilon || distance == 0.0 ) {
                coincidentSamples = true;
                continue;
            }
            direction = direction.multiply(1.0 / distance);
            // The cosines of the sample triangles, not the isotropic 1/4 of
            // [SILL1995a]: tried on the cube (decision 15), the isotropic term
            // underestimates the error of the cluster links of flat clusters
            // facing each other and stops their refinement early
            const double cs = direction.dotProduct(sRef->getMesh()->getFrame().getNormal());
            const double cr = -direction.dotProduct(rRef->getMesh()->getFrame().getNormal());
            if ( cs <= 0.0 || cr <= 0.0 ) continue;
            if ( TriangleFormFactor::unoccluded(x, y, rRef, sRef, visibilityQueryRef, scratchRef, epsilon) ) {
                point += cr * cs / (M_PI * distance * distance);
            }
        }
        point *= surfaceArea(source) / ns;
        if ( point > 1.0 ) point = 1.0;
        if ( i == 0 || point < minimumFactor ) minimumFactor = point;
        if ( i == 0 || point > maximumFactor ) maximumFactor = point;
        formFactor += point / nr;
    }
}

double ClusterTransport::getFormFactor() const { return formFactor; }
double ClusterTransport::getMinimumFactor() const { return minimumFactor; }
double ClusterTransport::getMaximumFactor() const { return maximumFactor; }
bool ClusterTransport::hasCoincidentSamples() const { return coincidentSamples; }

ColorRgb ClusterTransport::estimateError(const ClusterPair &pair) const {
    const ClusterEndpoint &receiver = pair.getReceiver();
    const ClusterEndpoint &source = pair.getSource();
    const ColorRgb rho = receiver.getCluster() != nullptr ? receiver.getCluster()->getMaximumReflectance()
        : receiver.getTriangle()->getMesh()->getReflectance();
    const ColorRgb low = source.getCluster() != nullptr ? source.getCluster()->getMinimumRadiance()
        : source.getTriangle()->getRadiance();
    const ColorRgb high = source.getCluster() != nullptr ? source.getCluster()->getMaximumRadiance()
        : source.getTriangle()->getRadiance();
    // Sampled extrema are an estimate, not a guaranteed mathematical bound
    // on form-factor or visibility variation between samples.
    return rho.multiply(high.multiply(maximumFactor).subtract(low.multiply(minimumFactor))).maximum(ColorRgb());
}
