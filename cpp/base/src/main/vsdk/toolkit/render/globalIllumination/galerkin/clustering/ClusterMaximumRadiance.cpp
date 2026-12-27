#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterMaximumRadiance.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"

ClusterMaximumRadiance::ClusterMaximumRadiance() : radianceOfNode() {
}

ColorRgb
ClusterMaximumRadiance::computeRecursive(const GalerkinElement *elementRef) {
    if ( !elementRef->isCluster() ) {
        return elementRef->getRadiance()[0];
    }
    ColorRgb maximum(0.0, 0.0, 0.0);
    /// BORROW: result of `GalerkinElement::getIrregularSubElements`; valid in this function; never
    /// deleted here.
    const java::ArrayList<GalerkinElement *> *childrenRef = elementRef->getIrregularSubElements();
    for ( long int i = 0; childrenRef != nullptr && i < childrenRef->size(); i++ ) {
        const ColorRgb child = computeRecursive(childrenRef->get(i));
        maximum = ColorRgb(
            maximum.getR() > child.getR() ? maximum.getR() : child.getR(),
            maximum.getG() > child.getG() ? maximum.getG() : child.getG(),
            maximum.getB() > child.getB() ? maximum.getB() : child.getB());
    }
    while ( radianceOfNode.size() <= elementRef->getNode() ) {
        radianceOfNode.add(ColorRgb(0.0, 0.0, 0.0));
    }
    radianceOfNode.set(elementRef->getNode(), maximum);
    return maximum;
}

void
ClusterMaximumRadiance::compute(const GalerkinElement *topClusterRef) {
    clear();
    computeRecursive(topClusterRef);
}

void
ClusterMaximumRadiance::clear() {
    radianceOfNode.clear();
}

bool
ClusterMaximumRadiance::contains(const int node) const {
    return node >= 0 && node < radianceOfNode.size();
}

const ColorRgb &
ClusterMaximumRadiance::get(const int node) const {
    return radianceOfNode.get(node);
}
