#include <cstdio>

#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityLocator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygonBuilder.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterRefinement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleSplitter.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/ParallelJacobiSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"

ParallelJacobiSolver::PhaseTask::PhaseTask(ParallelJacobiSolver *inSolverRef, Phase inPhase):
    WorkerPool::Task(),
    solverRef(inSolverRef),
    phase(inPhase)
{
}

void
ParallelJacobiSolver::PhaseTask::work(int worker) {
    solverRef->workOnPhase(phase, worker);
}

ParallelJacobiSolver::ParallelJacobiSolver(
    const DiscontinuityMeshingConfiguration &inConfiguration,
    const java::ArrayList<PatchMesh *> *inMeshesRef,
    const GalerkinGeometryTable *geometriesRef,
    int clusterRoot,
    const java::ArrayList<PatchMesh *> &meshesByFace,
    const GalerkinVisibilityQuery *inVisibilityQueryRef,
    const GalerkinRadiometry &radiometry,
    int firstElementId):
    configuration(inConfiguration),
    meshesRef(inMeshesRef),
    clusters(geometriesRef, clusterRoot, meshesByFace),
    clusterLinks(),
    clusterRelinkResults(nullptr),
    clusterGatherHeads(nullptr),
    clusterGatherNext(nullptr),
    clusterGatherTasks(nullptr),
    clusterGatherTaskCount(0),
    visibilityQueryRef(inVisibilityQueryRef),
    receiverRule(RECEIVER_CUBATURE_DEGREE, CubatureFamily::NON_PRODUCT),
    sourceRule(SOURCE_CUBATURE_DEGREE, CubatureFamily::NON_PRODUCT),
    numberOfThreads(inConfiguration.resolveNumberOfThreads()),
    minimumArea(radiometry.getTotalArea() * inConfiguration.getMinimumElementArea()),
    powerErrorThresholdNumerator(
        radiometry.getMaxSelfEmittedPower().maximumComponent() * inConfiguration.getLinkErrorThreshold()),
    classifier(inConfiguration.getDiscontinuities() == DiscontinuityMeshingConfiguration::EVENT_DISCONTINUITIES),
    scratch(),
    pool(nullptr),
    memoryGuard(inConfiguration.resolveMemoryLimitBytes(MemoryGuard::physicalBytes())),
    sources(),
    occluderIndex(nullptr),
    currentLevel(0),
    nextMesh(0),
    nextClusterLink(0),
    nextLocalNode(0),
    localNodeStart(nullptr),
    numberOfElements(firstElementId),
    iterationNumber(0),
    refinementRounds(0),
    numberOfLinks(0),
    epsilon(0.0),
    locationSeconds(0.0),
    globalSeconds(0.0),
    localSeconds(0.0),
    localTriangles(0)
{
    for ( int w = 0; w < numberOfThreads; w++ ) {
        scratch.add(new WorkerScratch(visibilityQueryRef));
    }
    pool = new WorkerPool(numberOfThreads);
}

void
ParallelJacobiSolver::addPair(const ClusterPair &pair, java::ArrayList<ClusterLink> *outputRef) {
    /// BORROW: result of `ClusterEndpoint::getTriangle`; valid in this function; never deleted
    /// here.
    TriangleElement *receiverRef = pair.getReceiver().getTriangle();
    /// BORROW: result of `ClusterEndpoint::getTriangle`; valid in this function; never deleted
    /// here.
    TriangleElement *sourceRef = pair.getSource().getTriangle();
    if ( receiverRef != nullptr && sourceRef != nullptr ) {
        if ( receiverRef->getMesh() == sourceRef->getMesh()
          || !receiverRef->getMesh()->getFace().facing(sourceRef->getMesh()->getFace()) ) return;
        /// OWN: handed to list `links`.
        TriangleLink *link = TriangleFormFactor::createLink(receiverRef, sourceRef, receiverRule, sourceRule,
            classifier, visibilityQueryRef, scratch.get(0), epsilon);
        if ( link != nullptr ) receiverRef->addLink(link);
    } else {
        outputRef->add(ClusterLink(pair, visibilityQueryRef, scratch.get(0), epsilon));
    }
}

void
ParallelJacobiSolver::initialClusterLinks() {
    java::ArrayList<ClusterPair> pairs;
    ClusterPair::buildInitial(clusters.getRoot(), &pairs);
    for ( int i = 0; i < pairs.size(); i++ ) addPair(pairs.get(i), &clusterLinks);
}

