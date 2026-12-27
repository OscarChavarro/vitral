#ifndef __REFINEMENT_GROUP__
#define __REFINEMENT_GROUP__

#include "java/util/ArrayList.h"

class GalerkinElement;

/**
An element with links in a parallel Jacobi iteration. The links of all the
groups are numbered one after the other (the items of the iteration), in the
order in which the serial refinement visits them: the ones of a group are
numberOfItems consecutive ones from firstItem
*/
class RefinementGroup {
  private:
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    const GalerkinElement *elementRef;
    long int firstItem;
    long int numberOfItems;

  public:
    RefinementGroup();
    /// ARENA: `inElementRef`: element of the `GalerkinElementTable` of the state; deleted with its
    /// tree by the solver.
    RefinementGroup(const GalerkinElement *inElementRef, long int inFirstItem, long int inNumberOfItems);

    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    const GalerkinElement *getElement() const;
    long int getFirstItem() const;
    long int getNumberOfItems() const;
    /** @return one past the last item */
    long int getEndItem() const;

    /**
    Appends the groups of the element and of the ones below it, in the order
    of the serial refinement (HierarchicalRefinementStrategy::refineInteractionsRecursive)
    */
    /// ARENA: `parentElementRef`: element of the `GalerkinElementTable` of the state; deleted with
    /// its tree by the solver.
    /// BORROW: `groupsRef`: valid during the call; never deleted here.
    static void
    collect(const GalerkinElement *parentElementRef, java::ArrayList<RefinementGroup> *groupsRef);

    /** @return the number of items of the groups */
    static long int
    countItems(const java::ArrayList<RefinementGroup> &groups);

    /** @return the index of the first group that ends after the item */
    static long int
    find(const java::ArrayList<RefinementGroup> &groups, long int item);
};

inline
RefinementGroup::RefinementGroup() : elementRef(nullptr), firstItem(0), numberOfItems(0) {
}

inline
RefinementGroup::RefinementGroup(const GalerkinElement *inElementRef, long int inFirstItem, long int inNumberOfItems) : elementRef(inElementRef), firstItem(inFirstItem), numberOfItems(inNumberOfItems) {
}

inline const GalerkinElement *
RefinementGroup::getElement() const {
    return elementRef;
}

inline long int
RefinementGroup::getFirstItem() const {
    return firstItem;
}

inline long int
RefinementGroup::getNumberOfItems() const {
    return numberOfItems;
}

inline long int
RefinementGroup::getEndItem() const {
    return firstItem + numberOfItems;
}

#endif
