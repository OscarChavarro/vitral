#ifndef __REFINEMENT_COMMIT__
#define __REFINEMENT_COMMIT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/InteractionCounts.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementGroup.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementThreads.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWaves.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/ResidentTransport.h"

class Interaction;

/**
The second half of a parallel Jacobi iteration: does what RefinementWaves
found, and transports light over the resulting links, with the result of the
serial refinement (HierarchicalRefinementStrategy::refineInteractionsRecursive)
bit for bit. What depends on the order of the serial refinement is
- the lists of links: a refined link leaves its list, and each new link is
  appended to the list of its receiver,
- the ids of the new elements, and the warnings, and
- the sum of the light that each element receives, in the order in which the
  serial refinement accepts its links.

The groups are cut into sections of consecutive ones, that are processed at the
same time: each one leaves, in its order, its new links by owner (the worker
that appends to the lists of a receiver) and its events. Then the events are
done in the order of the sections, and each owner appends its links, in the
same order.

Light goes to each element from its own list. The list has the order of the
serial sum, except when the refinement of a link of the element creates links
to the element itself (its source was subdivided): they are at the end of the
list, but the serial refinement transports light over them in the place of the
refined link. A group with refined links is thus transported while its section
follows it, and later only the links that other groups append to it.

With other clusters than the isotropic ones, a receiver cluster writes its
surface elements, which other receivers write too, and with importance the
sources are written: light is then transported over one list with every link,
in the serial order (HierarchicalRefinementStrategy::applyLightTransports).

When the state has a light transport (a device that keeps the links), no light
is transported here: the transport gets the new links and lists, and of each
group with links to itself, the order in which it would be transported.
*/
class RefinementCommit {
  private:
    static constexpr int SECTIONS_PER_THREAD = 8;
    static constexpr long int CANDIDATES_FOR_SEVERAL_SECTIONS = 16384;
    static constexpr long int LINKS_PER_BLOCK = 2048;
    static constexpr long int GROUPS_PER_BLOCK = 512;

    /** A run of roots, the ones of one group (maybe none) */
    class GroupRoots {
      private:
        long int group;
        int firstRoot;
        int endRoot;

      public:
        GroupRoots() : group(0), firstRoot(0), endRoot(0) {}
        GroupRoots(long int inGroup, int inFirstRoot, int inEndRoot) : group(inGroup), firstRoot(inFirstRoot), endRoot(inEndRoot) {}
        long int getGroup() const { return group; }
        int getFirstRoot() const { return firstRoot; }
        int getEndRoot() const { return endRoot; }
    };

    /** What must be done in the serial order: ids for the children of an element, or warnings about a pair */
    class Event {
      private:
        int element;
        int source; // -1 for the ids
        int warnings;

      public:
        Event() : element(0), source(-1), warnings(0) {}
        explicit Event(int inElement) : element(inElement), source(-1), warnings(0) {}
        Event(int inReceiver, int inSource, int inWarnings) : element(inReceiver), source(inSource), warnings(inWarnings) {}
        int getElement() const { return element; }
        int getSource() const { return source; }
        int getWarnings() const { return warnings; }
    };

    /** What a section leaves for later */
    class Section {
      private:
        java::ArrayList<Event> events;
        InteractionCounts counts;
        /// ARENA: links of the `GalerkinLinkTable` of the state.
        java::ArrayList<Interaction *> transports;
        /// ARENA: links of the `GalerkinLinkTable` of the state.
        java::ArrayList<Interaction *> refinedLinks;
        java::ArrayList<ResidentTransport::ReorderedGroup> reorderedGroups;
        java::ArrayList<int> reorderedRows;

      public:
        Section() : events(), counts(), transports(), refinedLinks(), reorderedGroups(), reorderedRows() {}
        java::ArrayList<Event> &getEvents() { return events; }
        InteractionCounts &getCounts() { return counts; }
        java::ArrayList<Interaction *> &getTransports() { return transports; }
        java::ArrayList<Interaction *> &getRefinedLinks() { return refinedLinks; }
        java::ArrayList<ResidentTransport::ReorderedGroup> &getReorderedGroups() { return reorderedGroups; }
        java::ArrayList<int> &getReorderedRows() { return reorderedRows; }
    };

    /// BORROW: state of the solve; outlives this object; never deleted here.
    GalerkinState *galerkinStateRef;
    const double epsilon;
    /// BORROW: threads of the iteration; outlive this object; never deleted here.
    RefinementThreads *threadsRef;
    /// BORROW: refinement of the iteration; outlives this object; never deleted here.
    const RefinementWaves *wavesRef;
    /// BORROW: groups of the iteration; outlive this object; never deleted here.
    const java::ArrayList<RefinementGroup> *groupsRef;
    const bool gathers; // Each element from its own list
    /// BORROW: light transport of the state, or null; outlives this object; never deleted here.
    ResidentTransport *residentRef;
    int numberOfSections;
    int numberOfOwners;
    java::ArrayList<GroupRoots> groupsToFollow;
    /// OWN: deleted in `RefinementCommit::~RefinementCommit`.
    Section *sections;
    /// OWN: deleted in `RefinementCommit::~RefinementCommit`. Rows of the new links of the section
    /// s for the owner o, at s * numberOfOwners + o.
    java::ArrayList<int> *newLinks;
    java::ArrayList<int> gathered; // By element number: links of its list already transported

    // Not copyable: declared, not defined
    RefinementCommit(const RefinementCommit &);
    RefinementCommit &operator=(const RefinementCommit &);

    void findGroupsToFollow();
    void followSection(int section);
    void followGroup(int section, const GroupRoots &roots);

    /// BORROW: `groupElementRef`: valid during the call; never deleted here.
    int followCandidate(int section, int candidate, const GalerkinElement *groupElementRef);
    void doEvents();
    void appendLinks();
    void gather(const java::ArrayList<RefinementGroup> &groups);

    /// BORROW: `linkRef`: valid during the call; never deleted here.
    void gatherLink(int section, const Interaction *linkRef);
    void markUsedBasis(const java::ArrayList<RefinementGroup> &groups);
    void giveLists(const java::ArrayList<RefinementGroup> &groups);
    void transportInOrder();

  public:
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    /// BORROW: `inThreadsRef`: kept in attribute `threadsRef` (see its owner); never deleted here.
    /// BORROW: `inWavesRef`: kept in attribute `wavesRef` (see its owner); never deleted here.
    /// BORROW: `inGroupsRef`: kept in attribute `groupsRef` (see its owner); never deleted here.
    RefinementCommit(
        GalerkinState *inGalerkinStateRef,
        RefinementThreads *inThreadsRef,
        const RefinementWaves *inWavesRef,
        const java::ArrayList<RefinementGroup> *inGroupsRef,
        double inEpsilon);
    ~RefinementCommit();

    /**
    @param parentElementRef the element whose links, and the ones below it, are
    the groups
    */
    /// BORROW: `parentElementRef`: valid during the call; never deleted here.
    void
    commit(const GalerkinElement *parentElementRef);
};

#endif
