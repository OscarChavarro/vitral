#include "java/util/ArrayList.txx"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementCommit.h"

// Definition of the constants, needed when they are bound to a reference (C++11)
constexpr int RefinementCommit::SECTIONS_PER_THREAD;
constexpr long int RefinementCommit::CANDIDATES_FOR_SEVERAL_SECTIONS;
constexpr long int RefinementCommit::LINKS_PER_BLOCK;
constexpr long int RefinementCommit::GROUPS_PER_BLOCK;

RefinementCommit::RefinementCommit(
    GalerkinState *inGalerkinStateRef,
    RefinementThreads *inThreadsRef,
    const RefinementWaves *inWavesRef,
    const java::ArrayList<RefinementGroup> *inGroupsRef,
    const double inEpsilon) :
    galerkinStateRef(inGalerkinStateRef),
    epsilon(inEpsilon),
    threadsRef(inThreadsRef),
    wavesRef(inWavesRef),
    groupsRef(inGroupsRef),
    gathers(inGalerkinStateRef->getClusteringStrategy() == GalerkinClusteringStrategy::ISOTROPIC
        && !inGalerkinStateRef->getImportanceDriven()),
    residentRef(inGalerkinStateRef->getResidentTransport()),
    numberOfSections(1),
    numberOfOwners(1),
    groupsToFollow(),
    sections(nullptr),
    newLinks(nullptr),
    gathered()
{
    findGroupsToFollow();
    if ( threadsRef->getNumberOfThreads() > 1 && wavesRef->getCandidates().size() >= CANDIDATES_FOR_SEVERAL_SECTIONS ) {
        numberOfOwners = threadsRef->getNumberOfThreads();
        numberOfSections = SECTIONS_PER_THREAD * numberOfOwners;
    }
    sections = new Section[numberOfSections];
    newLinks = new java::ArrayList<int>[static_cast<long int>(numberOfSections) * numberOfOwners];
}

RefinementCommit::~RefinementCommit() {
    delete[] sections;
    delete[] newLinks;
}

/**
The groups with roots, or all of them when the list of every link is needed
*/
void
RefinementCommit::findGroupsToFollow() {
    int root = 0;
    for ( long int g = 0; g < groupsRef->size(); g++ ) {
        const int firstRoot = root;
        while ( root < wavesRef->getNumberOfRoots() && wavesRef->getItemOfRoot(root) < groupsRef->get(g).getEndItem() ) {
            root++;
        }
        if ( root > firstRoot || !gathers ) {
            groupsToFollow.add(GroupRoots(g, firstRoot, root));
        } else if ( root == wavesRef->getNumberOfRoots() ) {
            return;
        }
    }
}

/**
The light transport of a link of the group that the section follows or, when
it is done elsewhere, its place in the order of the group
*/
void
RefinementCommit::gatherLink(const int section, const Interaction *linkRef) {
    if ( residentRef != nullptr ) {
        sections[section].getReorderedRows().add(linkRef->getRow());
    } else {
        HierarchicalRefinementStrategy::receiverLightTransport(linkRef, nullptr, nullptr, nullptr, galerkinStateRef, epsilon);
    }
}

/**
Follows a candidate and the ones below it, in the order of the serial
refinement
@return the number of new links to the element of the group
*/
int
RefinementCommit::followCandidate(const int section, const int candidate, const GalerkinElement *groupElementRef) {
    const RefinementCandidate &current = wavesRef->getCandidates().get(candidate);
    java::ArrayList<Event> &events = sections[section].getEvents();
    if ( current.getNodesTooClose() > 0 ) {
        events.add(Event(current.getReceiver(), current.getSource(), current.getNodesTooClose()));
    }
    if ( current.getOutcome() == RefinementCandidate::REJECTED ) {
        return 0;
    }
    if ( current.getOutcome() == RefinementCandidate::ACCEPTED ) {
        /// ARENA: link of the `GalerkinLinkTable` of the state.
        Interaction *linkRef = galerkinStateRef->getLinks()->getLink(current.getResultRow());
        Interaction::count(linkRef, 1, &sections[section].getCounts());
        newLinks[static_cast<long int>(section) * numberOfOwners + current.getReceiver() % numberOfOwners].add(current.getResultRow());
        const bool ofGroup = current.getReceiver() == groupElementRef->getNumber();
        if ( !gathers ) {
            sections[section].getTransports().add(linkRef);
        } else if ( ofGroup ) {
            gatherLink(section, linkRef);
        }
        return ofGroup ? 1 : 0;
    }

    if ( current.getSubdivision() == InteractionEvaluationCode::REGULAR_SUBDIVIDE_RECEIVER ) {
        events.add(Event(current.getReceiver()));
    } else if ( current.getSubdivision() == InteractionEvaluationCode::REGULAR_SUBDIVIDE_SOURCE ) {
        events.add(Event(current.getSource()));
    }
    int linksOfGroup = 0;
    for ( int i = 0; i < current.getNumberOfChildren(); i++ ) {
        linksOfGroup += followCandidate(section, current.getResultRow() + i, groupElementRef);
    }
    return linksOfGroup;
}