void
ParallelJacobiSolver::evaluateClusterLink(int index, WorkerScratch *workRef) {
    const ClusterLink &link = clusterLinks.get(index);
    const ClusterRefinement::Decision decision = ClusterRefinement::decide(
        link.getPair(), link.getTransport(), minimumArea, powerErrorThresholdNumerator);
    if ( decision == ClusterRefinement::KEEP ) return;
    workRef->countLinkToRefine();
    const ClusterEndpoint &endpoint = decision == ClusterRefinement::SPLIT_RECEIVER
        ? link.getPair().getReceiver() : link.getPair().getSource();
    /// BORROW: result of `ClusterEndpoint::getTriangle`; valid in this function; never deleted
    /// here.
    TriangleElement *elementRef = endpoint.getTriangle();
    if ( elementRef != nullptr && elementRef->isLeaf() ) workRef->getSplitRequests()->add(elementRef);
}

void
ParallelJacobiSolver::addRelinkedPair(const ClusterPair &pair, ClusterRelinkResult *outputRef, WorkerScratch *workRef) {
    /// BORROW: result of `ClusterEndpoint::getTriangle`; valid in this function; never deleted
    /// here.
    TriangleElement *receiverRef = pair.getReceiver().getTriangle();
    /// BORROW: result of `ClusterEndpoint::getTriangle`; valid in this function; never deleted
    /// here.
    TriangleElement *sourceRef = pair.getSource().getTriangle();
    if ( receiverRef != nullptr && sourceRef != nullptr ) {
        if ( receiverRef->getMesh() == sourceRef->getMesh()
          || !receiverRef->getMesh()->getFace().facing(sourceRef->getMesh()->getFace()) ) return;
        /// OWN: handed to list `triangles`.
        TriangleLink *link = TriangleFormFactor::createLink(receiverRef, sourceRef, receiverRule, sourceRule,
            classifier, visibilityQueryRef, workRef, epsilon);
        if ( link != nullptr ) outputRef->addTriangle(link);
    } else {
        outputRef->addCluster(ClusterLink(pair, visibilityQueryRef, workRef, epsilon));
    }
}

void
ParallelJacobiSolver::relinkClusterLink(int index, WorkerScratch *workRef) {
    const ClusterLink &link = clusterLinks.get(index);
    const ClusterPair &pair = link.getPair();
    /// BORROW: a member; valid in this function; never deleted here.
    ClusterRelinkResult *outputRef = &clusterRelinkResults[index];
    const ClusterRefinement::Decision decision = ClusterRefinement::decide(
        pair, link.getTransport(), minimumArea, powerErrorThresholdNumerator);
    const ClusterEndpoint &endpoint = decision == ClusterRefinement::SPLIT_RECEIVER
        ? pair.getReceiver() : pair.getSource();
    if ( decision == ClusterRefinement::KEEP || endpoint.getNumberOfChildren() == 0 ) {
        outputRef->keep(&link);
        return;
    }
    for ( int j = 0; j < endpoint.getNumberOfChildren(); j++ ) {
        addRelinkedPair(decision == ClusterRefinement::SPLIT_RECEIVER
            ? ClusterPair(endpoint.getChild(j), pair.getSource())
            : ClusterPair(pair.getReceiver(), endpoint.getChild(j)), outputRef, workRef);
    }
}

void
ParallelJacobiSolver::relinkClusterLinks() {
    const int count = static_cast<int>(clusterLinks.size());
    clusterRelinkResults = new ClusterRelinkResult[count];
    runPhase(Phase::RELINK);
    java::ArrayList<ClusterLink> next;
    for ( int i = 0; i < count; i++ ) clusterRelinkResults[i].mergeInto(&next);
    delete[] clusterRelinkResults;
    clusterRelinkResults = nullptr;
    clusterLinks = next;
}

void
ParallelJacobiSolver::clearClusterReceived(ClusterNode *nodeRef) {
    if ( nodeRef == nullptr ) return;
    nodeRef->setReceivedRadiance(ColorRgb());
    for ( int i = 0; i < nodeRef->getNumberOfChildren(); i++ ) clearClusterReceived(nodeRef->getChild(i));
}

