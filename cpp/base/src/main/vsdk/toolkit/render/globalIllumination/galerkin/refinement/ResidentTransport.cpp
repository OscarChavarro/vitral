#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/ResidentTransport.h"

// Definition of the constants, needed when they are bound to a reference (C++11)
constexpr long int ResidentTransport::ELEMENTS_PER_BLOCK;
constexpr long int ResidentTransport::ITEMS_PER_BLOCK;
constexpr long int ResidentTransport::GROUPS_PER_BLOCK;
constexpr long int ResidentTransport::LINKS_PER_BLOCK;

ResidentTransport::ResidentTransport(
    GalerkinState *inGalerkinStateRef,
    QueuedLightTransport *inTransportRef,
    const bool inReadsEachIteration) :
    galerkinStateRef(inGalerkinStateRef),
    transportRef(inTransportRef),
    readsEachIteration(inReadsEachIteration),
    levels(),
    firstClusterChildren(),
    groups(),
    levelsChanged(false),
    resident(false),
    linksGiven(false),
    listsReordered(false),
    radianceRead(true)
{
}

bool
ResidentTransport::isResident() const {
    return resident;
}

bool
ResidentTransport::isRadianceRead() const {
    return radianceRead;
}

bool
ResidentTransport::isReadEachIteration() const {
    return readsEachIteration;
}

bool
ResidentTransport::isWithoutLinks() const {
    return !linksGiven;
}

const java::ArrayList<RefinementGroup> &
ResidentTransport::getGroups() const {
    return groups;
}

/**
The levels of the elements below the given one, and the children of the
clusters
*/
void
ResidentTransport::startHierarchy(const GalerkinElement *elementRef, const int level, java::ArrayList<int> *childrenRef) {
    levels.set(elementRef->getNumber(), level);
    /// BORROW: result of `GalerkinElement::getIrregularSubElements`; valid in this function; never
    /// deleted here.
    const java::ArrayList<GalerkinElement *> *irregularRef = elementRef->getIrregularSubElements();
    if ( irregularRef != nullptr ) {
        firstClusterChildren.set(elementRef->getNumber(), static_cast<int>(childrenRef->size()));
        for ( long int i = 0; i < irregularRef->size(); i++ ) {
            childrenRef->add(irregularRef->get(i)->getNumber());
        }
        for ( long int i = 0; i < irregularRef->size(); i++ ) {
            startHierarchy(irregularRef->get(i), level + 1, childrenRef);
        }
    }
    for ( int i = 0; elementRef->getRegularSubElements() != nullptr && i < 4; i++ ) {
        startHierarchy(elementRef->getRegularSubElements()[i], level + 1, childrenRef);
    }
}

LightTransportElement
ResidentTransport::describe(const int number) const {
    if ( levels.get(number) < 0 ) {
        return LightTransportElement();
    }
    /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *elementRef = galerkinStateRef->getElements()->getElement(number);
    /// BORROW: result of `GalerkinElement::getParent`; valid in this function; never deleted here.
    const GalerkinElement *parentRef = levels.get(number) == 0 ? nullptr : elementRef->getParent();
    int firstChild = -1;
    int numberOfChildren = 0;
    if ( elementRef->isCluster() ) {
        firstChild = firstClusterChildren.get(number);
        numberOfChildren = elementRef->getIrregularSubElements() == nullptr ? 0
            : static_cast<int>(elementRef->getIrregularSubElements()->size());
    } else if ( elementRef->getRegularSubElements() != nullptr ) {
        firstChild = elementRef->getRegularSubElements()[0]->getNumber();
        numberOfChildren = 4;
    }
    return LightTransportElement(
        parentRef == nullptr ? -1 : parentRef->getNumber(),
        parentRef == nullptr || parentRef->isCluster() ? 0 : static_cast<unsigned char>(elementRef->getChildNumber()),
        firstChild,
        numberOfChildren,
        1.0 / elementRef->getArea(),
        parentRef == nullptr ? 0.0 : elementRef->getArea() / parentRef->getArea(),
        elementRef->isCluster() ? ColorRgb() : galerkinStateRef->topLevelElement(elementRef->getFaceIndex())->getEd());
}