/**
Takes the refined links out of the list of the group
*/
void
RefinementCommit::followGroup(const int section, const GroupRoots &roots) {
    const RefinementGroup &group = groupsRef->get(roots.getGroup());
    /// BORROW: result of `RefinementGroup::getElement`; valid in this function; never deleted here.
    const GalerkinElement *elementRef = group.getElement();
    java::ArrayList<int> &reorderedRows = sections[section].getReorderedRows();
    const long int firstReorderedRow = reorderedRows.size();
    int root = roots.getFirstRoot();
    int kept = 0;
    int created = 0;
    for ( int i = 0; i < group.getNumberOfItems(); i++ ) {
        /// ARENA: link of the `GalerkinLinkTable` of the state.
        Interaction *linkRef = elementRef->getInteraction(i);
        if ( root < roots.getEndRoot() && wavesRef->getItemOfRoot(root) == group.getFirstItem() + i ) {
            created += followCandidate(section, root, elementRef);
            Interaction::count(linkRef, -1, &sections[section].getCounts());
            sections[section].getRefinedLinks().add(linkRef);
            root++;
            continue;
        }
        if ( gathers ) {
            gatherLink(section, linkRef);
        } else {
            sections[section].getTransports().add(linkRef);
        }
        if ( kept != i ) {
            elementRef->setInteraction(kept, linkRef);
        }
        kept++;
    }
    elementRef->truncateInteractions(kept);
    if ( residentRef != nullptr ) {
        if ( created > 0 ) {
            sections[section].getReorderedGroups().add(
                ResidentTransport::ReorderedGroup(elementRef->getNumber(), firstReorderedRow, kept + created));
        } else {
            // The order is the one of the list
            while ( reorderedRows.size() > firstReorderedRow ) {
                reorderedRows.remove(reorderedRows.size() - 1);
            }
        }
    } else if ( gathers ) {
        gathered.set(elementRef->getNumber(), kept + created);
    }
}

void
RefinementCommit::followSection(const int section) {
    const long int first = groupsToFollow.size() * section / numberOfSections;
    const long int end = groupsToFollow.size() * (section + 1) / numberOfSections;
    for ( long int i = first; i < end; i++ ) {
        followGroup(section, groupsToFollow.get(i));
    }
    if ( !sections[section].getRefinedLinks().isEmpty() ) {
        galerkinStateRef->getLinks()->release(sections[section].getRefinedLinks());
    }
}