void
ParallelJacobiSolver::gatherClusterReceiver(int index) {
    for ( int i = clusterGatherHeads[index]; i >= 0; i = clusterGatherNext[i] ) {
        const ClusterLink &link = clusterLinks.get(i);
        const ClusterEndpoint &source = link.getPair().getSource();
        const ClusterEndpoint &receiver = link.getPair().getReceiver();
        const ColorRgb &radiance = source.getCluster() != nullptr ? source.getCluster()->getRadiance()
            : source.getTriangle()->getRadiance();
        const ColorRgb contribution = radiance.multiply(link.getTransport().getFormFactor());
        if ( receiver.getCluster() != nullptr ) {
            /// BORROW: result of `ClusterEndpoint::getCluster`; valid in this function; never
            /// deleted here.
            ClusterNode *nodeRef = receiver.getCluster();
            nodeRef->setReceivedRadiance(nodeRef->getReceivedRadiance().add(contribution));
        } else {
            /// BORROW: result of `ClusterEndpoint::getTriangle`; valid in this function; never
            /// deleted here.
            TriangleElement *elementRef = receiver.getTriangle();
            elementRef->setReceivedRadiance(elementRef->getReceivedRadiance().add(contribution));
            elementRef->setClusterReceived(elementRef->getClusterReceived().add(contribution));
        }
    }
}

void
ParallelJacobiSolver::gatherClusterLinks() {
    clearClusterReceived(clusters.getRoot());
    const int keyCount = clusters.getNumberOfClusters() + numberOfElements;
    clusterGatherHeads = new int[keyCount];
    /// OWN: deleted in this function.
    int *tails = new int[keyCount];
    clusterGatherNext = new int[clusterLinks.size()];
    clusterGatherTasks = new int[clusters.getNumberOfClusters()];
    clusterGatherTaskCount = 0;
    for ( int i = 0; i < keyCount; i++ ) clusterGatherHeads[i] = tails[i] = -1;
    for ( int i = 0; i < clusterLinks.size(); i++ ) {
        const ClusterEndpoint &receiver = clusterLinks.get(i).getPair().getReceiver();
        const int id = receiver.getCluster() != nullptr ? receiver.getCluster()->getId()
            : clusters.getNumberOfClusters() + receiver.getTriangle()->getId();
        clusterGatherNext[i] = -1;
        if ( tails[id] < 0 ) clusterGatherHeads[id] = i;
        else clusterGatherNext[tails[id]] = i;
        tails[id] = i;
    }
    delete[] tails;
    for ( int i = 0; i < clusters.getNumberOfClusters(); i++ ) {
        if ( clusterGatherHeads[i] >= 0 ) clusterGatherTasks[clusterGatherTaskCount++] = i;
    }
    runPhase(Phase::GATHER);
    delete[] clusterGatherHeads;
    delete[] clusterGatherNext;
    delete[] clusterGatherTasks;
    clusterGatherHeads = clusterGatherNext = nullptr;
    clusterGatherTasks = nullptr;
    clusterGatherTaskCount = 0;
}

ParallelJacobiSolver::~ParallelJacobiSolver() {
    // The pool threads end before the scratch they use is deleted
    delete pool;
    delete occluderIndex;
    for ( int i = 0; i < scratch.size(); i++ ) {
        delete scratch.get(i);
    }
    for ( int i = 0; i < sources.size(); i++ ) {
        delete sources.get(i);
    }
}

/**
Runs one phase over every patch, on the workers, and waits for its end
*/
void
ParallelJacobiSolver::runPhase(Phase phase) {
    nextMesh.set(0);
    nextClusterLink.set(0);
    nextLocalNode.set(0);
    PhaseTask task(this, phase);
    pool->run(&task);
    memoryGuard.checkNow();
    stopIfOutOfMemory();
}

/**
A phase cut short by the memory guard leaves the solution inconsistent: the
process ends, with the reason, before the machine runs out of memory
*/
void
ParallelJacobiSolver::stopIfOutOfMemory() const {
    if ( !memoryGuard.isTripped() ) {
        return;
    }
    fprintf(stderr,
        "Discontinuity meshing: resident memory %.3f GiB over the limit of %.3f GiB "
        "(--discontinuity-meshing-memory-limit); the solve stops\n",
        static_cast<double>(memoryGuard.getTrippedBytes()) / BYTES_PER_GIB,
        static_cast<double>(memoryGuard.getLimitBytes()) / BYTES_PER_GIB);
    fflush(stdout);
    fflush(stderr);
    java::System::exit(OUT_OF_MEMORY_EXIT_STATUS);
}

