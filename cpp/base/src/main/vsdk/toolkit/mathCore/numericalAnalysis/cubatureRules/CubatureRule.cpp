#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRule.h"

// Definitions of the constants, needed when they are bound to a reference (C++11)
constexpr int CubatureRule::MAXIMUM_NODES;

CubatureRule::RuleTable::RuleTable(
    const char *descriptionRef,
    int degree,
    int numberOfNodes,
    const double (&inNodeU)[MAXIMUM_NODES],
    const double (&inNodeV)[MAXIMUM_NODES],
    const double (&inNodeT)[MAXIMUM_NODES],
    const double (&inWeights)[MAXIMUM_NODES]):
    descriptionRef(descriptionRef), degree(degree), numberOfNodes(numberOfNodes), nodeU(), nodeV(), nodeT(), weights()
{
    for ( int k = 0; k < MAXIMUM_NODES; k++ ) {
        nodeU[k] = inNodeU[k];
        nodeV[k] = inNodeV[k];
        nodeT[k] = inNodeT[k];
        weights[k] = inWeights[k];
    }
}

CubatureRule::CubatureRule(): descriptionRef(""), degree(0), numberOfNodes(0), nodeU(), nodeV(), nodeT(), weights() {
}

/**
Copies the first numberOfNodes nodes and weights; the rule keeps no pointer
to the given arrays
*/
CubatureRule::CubatureRule(
    const char *descriptionRef,
    int degree,
    int numberOfNodes,
    const double inNodeURef[],
    const double inNodeVRef[],
    const double inNodeTRef[],
    const double inWeightsRef[]):
    descriptionRef(descriptionRef), degree(degree), numberOfNodes(0), nodeU(), nodeV(), nodeT(), weights()
{
    copyNodes(descriptionRef, degree, numberOfNodes, inNodeURef, inNodeVRef, inNodeTRef, inWeightsRef);
}

void
CubatureRule::setNodes(const RuleTable &rule) {
    copyNodes(rule.getDescription(), rule.getDegree(), rule.getNumberOfNodes(),
        rule.getNodeU(), rule.getNodeV(), rule.getNodeT(), rule.getWeights());
}

void
CubatureRule::copyNodes(
    const char *inDescriptionRef,
    int inDegree,
    int inNumberOfNodes,
    const double inNodeURef[],
    const double inNodeVRef[],
    const double inNodeTRef[],
    const double inWeightsRef[])
{
    descriptionRef = inDescriptionRef;
    degree = inDegree;
    numberOfNodes = 0;
    if ( inNumberOfNodes < 1 || inNumberOfNodes > MAXIMUM_NODES ) {
        Logger::reportMessage("CubatureRule", Logger::FATAL_ERROR, "CubatureRule",
            java::String::format("Number of nodes %d outside [1, %d]", inNumberOfNodes, MAXIMUM_NODES));
        return;
    }
    numberOfNodes = inNumberOfNodes;
    for ( int k = 0; k < numberOfNodes; k++ ) {
        nodeU[k] = inNodeURef[k];
        nodeV[k] = inNodeVRef[k];
        nodeT[k] = inNodeTRef[k];
        weights[k] = inWeightsRef[k];
    }
}