void
RefinementCommit::doEvents() {
    /// BORROW: result of `GalerkinState::getElements`; valid in this function; never deleted here.
    const GalerkinElementTable *elementsRef = galerkinStateRef->getElements();
    // The new elements were counted when they were created, but the ids of
    // the serial refinement are consecutive
    int numberOfNewElements = 0;
    for ( int pass = 0; pass < 2; pass++ ) {
        // The first pass only counts the elements, to know their first id
        int nextId = GalerkinElement::getNumberOfElements() + 1 - numberOfNewElements;
        for ( int s = 0; s < numberOfSections; s++ ) {
            const java::ArrayList<Event> &events = sections[s].getEvents();
            for ( long int i = 0; i < events.size(); i++ ) {
                const Event &event = events.get(i);
                /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function;
                /// never deleted here.
                const GalerkinElement *elementRef = elementsRef->getElement(event.getElement());
                if ( event.getSource() >= 0 ) {
                    for ( int k = 0; pass == 1 && k < event.getWarnings(); k++ ) {
                        FormFactorStrategy::reportNodesTooClose(elementRef, elementsRef->getElement(event.getSource()));
                    }
                    continue;
                }
                /// BORROW: result of `GalerkinElement::getRegularSubElements`; valid in this
                /// function; never deleted here.
                GalerkinElement **childrenRef = elementRef->getRegularSubElements();
                if ( childrenRef[0]->getId() > 0 ) {
                    continue;
                }
                for ( int k = 0; k < 4; k++ ) {
                    // -1 marks the ones that were counted
                    if ( pass == 1 ) {
                        childrenRef[k]->setId(nextId++);
                    } else if ( childrenRef[k]->getId() == 0 ) {
                        childrenRef[k]->setId(-1);
                        numberOfNewElements++;
                    }
                }
            }
        }
        if ( pass == 1 && nextId != GalerkinElement::getNumberOfElements() + 1 ) {
            Logger::reportMessage("RefinementCommit", Logger::FATAL_ERROR, "doEvents", "Element ids out of the serial order");
        }
    }
}

/**
Appends the new links to the lists of their receivers, each owner the ones of
its receivers
*/
void
RefinementCommit::appendLinks() {
    /// BORROW: result of `GalerkinState::getLinks`; valid in this function; never deleted here.
    GalerkinLinkTable *linksRef = galerkinStateRef->getLinks();
    /// OWN: deleted in this function.
    java::ArrayList<int> *unusedSources = new java::ArrayList<int>[numberOfOwners];
    threadsRef->forBlocks(numberOfOwners, 1, [&](int /*w*/, long int owner, long int /*end*/) {
        for ( int s = 0; s < numberOfSections; s++ ) {
            const java::ArrayList<int> &rows = newLinks[static_cast<long int>(s) * numberOfOwners + owner];
            for ( long int i = 0; i < rows.size(); i++ ) {
                /// ARENA: link of the `GalerkinLinkTable` of the state.
                const Interaction *linkRef = linksRef->getLink(rows.get(i));
                linkRef->getReceiverElement()->addInteraction(linkRef);
                if ( gathers && linkRef->getSourceElement()->getBasisUsed() == 0 ) {
                    unusedSources[owner].add(rows.get(i));
                }
            }
        }
    });
    for ( int owner = 0; owner < numberOfOwners; owner++ ) {
        for ( long int i = 0; i < unusedSources[owner].size(); i++ ) {
            HierarchicalRefinementStrategy::sourceLightTransport(linksRef->getLink(unusedSources[owner].get(i)), galerkinStateRef);
        }
    }
    delete[] unusedSources;
}

/**
Each element receives the light of the links of its list, in their order
*/
void
RefinementCommit::gather(const java::ArrayList<RefinementGroup> &groups) {
    const long int numberOfItems = RefinementGroup::countItems(groups);
    threadsRef->forBlocks(numberOfItems, LINKS_PER_BLOCK, [&](int /*w*/, long int first, long int end) {
        // The groups that start in the block
        long int g = RefinementGroup::find(groups, first);
        if ( groups.get(g).getFirstItem() < first ) {
            g++;
        }
        for ( ; g < groups.size() && groups.get(g).getFirstItem() < end; g++ ) {
            /// BORROW: result of `RefinementGroup::getElement`; valid in this function; never
            /// deleted here.
            const GalerkinElement *elementRef = groups.get(g).getElement();
            const int done = gathered.isEmpty() ? 0 : gathered.get(elementRef->getNumber());
            for ( int i = done; i < groups.get(g).getNumberOfItems(); i++ ) {
                HierarchicalRefinementStrategy::receiverLightTransport(
                    elementRef->getInteraction(i), nullptr, nullptr, nullptr, galerkinStateRef, epsilon);
            }
        }
    });
}

/**
What receiverLightTransport does besides the transport: every link of an
element has the same number of basis functions on it
*/
void
RefinementCommit::markUsedBasis(const java::ArrayList<RefinementGroup> &groups) {
    threadsRef->forBlocks(groups.size(), GROUPS_PER_BLOCK, [&](int /*w*/, long int first, long int end) {
        for ( long int g = first; g < end; g++ ) {
            /// ARENA: link of the `GalerkinLinkTable` of the state.
            const Interaction *linkRef = groups.get(g).getElement()->getInteraction(0);
            /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never
            /// deleted here.
            GalerkinElement *receiverRef = linkRef->getReceiverElement();
            const int used = java::Math::min(linkRef->getNumberOfBasisFunctionsOnReceiver(), receiverRef->getBasisSize());
            if ( used > receiverRef->getBasisUsed() ) {
                receiverRef->setBasisUsed(static_cast<char>(used));
            }
        }
    });
}

