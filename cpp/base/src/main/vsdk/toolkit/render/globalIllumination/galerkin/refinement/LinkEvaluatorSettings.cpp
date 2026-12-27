#include "java/lang/Math.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LinkEvaluatorSettings.h"

constexpr int LinkEvaluatorSettings::NUMBER_OF_RULES;

LinkEvaluatorSettings::LinkEvaluatorSettings(const GalerkinState *inGalerkinStateRef, const double inEpsilon) :
    galerkinStateRef(inGalerkinStateRef),
    epsilon(inEpsilon)
{
}

const CubatureRule *
LinkEvaluatorSettings::getRule(const int rule) const {
    switch ( rule ) {
        case RECEIVER_TRIANGLE:
            return galerkinStateRef->getReceiverTriangleCubatureRule();
        case RECEIVER_QUAD:
            return galerkinStateRef->getReceiverQuadCubatureRule();
        case SOURCE_TRIANGLE:
            return galerkinStateRef->getSourceTriangleCubatureRule();
        case SOURCE_QUAD:
            return galerkinStateRef->getSourceQuadCubatureRule();
        default:
            return galerkinStateRef->getClusterRule();
    }
}

int
LinkEvaluatorSettings::getMaximumReceiverNodes() const {
    return java::Math::max(
        java::Math::max(getRule(RECEIVER_TRIANGLE)->getNumberOfNodes(), getRule(RECEIVER_QUAD)->getNumberOfNodes()),
        getRule(CLUSTER)->getNumberOfNodes());
}

int
LinkEvaluatorSettings::getMaximumSourceNodes() const {
    return java::Math::max(
        java::Math::max(getRule(SOURCE_TRIANGLE)->getNumberOfNodes(), getRule(SOURCE_QUAD)->getNumberOfNodes()),
        getRule(CLUSTER)->getNumberOfNodes());
}

double
LinkEvaluatorSettings::getBasisFunction(const int rule, const int alpha, const int node) const {
    if ( rule == CLUSTER ) {
        return 1.0;
    }
    /// BORROW: result of `GalerkinBasis::basisForVertexCount`; valid in this function; never
    /// deleted here.
    const GalerkinBasis *basisRef =
        GalerkinBasis::basisForVertexCount(rule == RECEIVER_TRIANGLE || rule == SOURCE_TRIANGLE ? 3 : 4);
    /// BORROW: result of `LinkEvaluatorSettings::getRule`; valid in this function; never deleted
    /// here.
    const CubatureRule *ruleRef = getRule(rule);
    return basisRef->getFunction(alpha)(ruleRef->getU(node), ruleRef->getV(node));
}

int
LinkEvaluatorSettings::getCoefficientsPerElement() const {
    return galerkinStateRef->getElements()->getCoefficientsPerElement();
}

int
LinkEvaluatorSettings::getCoefficientsPerLink() const {
    return galerkinStateRef->getLinks()->getCoefficientsPerLink();
}

double
LinkEvaluatorSettings::getEpsilon() const {
    return epsilon;
}

double
LinkEvaluatorSettings::getBlackTolerance() const {
    return VSDK::EPSILON;
}

bool
LinkEvaluatorSettings::hasOccluders() const {
    return galerkinStateRef->getClusterWorld() != nullptr && galerkinStateRef->getClusterWorld()->size() > 0;
}

bool
LinkEvaluatorSettings::isVisibilityExact() const {
    return galerkinStateRef->getExactVisibility();
}

bool
LinkEvaluatorSettings::isPowerNorm() const {
    return galerkinStateRef->getErrorNorm() == GalerkinErrorNorm::POWER_ERROR;
}

double
LinkEvaluatorSettings::getErrorThreshold() const {
    return isPowerNorm() ? galerkinStateRef->getRefinementPowerErrorThresholdNumerator()
        : galerkinStateRef->getRefinementRadianceErrorThreshold();
}

double
LinkEvaluatorSettings::getMinimumArea() const {
    return galerkinStateRef->getRefinementMinimumArea();
}