void
ResidentTransport::addNewElements(const double epsilon, RefinementThreads *threadsRef) {
    const int first = static_cast<int>(levels.size());
    const int end = galerkinStateRef->getElements()->size();
    if ( first == end ) {
        return;
    }
    levels.ensureCapacity(end);
    if ( first == 0 ) {
        for ( int i = 0; i < end; i++ ) {
            levels.add(-1);
            firstClusterChildren.add(-1);
        }
        java::ArrayList<int> children;
        startHierarchy(galerkinStateRef->getTopCluster(), 0, &children);
        transportRef->start(
            galerkinStateRef->getElements()->getCoefficientsPerElement(),
            galerkinStateRef->getLinks()->getCoefficientsPerLink(),
            epsilon);
        transportRef->setClusterChildren(children);
    } else {
        for ( int i = first; i < end; i++ ) {
            levels.add(levels.get(galerkinStateRef->getElements()->getElement(i)->getParent()->getNumber()) + 1);
        }
    }
    transportRef->addElements(first, end);
    threadsRef->forBlocks(end - first, ELEMENTS_PER_BLOCK, [&](int /*w*/, long int blockFirst, long int blockEnd) {
        for ( long int i = blockFirst; i < blockEnd; i++ ) {
            const int number = first + static_cast<int>(i);
            transportRef->setElement(number, describe(number));
        }
    });
    transportRef->commitElements(resident);
    levelsChanged = true;
}

/**
Sorts the elements by level
*/
void
ResidentTransport::giveLevels() {
    java::ArrayList<int> ends;
    for ( long int i = 0; i < levels.size(); i++ ) {
        const int level = levels.get(i);
        while ( ends.size() <= level ) {
            ends.add(0);
        }
        if ( level >= 0 ) {
            ends.set(level, ends.get(level) + 1);
        }
    }
    java::ArrayList<int> next;
    int total = 0;
    for ( long int i = 0; i < ends.size(); i++ ) {
        next.add(total);
        total += ends.get(i);
        ends.set(i, total);
    }
    java::ArrayList<int> elements(total);
    for ( int i = 0; i < total; i++ ) {
        elements.add(0);
    }
    for ( long int i = 0; i < levels.size(); i++ ) {
        const int level = levels.get(i);
        if ( level >= 0 ) {
            elements.set(next.get(level), static_cast<int>(i));
            next.set(level, next.get(level) + 1);
        }
    }
    transportRef->setLevels(elements, ends);
    levelsChanged = false;
}

void
ResidentTransport::evaluateLinks() {
    transportRef->evaluateLinks();
}

InteractionEvaluationCode
ResidentTransport::getDecision(const long int item) const {
    return transportRef->getDecision(item);
}

void
ResidentTransport::giveLinks(const java::ArrayList<int> &rows, RefinementThreads *threadsRef) {
    int end = 0;
    for ( long int i = 0; i < rows.size(); i++ ) {
        end = java::Math::max(end, rows.get(i) + 1);
    }
    transportRef->reserveLinks(end);
    /// BORROW: result of `GalerkinState::getLinks`; valid in this function; never deleted here.
    const GalerkinLinkTable *linksRef = galerkinStateRef->getLinks();
    const int linksPerGroup = transportRef->getLinksPerGroup();
    for ( long int first = 0; first < rows.size(); first += linksPerGroup ) {
        const int count = static_cast<int>(java::Math::min(static_cast<long int>(linksPerGroup), rows.size() - first));
        transportRef->placeLinks(count);
        threadsRef->forBlocks(count, LINKS_PER_BLOCK, [&](int /*w*/, long int blockFirst, long int blockEnd) {
            for ( long int i = blockFirst; i < blockEnd; i++ ) {
                transportRef->setLink(static_cast<int>(i), rows.get(first + i), *linksRef);
            }
        });
        transportRef->commitLinks();
    }
    linksGiven = true;
}