void
ParallelJacobiSolver::workOnPhase(Phase phase, int worker) {
    /// BORROW: element of `scratch`; valid in this function; never deleted here.
    WorkerScratch *workerScratchRef = scratch.get(worker);
    // Work is handed out in blocks of consecutive indices: one shared atomic
    // counter per item stalls the workers on its cache line. Every item
    // writes only its own results, so the blocks do not change them
    if ( phase == Phase::EVALUATE_CLUSTERS ) {
        const long long count = clusterLinks.size();
        for ( long long first = nextClusterLink.getAndAdd(CLUSTER_LINK_BLOCK); first < count;
              first = nextClusterLink.getAndAdd(CLUSTER_LINK_BLOCK) ) {
            const long long last = first + CLUSTER_LINK_BLOCK < count ? first + CLUSTER_LINK_BLOCK : count;
            if ( memoryGuard.check() ) {
                return;
            }
            for ( long long i = first; i < last; i++ ) {
                evaluateClusterLink(static_cast<int>(i), workerScratchRef);
            }
        }
        return;
    }
    if ( phase == Phase::LOCAL_SHADE ) {
        const long long count = localNodeStart[meshesRef->size()];
        for ( long long first = nextLocalNode.getAndAdd(LOCAL_NODE_BLOCK); first < count;
              first = nextLocalNode.getAndAdd(LOCAL_NODE_BLOCK) ) {
            if ( memoryGuard.check() ) {
                return;
            }
            shadeLocalNodes(first, first + LOCAL_NODE_BLOCK < count ? first + LOCAL_NODE_BLOCK : count,
                workerScratchRef);
        }
        return;
    }
    for ( long long i = nextMesh.getAndIncrement(); i < meshesRef->size(); i = nextMesh.getAndIncrement() ) {
        if ( memoryGuard.check() ) {
            return;
        }
        processMesh(phase, meshesRef->get(i), workerScratchRef);
    }
    if ( phase == Phase::RELINK || phase == Phase::GATHER ) {
        const long long count = phase == Phase::RELINK ? clusterLinks.size() : clusterGatherTaskCount;
        const long long block = phase == Phase::RELINK ? CLUSTER_LINK_BLOCK : CLUSTER_GATHER_BLOCK;
        for ( long long first = nextClusterLink.getAndAdd(block); first < count;
              first = nextClusterLink.getAndAdd(block) ) {
            const long long last = first + block < count ? first + block : count;
            if ( memoryGuard.check() ) {
                return;
            }
            for ( long long i = first; i < last; i++ ) {
                if ( phase == Phase::RELINK ) relinkClusterLink(static_cast<int>(i), workerScratchRef);
                else gatherClusterReceiver(clusterGatherTasks[i]);
            }
        }
    }
}

void
ParallelJacobiSolver::processMesh(Phase phase, PatchMesh *meshRef, WorkerScratch *workerScratchRef) {
    switch ( phase ) {
        case Phase::EVALUATE_CLUSTERS:
        case Phase::LOCAL_SHADE:
            break; // Handled by workOnPhase
        case Phase::SOURCE_LEVELS:
            findDirectLight(meshRef, workerScratchRef);
            break;
        case Phase::LOCATION:
            DiscontinuityLocator::locate(
                meshRef,
                meshesRef,
                &sources,
                occluderIndex,
                configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration::EVENT_DISCONTINUITIES,
                workerScratchRef->getClipper());
            meshRef->assignSegmentsToRoots();
            break;
        case Phase::EVALUATE:
            for ( int i = 0; i < meshRef->getNumberOfRoots(); i++ ) {
                evaluateTree(meshRef->getRoot(i), workerScratchRef);
            }
            break;
        case Phase::RELINK:
            for ( int i = 0; i < meshRef->getNumberOfRoots(); i++ ) {
                relinkTree(meshRef->getRoot(i), workerScratchRef);
            }
            break;
        case Phase::GATHER:
            for ( int i = 0; i < meshRef->getNumberOfRoots(); i++ ) {
                gatherTree(meshRef->getRoot(i));
            }
            break;
        case Phase::PUSH_PULL:
            for ( int i = 0; i < meshRef->getNumberOfRoots(); i++ ) {
                pushPullTree(meshRef->getRoot(i), clusters.getReceivedForFace(meshRef->getFaceIndex()), meshRef);
            }
            break;
        case Phase::LOCAL_PASS:
            buildLocalMesh(meshRef);
            break;
        case Phase::LOCAL_FINISH:
            meshRef->getLocalMeshForUpdate()->finish();
            break;
    }
}

