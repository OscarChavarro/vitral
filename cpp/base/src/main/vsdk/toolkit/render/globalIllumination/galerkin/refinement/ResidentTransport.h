#ifndef __RESIDENT_TRANSPORT__
#define __RESIDENT_TRANSPORT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/QueuedLightTransport.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementGroup.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementThreads.h"

/**
The links and the radiance of a solve in a QueuedLightTransport (a device).
The host keeps the hierarchy and its own links, which the refinement changes,
and this object tells the transport what changed. After the first iteration
the host does not have the radiance: `readRadiance` brings it.
*/
class ResidentTransport {
  public:
    /** The first links of a group in the order of the serial refinement, when its list has other one */
    class ReorderedGroup {
      private:
        int element;
        long int firstRow;
        int numberOfRows;

      public:
        ReorderedGroup() : element(0), firstRow(0), numberOfRows(0) {}
        ReorderedGroup(int inElement, long int inFirstRow, int inNumberOfRows) :
            element(inElement), firstRow(inFirstRow), numberOfRows(inNumberOfRows) {}
        int getElement() const { return element; }
        /** In the list of rows given with the groups */
        long int getFirstRow() const { return firstRow; }
        int getNumberOfRows() const { return numberOfRows; }
    };

  private:
    static constexpr long int ELEMENTS_PER_BLOCK = 512;
    static constexpr long int ITEMS_PER_BLOCK = 4096;
    static constexpr long int GROUPS_PER_BLOCK = 512;
    static constexpr long int LINKS_PER_BLOCK = 1024;

    /// BORROW: state of the solve; outlives this object; never deleted here.
    GalerkinState *galerkinStateRef;
    /// BORROW: transport of the host; must outlive the solve; never deleted here.
    QueuedLightTransport *transportRef;
    const bool readsEachIteration;
    java::ArrayList<int> levels; // Of each element: 0 for the top cluster, -1 out of the hierarchy
    java::ArrayList<int> firstClusterChildren; // Of each element of the start, in the list of children
    java::ArrayList<RefinementGroup> groups; // The ones of the last `giveLists`
    bool levelsChanged;
    bool resident;
    bool linksGiven;
    bool listsReordered;
    bool radianceRead;

    // Not copyable: declared, not defined
    ResidentTransport(const ResidentTransport &);
    ResidentTransport &operator=(const ResidentTransport &);

    /// BORROW: `elementRef`, `childrenRef`: valid during the call; never deleted here.
    void
    startHierarchy(const GalerkinElement *elementRef, int level, java::ArrayList<int> *childrenRef);

    LightTransportElement
    describe(int number) const;

    void
    giveLevels();

    /// BORROW: `threadsRef`: valid during the call; never deleted here.
    void
    giveLinks(const java::ArrayList<int> &rows, RefinementThreads *threadsRef);

  public:
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    /// BORROW: `inTransportRef`: kept in attribute `transportRef` (see its owner); never deleted
    /// here.
    ResidentTransport(GalerkinState *inGalerkinStateRef, QueuedLightTransport *inTransportRef, bool inReadsEachIteration);

    /** Whether the transport has the radiance, and not the host */
    bool isResident() const;

    /** Whether the host has the radiance of the last iteration */
    bool isRadianceRead() const;

    /** Whether the host wants the radiance after each iteration */
    bool isReadEachIteration() const;

    /**
    Gives the transport the elements that it does not have and the evaluator
    has: the ones of the start, or the children of the last subdivision
    */
    /// BORROW: `threadsRef`: valid during the call; never deleted here.
    void
    addNewElements(double epsilon, RefinementThreads *threadsRef);

    /** Asks the oracle about the links of the groups, the ones of the last `giveLists` */
    void
    evaluateLinks();

    InteractionEvaluationCode
    getDecision(long int item) const;

    /**
    Gives the transport the lists of an iteration that changed them, and the
    new links
    @param newGroups the ones after the changes
    @param newLinks rows of the new links
    @param reorderedGroups in the order of `newGroups`
    */
    /// BORROW: `threadsRef`: valid during the call; never deleted here.
    void
    giveLists(
        const java::ArrayList<RefinementGroup> &newGroups,
        const java::ArrayList<int> &newLinks,
        const java::ArrayList<ReorderedGroup> &reorderedGroups,
        const java::ArrayList<int> &reorderedRows,
        RefinementThreads *threadsRef);

    /** Whether the transport has no links yet: `giveLists` is needed even without changes */
    bool isWithoutLinks() const;

    /**
    The groups of the last `giveLists`: the next iteration starts with them,
    because only the refinement changes the lists
    */
    const java::ArrayList<RefinementGroup> &getGroups() const;

    /** The light transport of the iteration */
    void
    transport();

    /** Copies the radiance to the elements of the host */
    /// BORROW: `threadsRef`: valid during the call; never deleted here.
    void
    readRadiance(RefinementThreads *threadsRef);
};

#endif