void
ResidentTransport::giveLists(
    const java::ArrayList<RefinementGroup> &newGroups,
    const java::ArrayList<int> &newLinks,
    const java::ArrayList<ReorderedGroup> &reorderedGroups,
    const java::ArrayList<int> &reorderedRows,
    RefinementThreads *threadsRef)
{
    giveLinks(newLinks, threadsRef);
    groups.clear();
    groups.addAll(newGroups);
    const long int numberOfItems = RefinementGroup::countItems(groups);
    transportRef->placeLists(static_cast<int>(groups.size()), numberOfItems, reorderedRows.size());
    java::ArrayList<int> reorderedOfElement;
    if ( !reorderedGroups.isEmpty() ) {
        reorderedOfElement.ensureCapacity(levels.size());
        for ( long int i = 0; i < levels.size(); i++ ) {
            reorderedOfElement.add(-1);
        }
        for ( long int i = 0; i < reorderedGroups.size(); i++ ) {
            reorderedOfElement.set(reorderedGroups.get(i).getElement(), static_cast<int>(i));
        }
    }
    threadsRef->forBlocks(groups.size(), GROUPS_PER_BLOCK, [&](int /*w*/, long int first, long int end) {
        for ( long int g = first; g < end; g++ ) {
            const int element = groups.get(g).getElement()->getNumber();
            const int reordered = reorderedOfElement.isEmpty() ? -1 : reorderedOfElement.get(element);
            transportRef->setGroup(
                static_cast<int>(g), element, groups.get(g).getFirstItem(), static_cast<int>(groups.get(g).getNumberOfItems()),
                reordered < 0 ? 0 : numberOfItems + reorderedGroups.get(reordered).getFirstRow(),
                reordered < 0 ? 0 : reorderedGroups.get(reordered).getNumberOfRows());
        }
    });
    threadsRef->forBlocks(numberOfItems, ITEMS_PER_BLOCK, [&](int /*w*/, long int first, long int end) {
        for ( long int g = RefinementGroup::find(groups, first), i = first; i < end; g++ ) {
            const RefinementGroup &group = groups.get(g);
            for ( ; i < end && i < group.getEndItem(); i++ ) {
                transportRef->setItem(i, group.getElement()->getInteraction(static_cast<int>(i - group.getFirstItem()))->getRow());
            }
        }
    });
    for ( long int i = 0; i < reorderedRows.size(); i++ ) {
        transportRef->setItem(numberOfItems + i, reorderedRows.get(i));
    }
    transportRef->commitLists();
    listsReordered = true;
}

void
ResidentTransport::transport() {
    if ( levelsChanged ) {
        giveLevels();
    }
    transportRef->transport(listsReordered);
    listsReordered = false;
    resident = true;
    radianceRead = false;
}

void
ResidentTransport::readRadiance(RefinementThreads *threadsRef) {
    if ( radianceRead ) {
        return;
    }
    transportRef->readRadiance();
    threadsRef->forBlocks(levels.size(), ELEMENTS_PER_BLOCK, [&](int /*w*/, long int first, long int end) {
        for ( long int i = first; i < end; i++ ) {
            if ( levels.get(i) >= 0 ) {
                /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function;
                /// never deleted here.
                GalerkinElement *elementRef = galerkinStateRef->getElements()->getElement(static_cast<int>(i));
                transportRef->copyRadiance(
                    static_cast<int>(i), elementRef->isCluster(), elementRef->isCluster() ? 1 : elementRef->getBasisSize(),
                    elementRef->getRadiance());
            }
        }
    });
    radianceRead = true;
}