/**
Phase SOURCE_LEVELS: whether a reflecting patch that is not yet a source
receives light directly from a patch of the previous level (some cubature
node pair of their root elements is unoccluded)
*/
void
ParallelJacobiSolver::findDirectLight(PatchMesh *meshRef, WorkerScratch *workerScratchRef) const {
    bool lit = false;
    if ( meshRef->getSourceLevel() == 0 && meshRef->getReflectance().maximumComponent() > 0.0 ) {
        for ( int s = 0; s < meshesRef->size() && !lit; s++ ) {
            /// BORROW: element of `meshesRef`; valid in this function; never deleted here.
            PatchMesh *sourceRef = meshesRef->get(s);
            if ( sourceRef->getSourceLevel() != currentLevel - 1 || !meshRef->getFace().facing(sourceRef->getFace()) ) {
                continue;
            }
            for ( int i = 0; i < meshRef->getNumberOfRoots() && !lit; i++ ) {
                for ( int j = 0; j < sourceRef->getNumberOfRoots() && !lit; j++ ) {
                    // Before the location: always with shadow rays
                    /// OWN: deleted in this function.
                    TriangleLink *link = TriangleFormFactor::createLink(
                        meshRef->getRoot(i), sourceRef->getRoot(j), receiverRule, sourceRule, VisibilityClassifier(false),
                        visibilityQueryRef, workerScratchRef, epsilon);
                    lit = link != nullptr;
                    delete link;
                }
            }
        }
    }
    meshRef->setDirectlyLit(lit);
}

/**
Source levels (doc/discontinuityMeshing.md, "Source levels"), source
polygons and discontinuity location
*/
void
ParallelJacobiSolver::prepareDiscontinuities() {
    if ( configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration::NO_DISCONTINUITIES ) {
        return;
    }
    if ( configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration::EVENT_DISCONTINUITIES ) {
        for ( int m = 0; m < meshesRef->size(); m++ ) {
            if ( meshesRef->get(m)->getSelfEmittedRadiance().maximumComponent() > 0.0 ) {
                meshesRef->get(m)->setSourceLevel(1);
            }
        }
        for ( currentLevel = 2; currentLevel <= configuration.getSourceLevels(); currentLevel++ ) {
            runPhase(Phase::SOURCE_LEVELS);
            for ( int m = 0; m < meshesRef->size(); m++ ) {
                if ( meshesRef->get(m)->isDirectlyLit() ) {
                    meshesRef->get(m)->setSourceLevel(currentLevel);
                    meshesRef->get(m)->setDirectlyLit(false);
                }
            }
        }
        SourcePolygonBuilder::build(meshesRef, configuration.getSourceLevels(), &sources);
    }
    // Only needed by the location
    occluderIndex = new OccluderIndex(meshesRef);
    runPhase(Phase::LOCATION);
    delete occluderIndex;
    occluderIndex = nullptr;
}

/**
Constant basis error estimate of the link, based on [LISC1993] equation 2 with a
constant source radiance: rho_r B_s (F_max - F_min), F the point-to-source
form factor at the receiver nodes, against the power error threshold of the
Galerkin engine, relative max self-emitted power / (pi A_r). A partially
visible receiver that holds discontinuity segments of the source (or contact
lines) is split (along one of them, [LISC1993] section 5); otherwise, as the Galerkin engine, the larger
element is split while above the minimum area
*/
ParallelJacobiSolver::LinkDecision
ParallelJacobiSolver::decide(const TriangleLink *linkRef) const {
    /// BORROW: result of `TriangleLink::getReceiver`; valid in this function; never deleted here.
    const TriangleElement *receiverRef = linkRef->getReceiver();
    /// BORROW: result of `TriangleLink::getSource`; valid in this function; never deleted here.
    const TriangleElement *sourceRef = linkRef->getSource();
    // The extrema are taken at cubature samples. They do not guarantee a
    // mathematical bound on form-factor or visibility variation between samples.
    const ColorRgb error = receiverRef->getMesh()->getReflectance()
        .multiply(sourceRef->getRadiance())
        .multiply(linkRef->getMaximumPointFormFactor() - linkRef->getMinimumPointFormFactor())
        .absolute();
    const double threshold = powerErrorThresholdNumerator / (M_PI * receiverRef->getArea());
    if ( error.maximumComponent() <= threshold ) {
        return LinkDecision::KEEP;
    }
    if ( linkRef->getVisibility() == ShadowRegions::PARTIAL
      && receiverRef->getArea() > minimumArea
      && receiverRef->hasRelevantSegments(sourceRef->getMesh()->getSourcePolygonIndex()) ) {
        return LinkDecision::SPLIT_RECEIVER;
    }
    if ( receiverRef->getArea() > sourceRef->getArea() ) {
        return receiverRef->getArea() > minimumArea ? LinkDecision::SPLIT_RECEIVER : LinkDecision::KEEP;
    }
    return sourceRef->getArea() > minimumArea ? LinkDecision::SPLIT_SOURCE : LinkDecision::KEEP;
}