/**
Gives the light transport of the state what the iteration changed
*/
void
RefinementCommit::giveLists(const java::ArrayList<RefinementGroup> &groups) {
    java::ArrayList<int> rows;
    java::ArrayList<ResidentTransport::ReorderedGroup> reorderedGroups;
    java::ArrayList<int> reorderedRows;
    if ( residentRef->isWithoutLinks() ) {
        for ( long int g = 0; g < groups.size(); g++ ) {
            for ( int i = 0; i < groups.get(g).getNumberOfItems(); i++ ) {
                rows.add(groups.get(g).getElement()->getInteraction(i)->getRow());
            }
        }
    } else {
        for ( long int i = 0; i < static_cast<long int>(numberOfSections) * numberOfOwners; i++ ) {
            rows.addAll(newLinks[i]);
        }
    }
    for ( int s = 0; s < numberOfSections; s++ ) {
        const long int firstRow = reorderedRows.size();
        const java::ArrayList<ResidentTransport::ReorderedGroup> &ofSection = sections[s].getReorderedGroups();
        for ( long int i = 0; i < ofSection.size(); i++ ) {
            reorderedGroups.add(ResidentTransport::ReorderedGroup(
                ofSection.get(i).getElement(), firstRow + ofSection.get(i).getFirstRow(), ofSection.get(i).getNumberOfRows()));
        }
        reorderedRows.addAll(sections[s].getReorderedRows());
    }
    residentRef->giveLists(groups, rows, reorderedGroups, reorderedRows, threadsRef);
    markUsedBasis(groups);
}

void
RefinementCommit::transportInOrder() {
    java::ArrayList<Interaction *> transports;
    for ( int s = 0; s < numberOfSections; s++ ) {
        transports.addAll(sections[s].getTransports());
        sections[s].getTransports().dispose();
    }
    HierarchicalRefinementStrategy::applyLightTransports(
        &transports, galerkinStateRef, threadsRef->getNumberOfThreads(), epsilon);
}

void
RefinementCommit::commit(const GalerkinElement *parentElementRef) {
    if ( gathers && galerkinStateRef->getIterationNumber() <= 1 ) {
        // The sources of the initial links
        for ( long int g = 0; g < groupsRef->size(); g++ ) {
            for ( int i = 0; i < groupsRef->get(g).getNumberOfItems(); i++ ) {
                HierarchicalRefinementStrategy::sourceLightTransport(groupsRef->get(g).getElement()->getInteraction(i), galerkinStateRef);
            }
        }
    }
    if ( gathers && wavesRef->getNumberOfRoots() > 0 ) {
        gathered.ensureCapacity(galerkinStateRef->getElements()->size());
        for ( int i = 0; i < galerkinStateRef->getElements()->size(); i++ ) {
            gathered.add(0);
        }
    }

    threadsRef->forBlocks(numberOfSections, 1, [&](int /*w*/, long int section, long int /*end*/) {
        followSection(static_cast<int>(section));
    });
    if ( wavesRef->getNumberOfRoots() > 0 ) {
        for ( int s = 0; s < numberOfSections; s++ ) {
            Interaction::addCounts(sections[s].getCounts());
        }
        doEvents();
        appendLinks();
    }

    if ( residentRef != nullptr ) {
        if ( wavesRef->getNumberOfRoots() > 0 || residentRef->isWithoutLinks() ) {
            java::ArrayList<RefinementGroup> changedGroups;
            RefinementGroup::collect(parentElementRef, &changedGroups);
            giveLists(changedGroups);
        }
    } else if ( !gathers ) {
        transportInOrder();
    } else if ( wavesRef->getNumberOfRoots() > 0 ) {
        java::ArrayList<RefinementGroup> changedGroups;
        RefinementGroup::collect(parentElementRef, &changedGroups);
        gather(changedGroups);
    } else {
        gather(*groupsRef);
    }
}
