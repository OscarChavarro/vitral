#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementGroup.h"

void
RefinementGroup::collect(const GalerkinElement *parentElementRef, java::ArrayList<RefinementGroup> *groupsRef) {
    /// BORROW: result of `GalerkinElement::getIrregularSubElements`; valid in this function; never
    /// deleted here.
    const java::ArrayList<GalerkinElement *> *irregularRef = parentElementRef->getIrregularSubElements();
    for ( long int i = 0; irregularRef != nullptr && i < irregularRef->size(); i++ ) {
        collect(irregularRef->get(i), groupsRef);
    }

    if ( parentElementRef->getRegularSubElements() != nullptr ) {
        for ( int i = 0; i < 4; i++ ) {
            collect(parentElementRef->getRegularSubElements()[i], groupsRef);
        }
    }

    const int numberOfInteractions = parentElementRef->getNumberOfInteractions();
    if ( numberOfInteractions > 0 ) {
        groupsRef->add(RefinementGroup(parentElementRef, countItems(*groupsRef), numberOfInteractions));
    }
}

long int
RefinementGroup::countItems(const java::ArrayList<RefinementGroup> &groups) {
    return groups.isEmpty() ? 0 : groups.get(groups.size() - 1).getEndItem();
}

long int
RefinementGroup::find(const java::ArrayList<RefinementGroup> &groups, const long int item) {
    long int low = 0;
    long int high = groups.size();
    while ( low < high ) {
        const long int middle = (low + high) / 2;
        if ( groups.get(middle).getEndItem() > item ) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    return low;
}