/**
Phase A over one tree: the elements that the links ask to split go to the
worker's requests
*/
void
ParallelJacobiSolver::evaluateTree(const TriangleElement *elementRef, WorkerScratch *workerScratchRef) const {
    for ( int i = 0; i < elementRef->getNumberOfLinks(); i++ ) {
        /// BORROW: result of `TriangleElement::getLink`; valid in this function; never deleted
        /// here.
        const TriangleLink *linkRef = elementRef->getLink(i);
        switch ( decide(linkRef) ) {
            case LinkDecision::SPLIT_RECEIVER:
                workerScratchRef->countLinkToRefine();
                if ( linkRef->getReceiver()->isLeaf() ) {
                    workerScratchRef->getSplitRequests()->add(linkRef->getReceiver());
                }
                break;
            case LinkDecision::SPLIT_SOURCE:
                workerScratchRef->countLinkToRefine();
                if ( linkRef->getSource()->isLeaf() ) {
                    workerScratchRef->getSplitRequests()->add(linkRef->getSource());
                }
                break;
            default:
                break;
        }
    }
    for ( int i = 0; i < elementRef->getNumberOfChildren(); i++ ) {
        evaluateTree(elementRef->getChild(i), workerScratchRef);
    }
}

/**
Phase B: marks the requested leaves, then splits them in tree order. Returns
whether any link asked for a split (of a leaf, or of an element already
split, whose children take the link in phase C)
*/
bool
ParallelJacobiSolver::splitRequested() {
    bool anyLink = false;
    bool anyLeaf = false;
    for ( int w = 0; w < scratch.size(); w++ ) {
        if ( scratch.get(w)->getLinksToRefine() > 0 ) {
            anyLink = true;
        }
        scratch.get(w)->clearLinksToRefine();
        /// BORROW: result of `WorkerScratch::getSplitRequests`; valid in this function; never
        /// deleted here.
        java::ArrayList<TriangleElement *> *requestsRef = scratch.get(w)->getSplitRequests();
        for ( int i = 0; i < requestsRef->size(); i++ ) {
            requestsRef->get(i)->setSplitRequested(true);
            anyLeaf = true;
        }
        requestsRef->clear();
    }
    if ( anyLeaf ) {
        for ( int m = 0; m < meshesRef->size(); m++ ) {
            for ( int i = 0; i < meshesRef->get(m)->getNumberOfRoots(); i++ ) {
                splitTree(meshesRef->get(m)->getRoot(i));
            }
        }
    }
    return anyLink;
}

void
ParallelJacobiSolver::splitTree(TriangleElement *elementRef) {
    if ( elementRef->isLeaf() ) {
        if ( elementRef->isSplitRequested() ) {
            elementRef->setSplitRequested(false);
            TriangleSplitter::split(elementRef, &numberOfElements, minimumArea, elementRef->getMesh()->getLengthTolerance());
        }
        return;
    }
    for ( int i = 0; i < elementRef->getNumberOfChildren(); i++ ) {
        splitTree(elementRef->getChild(i));
    }
}

/**
Phase C over one tree: the children first, so that the links an element
hands down to its children wait for the next round. The decision of a link
is the one of phase A (same inputs)
*/
void
ParallelJacobiSolver::relinkTree(TriangleElement *elementRef, WorkerScratch *workerScratchRef) {
    for ( int i = 0; i < elementRef->getNumberOfChildren(); i++ ) {
        relinkTree(elementRef->getChild(i), workerScratchRef);
    }
    if ( elementRef->getNumberOfLinks() == 0 ) {
        return;
    }
    java::ArrayList<TriangleLink *> links;
    elementRef->releaseLinks(&links);
    for ( int i = 0; i < links.size(); i++ ) {
        /// OWN: taken from the element by `releaseLinks`; deleted here when it is split, else given
        /// back with `addLink`.
        TriangleLink *link = links.get(i);
        const LinkDecision decision = decide(link);
        /// BORROW: result of `TriangleLink::getReceiver`; valid in this function; never deleted
        /// here.
        TriangleElement *receiverRef = link->getReceiver();
        /// BORROW: result of `TriangleLink::getSource`; valid in this function; never deleted here.
        TriangleElement *sourceRef = link->getSource();
        if ( decision == LinkDecision::SPLIT_RECEIVER && !receiverRef->isLeaf() ) {
            for ( int c = 0; c < receiverRef->getNumberOfChildren(); c++ ) {
                /// OWN: handed to list `links`.
                TriangleLink *child = TriangleFormFactor::createLink(
                    receiverRef->getChild(c), sourceRef, receiverRule, sourceRule, classifier, visibilityQueryRef, workerScratchRef,
                    epsilon);
                if ( child != nullptr ) {
                    receiverRef->getChild(c)->addLink(child);
                }
            }
            delete link;
        } else if ( decision == LinkDecision::SPLIT_SOURCE && !sourceRef->isLeaf() ) {
            for ( int c = 0; c < sourceRef->getNumberOfChildren(); c++ ) {
                /// OWN: handed to list `links`.
                TriangleLink *child = TriangleFormFactor::createLink(
                    receiverRef, sourceRef->getChild(c), receiverRule, sourceRule, classifier, visibilityQueryRef, workerScratchRef,
                    epsilon);
                if ( child != nullptr ) {
                    elementRef->addLink(child);
                }
            }
            delete link;
        } else {
            elementRef->addLink(link);
        }
    }
}

