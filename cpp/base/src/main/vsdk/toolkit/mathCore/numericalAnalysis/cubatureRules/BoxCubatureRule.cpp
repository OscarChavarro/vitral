#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/BoxCubatureRule.h"

// Tables of the rules, private constants of the class

// Degree 1, 9 positions: the 8 corners and the center
const BoxCubatureRule::RuleTable BoxCubatureRule::CRV1 = {
    "boxes degree 1, 9 positions (the corners + center)",
    1,
    9,
    {D_1_9_U, D_1_9_U, D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, -D_1_9_U, -D_1_9_U, 0.0},
    {D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, 0.0},
    {D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, 0.0},
    {D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W}
};

// Degree 3, 8 positions, product Gauss-Legendre formula [GAUS1815], [STRO1971]
const BoxCubatureRule::RuleTable BoxCubatureRule::CRV3_PRODUCT = {
    "boxes degree 3, 8 positions, product Gauss formula",
    3,
    8,
    {D_3_8_U, D_3_8_U, D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U, -D_3_8_U, -D_3_8_U},
    {D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U, D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U},
    {D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U},
    {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0}
};

const BoxCubatureRule::RuleTable &
BoxCubatureRule::selectTable(CubatureDegree degree, CubatureFamily family) const {
    if ( family == CubatureFamily::NON_PRODUCT && degree == CubatureDegree::DEGREE_1 ) {
        return CRV1;
    }
    if ( family == CubatureFamily::GAUSS_PRODUCT && degree == CubatureDegree::DEGREE_3 ) {
        return CRV3_PRODUCT;
    }
    Logger::reportMessage("BoxCubatureRule", Logger::FATAL_ERROR, "BoxCubatureRule",
        java::String::format("No box rule of degree %d in the %s family", static_cast<int>(degree),
            family == CubatureFamily::GAUSS_PRODUCT ? "Gauss product" : "non-product"));
    return CRV1;
}

/**
Maps the rule over [-1, 1]^3 to [0, 1]^3: x -> (x + 1) / 2 on the three axes,
and the weights divided by the volume ratio 8
*/
BoxCubatureRule::BoxCubatureRule(CubatureDegree degree, CubatureFamily family): CubatureRule() {
    const RuleTable &table = selectTable(degree, family);
    const int numberOfNodes = table.getNumberOfNodes();
    double u[MAXIMUM_NODES] = {};
    double v[MAXIMUM_NODES] = {};
    double t[MAXIMUM_NODES] = {};
    double w[MAXIMUM_NODES] = {};
    for ( int k = 0; k < numberOfNodes; k++ ) {
        u[k] = (table.getU(k) + 1.0) / 2.0;
        v[k] = (table.getV(k) + 1.0) / 2.0;
        t[k] = (table.getT(k) + 1.0) / 2.0;
        w[k] = table.getWeight(k) / 8.0;
    }
    setNodes(RuleTable(table.getDescription(), table.getDegree(), numberOfNodes, u, v, t, w));
}
