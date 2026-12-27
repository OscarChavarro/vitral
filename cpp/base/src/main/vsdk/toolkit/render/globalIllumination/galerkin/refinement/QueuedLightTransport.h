#ifndef __QUEUED_LIGHT_TRANSPORT__
#define __QUEUED_LIGHT_TRANSPORT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/InteractionEvaluationCode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LightTransportElement.h"

/**
The links and the radiance of a Jacobi solve kept by other processor, as a
device does, which asks the oracle about every link, gathers the light over
them, and pushes and pulls it along the hierarchy. In the exact arithmetic of
the host, in the order that the host gives, they are the results of
HierarchicalRefinementStrategy and of GalerkinBasis::pushPullRadiance, with
isotropic clusters and no importance.

It works beside a QueuedLinkEvaluator and with its elements and its radiance:
an element is given to the evaluator first. ResidentTransport uses it, in this
order:
1. `start`, once.
2. When the hierarchy grows: `addElements`, `setElement` for each new one, and
   `commitElements`.
3. In an iteration: `evaluateLinks` and `getDecision`. Then, when the links
   changed, `reserveLinks`, and `placeLinks`, `setLink`, `commitLinks` for each
   group of new links; `placeLists`, `setGroup`, `setItem`, `commitLists`. When
   the hierarchy changed, `setLevels`. At the end, `transport`.
4. `readRadiance` and `copyRadiance`, when the host wants the solution.
The methods named `set*` and `get*` and `copyRadiance` are called from any
threads at the same time, except `setClusterChildren` and `setLevels`; the
other ones by one thread, and they return when the work is done.
*/
class QueuedLightTransport {
  public:
    virtual ~QueuedLightTransport() {}

    /**
    @param epsilon the filters of push and pull smaller than this are not used
    */
    virtual void
    start(int coefficientsPerElement, int coefficientsPerLink, double epsilon) = 0;

    /** The numbers of the children of each cluster, one cluster after the other */
    virtual void
    setClusterChildren(const java::ArrayList<int> &children) = 0;

    /** The elements [first, end) are to be given; the earlier ones do not change */
    virtual void
    addElements(int first, int end) = 0;

    virtual void
    setElement(int number, const LightTransportElement &element) = 0;

    /**
    Makes the new elements the children of their parents.
    @param pushesRadiance whether their radiance is to be pushed from the one of
    their parents, which are earlier ones: GalerkinElement::regularSubDivide.
    Otherwise the evaluator got it from the host
    */
    virtual void
    commitElements(bool pushesRadiance) = 0;

    /**
    @param elements the numbers of the ones in the hierarchy, from the top to
    the leaves
    @param ends the end in `elements` of each level: its elements are below
    the ones of the previous level
    */
    virtual void
    setLevels(const java::ArrayList<int> &elements, const java::ArrayList<int> &ends) = 0;

    /** Makes room for the links with a row smaller than `rows`, with the ones that there are */
    virtual void
    reserveLinks(int rows) = 0;

    /** The most links of a group */
    virtual int
    getLinksPerGroup() const = 0;

    virtual void
    placeLinks(int numberOfLinks) = 0;

    /** @param row the one of the link in the table, and its name in the lists */
    virtual void
    setLink(int index, int row, const GalerkinLinkTable &links) = 0;

    virtual void
    commitLinks() = 0;

    /**
    New lists of links: one for each group, an element with links. The items
    are the ones of RefinementGroup, and after them there are
    `numberOfReorderedItems` for `transport`
    */
    virtual void
    placeLists(int numberOfGroups, long int numberOfItems, long int numberOfReorderedItems) = 0;

    /**
    @param reorderedItem the place of its first reordered item
    @param numberOfReorderedItems the first links of the group have other order
    in the next transport, the one of these items; later, the one of its list
    */
    virtual void
    setGroup(
        int group,
        int element,
        long int firstItem,
        int numberOfItems,
        long int reorderedItem,
        int numberOfReorderedItems) = 0;

    virtual void
    setItem(long int item, int linkRow) = 0;

    virtual void
    commitLists() = 0;

    /** Asks the oracle about the link of each item, with the settings of the evaluator */
    virtual void
    evaluateLinks() = 0;

    virtual InteractionEvaluationCode
    getDecision(long int item) const = 0;

    /**
    Gathers the light of the links of each group, in their order, and gives
    every element its new radiance. The elements of the evaluator have it for
    the next iteration, with the maximum radiance below each cluster
    @param usesReorderedItems whether the lists are the ones that `commitLists`
    has just given
    */
    virtual void
    transport(bool usesReorderedItems) = 0;

    virtual void
    readRadiance() = 0;

    /** The radiance that `readRadiance` read: for a cluster, only one coefficient */
    /// BORROW: `radianceRef`: valid during the call; never deleted here.
    virtual void
    copyRadiance(int number, bool isCluster, int count, ColorRgb *radianceRef) const = 0;
};

#endif