/**
Received radiance of every element of the tree: the sum over its links, in
list order, of the form factor times the source radiance of the previous
iteration
*/
void
ParallelJacobiSolver::gatherTree(TriangleElement *elementRef) {
    ColorRgb received(0.0, 0.0, 0.0);
    elementRef->setClusterReceived(ColorRgb());
    for ( int i = 0; i < elementRef->getNumberOfLinks(); i++ ) {
        /// BORROW: result of `TriangleElement::getLink`; valid in this function; never deleted
        /// here.
        const TriangleLink *linkRef = elementRef->getLink(i);
        received = received.addScaled(linkRef->getFormFactor(), linkRef->getSource()->getRadiance());
    }
    elementRef->setReceivedRadiance(received);
    const int clusterKey = clusters.getNumberOfClusters() + elementRef->getId();
    if ( clusterGatherHeads[clusterKey] >= 0 ) gatherClusterReceiver(clusterKey);
    for ( int i = 0; i < elementRef->getNumberOfChildren(); i++ ) {
        gatherTree(elementRef->getChild(i));
    }
}

/**
Constant basis push-pull: the received radiance is pushed down to the
leaves, where B = E + rho (received), and the area average is pulled up
*/
ColorRgb
ParallelJacobiSolver::pushPullTree(TriangleElement *elementRef, const ColorRgb &receivedAbove, const PatchMesh *meshRef) {
    const ColorRgb received = receivedAbove.add(elementRef->getReceivedRadiance());
    ColorRgb radiance;
    if ( elementRef->isLeaf() ) {
        radiance = meshRef->getSelfEmittedRadiance().add(meshRef->getReflectance().multiply(received));
    } else {
        ColorRgb sum(0.0, 0.0, 0.0);
        for ( int i = 0; i < elementRef->getNumberOfChildren(); i++ ) {
            /// BORROW: result of `TriangleElement::getChild`; valid in this function; never deleted
            /// here.
            TriangleElement *childRef = elementRef->getChild(i);
            sum = sum.addScaled(childRef->getArea(), pushPullTree(childRef, received, meshRef));
        }
        radiance = sum.multiply(1.0 / elementRef->getArea());
    }
    elementRef->setRadiance(radiance);
    return radiance;
}

long long
ParallelJacobiSolver::countLinks(const TriangleElement *elementRef) {
    long long count = elementRef->getNumberOfLinks();
    for ( int i = 0; i < elementRef->getNumberOfChildren(); i++ ) {
        count += countLinks(elementRef->getChild(i));
    }
    return count;
}

void
ParallelJacobiSolver::buildLocalMesh(PatchMesh *meshRef) const {
    const DelaunayTriangulator delaunay;
    const ConformingTriangulator conforming;
    const RefinedTriangulator refined;
    /// BORROW: `conforming`, `delaunay`, `refined`; valid in this function; never deleted here.
    const PolygonTriangulator *triangulatorRef = &delaunay;
    if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration::CONFORMING_LOCAL_PASS ) {
        triangulatorRef = &conforming;
    } else if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration::REFINED_LOCAL_PASS ) {
        triangulatorRef = &refined;
    }
    meshRef->setLocalMesh(new LocalMesh(meshRef, *triangulatorRef));
}

/**
Phase LOCAL_SHADE over the global node indices first to last - 1, which may
span several patches. Each node value depends only on the solved hierarchy,
so the blocks give the same values at any number of workers
*/
void
ParallelJacobiSolver::shadeLocalNodes(long long first, long long last, WorkerScratch *workerScratchRef) const {
    LinkShader::Method method = LinkShader::METHOD_D;
    if ( configuration.getShading() == DiscontinuityMeshingConfiguration::SHADING_A ) {
        method = LinkShader::METHOD_A;
    } else if ( configuration.getShading() == DiscontinuityMeshingConfiguration::SHADING_B ) {
        method = LinkShader::METHOD_B;
    }
    const bool recomputeVisibility =
        configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration::EVENT_DISCONTINUITIES;
    // The patch of the first node: the last start not after it
    long low = 0;
    long high = meshesRef->size() - 1;
    while ( low < high ) {
        const long middle = (low + high + 1) / 2;
        if ( localNodeStart[middle] <= first ) {
            low = middle;
        } else {
            high = middle - 1;
        }
    }
    for ( long m = low; m < meshesRef->size() && localNodeStart[m] < last; m++ ) {
        const long long from = first > localNodeStart[m] ? first : localNodeStart[m];
        const long long to = last < localNodeStart[m + 1] ? last : localNodeStart[m + 1];
        if ( from < to ) {
            meshesRef->get(m)->getLocalMeshForUpdate()->shadeNodes(
                static_cast<int>(from - localNodeStart[m]), static_cast<int>(to - localNodeStart[m]),
                method, recomputeVisibility, visibilityQueryRef, workerScratchRef, epsilon);
        }
    }
}

void
ParallelJacobiSolver::iterate(double inEpsilon) {
    epsilon = inEpsilon;
    long long start = java::System::nanoTime();
    if ( iterationNumber == 0 ) {
        prepareDiscontinuities();
        clusters.markDiscontinuities();
        locationSeconds = static_cast<double>(java::System::nanoTime() - start) * 1.0e-9;
        start = java::System::nanoTime();
        initialClusterLinks();
    }
    iterationNumber++;

    refinementRounds = 0;
    bool refining = true;
    while ( refining && refinementRounds < MAXIMUM_REFINEMENT_ROUNDS ) {
        runPhase(Phase::EVALUATE);
        runPhase(Phase::EVALUATE_CLUSTERS);
        refining = splitRequested();
        if ( refining ) {
            relinkClusterLinks();
            refinementRounds++;
        }
    }

    gatherClusterLinks();
    clusters.pushReceived();
    runPhase(Phase::PUSH_PULL);
    clusters.updateRadiance();

    numberOfLinks = clusterLinks.size();
    for ( int m = 0; m < meshesRef->size(); m++ ) {
        for ( int i = 0; i < meshesRef->get(m)->getNumberOfRoots(); i++ ) {
            numberOfLinks += countLinks(meshesRef->get(m)->getRoot(i));
        }
    }
    globalSeconds += static_cast<double>(java::System::nanoTime() - start) * 1.0e-9;
}

void
ParallelJacobiSolver::buildLocalPass() {
    if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration::NO_LOCAL_PASS ) {
        return;
    }
    const long long start = java::System::nanoTime();
    runPhase(Phase::LOCAL_PASS);
    localNodeStart = new long long[meshesRef->size() + 1];
    localNodeStart[0] = 0;
    for ( long m = 0; m < meshesRef->size(); m++ ) {
        localNodeStart[m + 1] = localNodeStart[m] + meshesRef->get(m)->getLocalMesh()->getNumberOfNodes();
    }
    runPhase(Phase::LOCAL_SHADE);
    delete[] localNodeStart;
    localNodeStart = nullptr;
    runPhase(Phase::LOCAL_FINISH);
    localSeconds = static_cast<double>(java::System::nanoTime() - start) * 1.0e-9;
    localTriangles = 0;
    for ( int m = 0; m < meshesRef->size(); m++ ) {
        localTriangles += meshesRef->get(m)->getLocalMesh()->getNumberOfTriangles();
    }
}

double
ParallelJacobiSolver::getLocationSeconds() const {
    return locationSeconds;
}

double
ParallelJacobiSolver::getGlobalSeconds() const {
    return globalSeconds;
}

double
ParallelJacobiSolver::getLocalSeconds() const {
    return localSeconds;
}

long long
ParallelJacobiSolver::getLocalTriangles() const {
    return localTriangles;
}

int
ParallelJacobiSolver::getIterationNumber() const {
    return iterationNumber;
}

int
ParallelJacobiSolver::getNumberOfElements() const {
    return numberOfElements;
}

int
ParallelJacobiSolver::getNumberOfClusters() const {
    return clusters.getNumberOfClusters();
}

long long
ParallelJacobiSolver::getNumberOfLinks() const {
    return numberOfLinks;
}

long long
ParallelJacobiSolver::getNumberOfClusterLinks() const {
    return clusterLinks.size();
}

int
ParallelJacobiSolver::getRefinementRounds() const {
    return refinementRounds;
}

long long
ParallelJacobiSolver::getShadowRays() const {
    long long rays = 0;
    for ( int i = 0; i < scratch.size(); i++ ) {
        rays += scratch.get(i)->getShadowRays();
    }
    return rays;
}

const java::ArrayList<SourcePolygon *> &
ParallelJacobiSolver::getSources() const {
    return sources;
}
