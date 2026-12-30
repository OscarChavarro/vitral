package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver;

import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicLong;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.conforming.ConformingTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunay.DelaunayTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement.RefinedTriangulator;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureDegree;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureFamily;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.TriangleCubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRadiometry;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.DiscontinuityMeshingConfiguration;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering.ClusterEndpoint;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering.ClusterHierarchy;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering.ClusterLink;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering.ClusterNode;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering.ClusterPair;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering.ClusterRefinement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering.ClusterRelinkResult;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuityLocator;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.OccluderIndex;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.SourcePolygon;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.SourcePolygonBuilder;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleSplitter;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction.LinkShader;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction.LocalMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.TriangleFormFactor;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.VisibilityClassifier;

/**
The global pass of the discontinuity meshing method: Jacobi iterations of
the constant-basis hierarchical radiosity system over the triangle element
trees, in phases in which every value is written by one task in a fixed
order (doc/discontinuityMeshing.md, "Parallel Jacobi, deterministic by
construction"). Before the first iteration: the source levels, the source
polygons and the discontinuity location (each patch by its own task), then
the initial links. Every iteration:

- A. evaluate: the decision of every link (keep, split the receiver, split
  the source); the elements to split are requested per worker;
- B. split: serial, the requested leaves in tree order (patch order,
  pre-order), so the new element ids do not depend on the workers;
- C. relink: every link whose decision is a split is replaced by the links
  of the children, with their form factors;
- A to C repeat until no link asks for a split;
- D. gather: received radiance = sum over the links, in list order;
- E. push-pull, which also gives the radiance of the next iteration.
The local pass (the local mesh of every patch) is built on request, after
an iteration, by buildLocalPass.

The phases run on a WorkerPool created with the solver, whose threads live
as long as it. Triangle-link phases run over patches, handed out to workers
by an atomic counter. A MemoryGuard stops the solve when the resident
memory goes over the limit of the configuration. Cluster-link evaluation and relinking use worker-owned requests and
outputs, with an ordered merge. Cluster gathering gives each receiver one
writer and preserves its link order. With one thread the same phases run in
the calling thread.

Java adaptation: destroy() is the counterpart of the C++ destructor (it
stops the pool threads).
*/
public final class ParallelJacobiSolver {
    private static final CubatureDegree RECEIVER_CUBATURE_DEGREE = CubatureDegree.DEGREE_5;
    private static final CubatureDegree SOURCE_CUBATURE_DEGREE = CubatureDegree.DEGREE_4;
    // Guard against a refinement that would not end
    private static final int MAXIMUM_REFINEMENT_ROUNDS = 64;
    // Items a worker takes at once from the shared counters of the cluster phases
    private static final long CLUSTER_LINK_BLOCK = 1024;
    private static final long CLUSTER_GATHER_BLOCK = 16;
    private static final long LOCAL_NODE_BLOCK = 64;
    // Exit status of a solve stopped by the memory guard
    private static final int OUT_OF_MEMORY_EXIT_STATUS = 3;
    private static final double BYTES_PER_GIB = 1024.0 * 1024.0 * 1024.0;

    private enum Phase {
        SOURCE_LEVELS,
        LOCATION,
        EVALUATE,
        EVALUATE_CLUSTERS,
        RELINK,
        GATHER,
        PUSH_PULL,
        LOCAL_PASS, // Triangulation and nodes of each patch
        LOCAL_SHADE, // Node values, in blocks over the nodes of all the patches
        LOCAL_FINISH // Quadratic triangles and grid of each patch
    }

    private enum LinkDecision {
        KEEP,
        SPLIT_RECEIVER,
        SPLIT_SOURCE
    }

    private final DiscontinuityMeshingConfiguration configuration;
    /// BORROW: list of the caller; it and its patch meshes must outlive this solver.
    private final ArrayList<PatchMesh> meshesRef;
    private final ClusterHierarchy clusters;
    private ArrayList<ClusterLink> clusterLinks;
    /// OWN: part of this object; released with it, or in `ParallelJacobiSolver.relinkClusterLinks`.
    private ClusterRelinkResult[] clusterRelinkResults;
    /// OWN: part of this object; released with it, or in `ParallelJacobiSolver.gatherClusterLinks`.
    private int[] clusterGatherHeads;
    /// OWN: part of this object; released with it, or in `ParallelJacobiSolver.gatherClusterLinks`.
    private int[] clusterGatherNext;
    /// OWN: part of this object; released with it, or in `ParallelJacobiSolver.gatherClusterLinks`.
    private int[] clusterGatherTasks;
    private int clusterGatherTaskCount;
    /// BORROW: visibility query of the caller; must outlive this solver.
    private final GalerkinVisibilityQuery visibilityQueryRef;
    private final TriangleCubatureRule receiverRule;
    private final TriangleCubatureRule sourceRule;
    private final int numberOfThreads;
    private final double minimumArea;
    private final double powerErrorThresholdNumerator;
    private final VisibilityClassifier classifier;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<WorkerScratch> scratch; // One per worker
    /// OWN: part of this object; released with it.
    private final WorkerPool pool;
    private final MemoryGuard memoryGuard;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<SourcePolygon> sources;
    /// OWN: part of this object; released with it, or in
    /// `ParallelJacobiSolver.prepareDiscontinuities`.
    private OccluderIndex occluderIndex; // During the location only
    private int currentLevel; // Level whose sources the SOURCE_LEVELS phase looks for
    private final AtomicLong nextMesh;
    private final AtomicLong nextClusterLink;
    private final AtomicLong nextLocalNode;
    /// OWN: part of this object; released with it, or in `ParallelJacobiSolver.buildLocalPass`.
    private long[] localNodeStart; // Of the LOCAL_SHADE phase: first global node index of each patch, and the total
    private final int[] numberOfElements; // One cell: TriangleSplitter advances it
    private int iterationNumber;
    private int refinementRounds;
    private long numberOfLinks;
    private double epsilon;
    private double locationSeconds;
    private double globalSeconds;
    private double localSeconds; // Of the last local pass
    private long localTriangles;

    /**
    @param firstElementId id of the first element the solver creates
    */
    /// BORROW: `inMeshesRef`: kept in attribute `meshesRef` (see its owner).
    /// BORROW: `geometriesRef`: valid during the call.
    /// BORROW: `inVisibilityQueryRef`: kept in attribute `visibilityQueryRef` (see its owner).
    public ParallelJacobiSolver(
        DiscontinuityMeshingConfiguration inConfiguration,
        ArrayList<PatchMesh> inMeshesRef,
        GalerkinGeometryTable geometriesRef,
        int clusterRoot,
        ArrayList<PatchMesh> meshesByFace,
        GalerkinVisibilityQuery inVisibilityQueryRef,
        GalerkinRadiometry radiometry,
        int firstElementId) {
        configuration = inConfiguration;
        meshesRef = inMeshesRef;
        clusters = new ClusterHierarchy(geometriesRef, clusterRoot, meshesByFace);
        clusterLinks = new ArrayList<>();
        clusterRelinkResults = null;
        clusterGatherHeads = null;
        clusterGatherNext = null;
        clusterGatherTasks = null;
        clusterGatherTaskCount = 0;
        visibilityQueryRef = inVisibilityQueryRef;
        receiverRule = new TriangleCubatureRule(RECEIVER_CUBATURE_DEGREE, CubatureFamily.NON_PRODUCT);
        sourceRule = new TriangleCubatureRule(SOURCE_CUBATURE_DEGREE, CubatureFamily.NON_PRODUCT);
        numberOfThreads = inConfiguration.resolveNumberOfThreads();
        minimumArea = radiometry.getTotalArea() * inConfiguration.getMinimumElementArea();
        powerErrorThresholdNumerator =
            radiometry.getMaxSelfEmittedPower().maximumComponent() * inConfiguration.getLinkErrorThreshold();
        classifier = new VisibilityClassifier(
            inConfiguration.getDiscontinuities() == DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES);
        scratch = new ArrayList<>();
        memoryGuard = new MemoryGuard(inConfiguration.resolveMemoryLimitBytes(MemoryGuard.physicalBytes()));
        sources = new ArrayList<>();
        occluderIndex = null;
        currentLevel = 0;
        nextMesh = new AtomicLong(0);
        nextClusterLink = new AtomicLong(0);
        nextLocalNode = new AtomicLong(0);
        localNodeStart = null;
        numberOfElements = new int[] {firstElementId};
        iterationNumber = 0;
        refinementRounds = 0;
        numberOfLinks = 0;
        epsilon = 0.0;
        locationSeconds = 0.0;
        globalSeconds = 0.0;
        localSeconds = 0.0;
        localTriangles = 0;
        for ( int w = 0; w < numberOfThreads; w++ ) {
            scratch.add(new WorkerScratch(visibilityQueryRef));
        }
        pool = new WorkerPool(numberOfThreads);
    }

    /** Stops the pool threads and releases the cluster tree: the counterpart of the C++ destructor */
    public void destroy() {
        pool.destroy();
        occluderIndex = null;
        clusters.destroy();
    }

    /// BORROW: `outputRef`: valid during the call.
    private void addPair(ClusterPair pair, ArrayList<ClusterLink> outputRef) {
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this method.
        final TriangleElement receiverRef = pair.getReceiver().getTriangle();
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this method.
        final TriangleElement sourceRef = pair.getSource().getTriangle();
        if ( receiverRef != null && sourceRef != null ) {
            if ( receiverRef.getMesh() == sourceRef.getMesh()
              || !receiverRef.getMesh().getFace().facing(sourceRef.getMesh().getFace()) ) {
                return;
            }
            /// OWN: handed to list `links`.
            final TriangleLink link = TriangleFormFactor.createLink(receiverRef, sourceRef, receiverRule, sourceRule,
                classifier, visibilityQueryRef, scratch.get(0), epsilon);
            if ( link != null ) {
                receiverRef.addLink(link);
            }
        }
        else {
            outputRef.add(new ClusterLink(pair, visibilityQueryRef, scratch.get(0), epsilon));
        }
    }

    private void initialClusterLinks() {
        final ArrayList<ClusterPair> pairs = new ArrayList<>();
        ClusterPair.buildInitial(clusters.getRoot(), pairs);
        for ( int i = 0; i < pairs.size(); i++ ) {
            addPair(pairs.get(i), clusterLinks);
        }
    }

    /// BORROW: `workRef`: valid during the call.
    private void evaluateClusterLink(int index, WorkerScratch workRef) {
        final ClusterLink link = clusterLinks.get(index);
        final ClusterRefinement.Decision decision = ClusterRefinement.decide(
            link.getPair(), link.getTransport(), minimumArea, powerErrorThresholdNumerator);
        if ( decision == ClusterRefinement.Decision.KEEP ) {
            return;
        }
        workRef.countLinkToRefine();
        final ClusterEndpoint endpoint = decision == ClusterRefinement.Decision.SPLIT_RECEIVER
            ? link.getPair().getReceiver() : link.getPair().getSource();
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this method.
        final TriangleElement elementRef = endpoint.getTriangle();
        if ( elementRef != null && elementRef.isLeaf() ) {
            workRef.getSplitRequests().add(elementRef);
        }
    }

    /// BORROW: `outputRef`, `workRef`: valid during the call.
    private void addRelinkedPair(ClusterPair pair, ClusterRelinkResult outputRef, WorkerScratch workRef) {
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this method.
        final TriangleElement receiverRef = pair.getReceiver().getTriangle();
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this method.
        final TriangleElement sourceRef = pair.getSource().getTriangle();
        if ( receiverRef != null && sourceRef != null ) {
            if ( receiverRef.getMesh() == sourceRef.getMesh()
              || !receiverRef.getMesh().getFace().facing(sourceRef.getMesh().getFace()) ) {
                return;
            }
            /// OWN: handed to list `triangles`.
            final TriangleLink link = TriangleFormFactor.createLink(receiverRef, sourceRef, receiverRule, sourceRule,
                classifier, visibilityQueryRef, workRef, epsilon);
            if ( link != null ) {
                outputRef.addTriangle(link);
            }
        }
        else {
            outputRef.addCluster(new ClusterLink(pair, visibilityQueryRef, workRef, epsilon));
        }
    }

    /// BORROW: `workRef`: valid during the call.
    private void relinkClusterLink(int index, WorkerScratch workRef) {
        final ClusterLink link = clusterLinks.get(index);
        final ClusterPair pair = link.getPair();
        /// BORROW: a member; valid in this method.
        final ClusterRelinkResult outputRef = clusterRelinkResults[index];
        final ClusterRefinement.Decision decision = ClusterRefinement.decide(
            pair, link.getTransport(), minimumArea, powerErrorThresholdNumerator);
        final ClusterEndpoint endpoint = decision == ClusterRefinement.Decision.SPLIT_RECEIVER
            ? pair.getReceiver() : pair.getSource();
        if ( decision == ClusterRefinement.Decision.KEEP || endpoint.getNumberOfChildren() == 0 ) {
            outputRef.keep(link);
            return;
        }
        for ( int j = 0; j < endpoint.getNumberOfChildren(); j++ ) {
            addRelinkedPair(decision == ClusterRefinement.Decision.SPLIT_RECEIVER
                ? new ClusterPair(endpoint.getChild(j), pair.getSource())
                : new ClusterPair(pair.getReceiver(), endpoint.getChild(j)), outputRef, workRef);
        }
    }

    private void relinkClusterLinks() {
        final int count = clusterLinks.size();
        clusterRelinkResults = new ClusterRelinkResult[count];
        for ( int i = 0; i < count; i++ ) {
            clusterRelinkResults[i] = new ClusterRelinkResult();
        }
        runPhase(Phase.RELINK);
        final ArrayList<ClusterLink> next = new ArrayList<>();
        for ( int i = 0; i < count; i++ ) {
            clusterRelinkResults[i].mergeInto(next);
        }
        clusterRelinkResults = null;
        clusterLinks = next;
    }

    /// BORROW: `nodeRef`: valid during the call.
    private static void clearClusterReceived(ClusterNode nodeRef) {
        if ( nodeRef == null ) {
            return;
        }
        nodeRef.setReceivedRadiance(new ColorRgb());
        for ( int i = 0; i < nodeRef.getNumberOfChildren(); i++ ) {
            clearClusterReceived(nodeRef.getChild(i));
        }
    }

    private void gatherClusterReceiver(int index) {
        for ( int i = clusterGatherHeads[index]; i >= 0; i = clusterGatherNext[i] ) {
            final ClusterLink link = clusterLinks.get(i);
            final ClusterEndpoint source = link.getPair().getSource();
            final ClusterEndpoint receiver = link.getPair().getReceiver();
            final ColorRgb radiance = source.getCluster() != null ? source.getCluster().getRadiance()
                : source.getTriangle().getRadiance();
            final ColorRgb contribution = radiance.multiply(link.getTransport().getFormFactor());
            if ( receiver.getCluster() != null ) {
                /// BORROW: result of `ClusterEndpoint.getCluster`; valid in this method.
                final ClusterNode nodeRef = receiver.getCluster();
                nodeRef.setReceivedRadiance(nodeRef.getReceivedRadiance().add(contribution));
            }
            else {
                /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this method.
                final TriangleElement elementRef = receiver.getTriangle();
                elementRef.setReceivedRadiance(elementRef.getReceivedRadiance().add(contribution));
                elementRef.setClusterReceived(elementRef.getClusterReceived().add(contribution));
            }
        }
    }

    private void gatherClusterLinks() {
        clearClusterReceived(clusters.getRoot());
        final int keyCount = clusters.getNumberOfClusters() + numberOfElements[0];
        clusterGatherHeads = new int[keyCount];
        /// OWN: used only in this method; released at its end.
        final int[] tails = new int[keyCount];
        clusterGatherNext = new int[clusterLinks.size()];
        clusterGatherTasks = new int[clusters.getNumberOfClusters()];
        clusterGatherTaskCount = 0;
        for ( int i = 0; i < keyCount; i++ ) {
            clusterGatherHeads[i] = -1;
            tails[i] = -1;
        }
        for ( int i = 0; i < clusterLinks.size(); i++ ) {
            final ClusterEndpoint receiver = clusterLinks.get(i).getPair().getReceiver();
            final int id = receiver.getCluster() != null ? receiver.getCluster().getId()
                : clusters.getNumberOfClusters() + receiver.getTriangle().getId();
            clusterGatherNext[i] = -1;
            if ( tails[id] < 0 ) {
                clusterGatherHeads[id] = i;
            }
            else {
                clusterGatherNext[tails[id]] = i;
            }
            tails[id] = i;
        }
        for ( int i = 0; i < clusters.getNumberOfClusters(); i++ ) {
            if ( clusterGatherHeads[i] >= 0 ) {
                clusterGatherTasks[clusterGatherTaskCount++] = i;
            }
        }
        runPhase(Phase.GATHER);
        clusterGatherHeads = null;
        clusterGatherNext = null;
        clusterGatherTasks = null;
        clusterGatherTaskCount = 0;
    }

    /**
    Runs one phase over every patch, on the workers, and waits for its end
    */
    private void runPhase(Phase phase) {
        nextMesh.set(0);
        nextClusterLink.set(0);
        nextLocalNode.set(0);
        pool.run(worker -> workOnPhase(phase, worker));
        memoryGuard.checkNow();
        stopIfOutOfMemory();
    }

    /**
    A phase cut short by the memory guard leaves the solution inconsistent: the
    process ends, with the reason, before the machine runs out of memory
    */
    private void stopIfOutOfMemory() {
        if ( !memoryGuard.isTripped() ) {
            return;
        }
        System.err.printf(
            "Discontinuity meshing: resident memory %.3f GiB over the limit of %.3f GiB "
            + "(--discontinuity-meshing-memory-limit); the solve stops%n",
            (double)memoryGuard.getTrippedBytes() / BYTES_PER_GIB,
            (double)memoryGuard.getLimitBytes() / BYTES_PER_GIB);
        System.out.flush();
        System.err.flush();
        System.exit(OUT_OF_MEMORY_EXIT_STATUS);
    }

    private void workOnPhase(Phase phase, int worker) {
        /// BORROW: element of `scratch`; valid in this method.
        final WorkerScratch workerScratchRef = scratch.get(worker);
        // Work is handed out in blocks of consecutive indices: one shared atomic
        // counter per item stalls the workers on its cache line. Every item
        // writes only its own results, so the blocks do not change them
        if ( phase == Phase.EVALUATE_CLUSTERS ) {
            final long count = clusterLinks.size();
            for ( long first = nextClusterLink.getAndAdd(CLUSTER_LINK_BLOCK); first < count;
                  first = nextClusterLink.getAndAdd(CLUSTER_LINK_BLOCK) ) {
                final long last = first + CLUSTER_LINK_BLOCK < count ? first + CLUSTER_LINK_BLOCK : count;
                if ( memoryGuard.check() ) {
                    return;
                }
                for ( long i = first; i < last; i++ ) {
                    evaluateClusterLink((int)i, workerScratchRef);
                }
            }
            return;
        }
        if ( phase == Phase.LOCAL_SHADE ) {
            final long count = localNodeStart[meshesRef.size()];
            for ( long first = nextLocalNode.getAndAdd(LOCAL_NODE_BLOCK); first < count;
                  first = nextLocalNode.getAndAdd(LOCAL_NODE_BLOCK) ) {
                if ( memoryGuard.check() ) {
                    return;
                }
                shadeLocalNodes(first, first + LOCAL_NODE_BLOCK < count ? first + LOCAL_NODE_BLOCK : count,
                    workerScratchRef);
            }
            return;
        }
        for ( long i = nextMesh.getAndIncrement(); i < meshesRef.size(); i = nextMesh.getAndIncrement() ) {
            if ( memoryGuard.check() ) {
                return;
            }
            processMesh(phase, meshesRef.get((int)i), workerScratchRef);
        }
        if ( phase == Phase.RELINK || phase == Phase.GATHER ) {
            final long count = phase == Phase.RELINK ? clusterLinks.size() : clusterGatherTaskCount;
            final long block = phase == Phase.RELINK ? CLUSTER_LINK_BLOCK : CLUSTER_GATHER_BLOCK;
            for ( long first = nextClusterLink.getAndAdd(block); first < count;
                  first = nextClusterLink.getAndAdd(block) ) {
                final long last = first + block < count ? first + block : count;
                if ( memoryGuard.check() ) {
                    return;
                }
                for ( long i = first; i < last; i++ ) {
                    if ( phase == Phase.RELINK ) {
                        relinkClusterLink((int)i, workerScratchRef);
                    }
                    else {
                        gatherClusterReceiver(clusterGatherTasks[(int)i]);
                    }
                }
            }
        }
    }

    /// BORROW: `meshRef`: kept in attribute `meshRef` (see its owner).
    /// BORROW: `workerScratchRef`: valid during the call.
    private void processMesh(Phase phase, PatchMesh meshRef, WorkerScratch workerScratchRef) {
        switch ( phase ) {
            case EVALUATE_CLUSTERS:
            case LOCAL_SHADE:
                break; // Handled by workOnPhase
            case SOURCE_LEVELS:
                findDirectLight(meshRef, workerScratchRef);
                break;
            case LOCATION:
                DiscontinuityLocator.locate(
                    meshRef,
                    meshesRef,
                    sources,
                    occluderIndex,
                    configuration.getDiscontinuities()
                        == DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES,
                    workerScratchRef.getClipper());
                meshRef.assignSegmentsToRoots();
                break;
            case EVALUATE:
                for ( int i = 0; i < meshRef.getNumberOfRoots(); i++ ) {
                    evaluateTree(meshRef.getRoot(i), workerScratchRef);
                }
                break;
            case RELINK:
                for ( int i = 0; i < meshRef.getNumberOfRoots(); i++ ) {
                    relinkTree(meshRef.getRoot(i), workerScratchRef);
                }
                break;
            case GATHER:
                for ( int i = 0; i < meshRef.getNumberOfRoots(); i++ ) {
                    gatherTree(meshRef.getRoot(i));
                }
                break;
            case PUSH_PULL:
                for ( int i = 0; i < meshRef.getNumberOfRoots(); i++ ) {
                    pushPullTree(meshRef.getRoot(i), clusters.getReceivedForFace(meshRef.getFaceIndex()), meshRef);
                }
                break;
            case LOCAL_PASS:
                buildLocalMesh(meshRef);
                break;
            case LOCAL_FINISH:
                meshRef.getLocalMeshForUpdate().finish();
                break;
            default:
                break;
        }
    }

    /**
    Phase SOURCE_LEVELS: whether a reflecting patch that is not yet a source
    receives light directly from a patch of the previous level (some cubature
    node pair of their root elements is unoccluded)
    */
    /// BORROW: `meshRef`, `workerScratchRef`: valid during the call.
    private void findDirectLight(PatchMesh meshRef, WorkerScratch workerScratchRef) {
        boolean lit = false;
        if ( meshRef.getSourceLevel() == 0 && meshRef.getReflectance().maximumComponent() > 0.0 ) {
            final VisibilityClassifier noRegions = new VisibilityClassifier(false);
            for ( int s = 0; s < meshesRef.size() && !lit; s++ ) {
                /// BORROW: element of `meshesRef`; valid in this method.
                final PatchMesh sourceRef = meshesRef.get(s);
                if ( sourceRef.getSourceLevel() != currentLevel - 1 || !meshRef.getFace().facing(sourceRef.getFace()) ) {
                    continue;
                }
                for ( int i = 0; i < meshRef.getNumberOfRoots() && !lit; i++ ) {
                    for ( int j = 0; j < sourceRef.getNumberOfRoots() && !lit; j++ ) {
                        // Before the location: always with shadow rays
                        /// OWN: used only in this method; released at its end.
                        final TriangleLink link = TriangleFormFactor.createLink(
                            meshRef.getRoot(i), sourceRef.getRoot(j), receiverRule, sourceRule, noRegions,
                            visibilityQueryRef, workerScratchRef, epsilon);
                        lit = link != null;
                    }
                }
            }
        }
        meshRef.setDirectlyLit(lit);
    }

    /**
    Source levels (doc/discontinuityMeshing.md, "Source levels"), source
    polygons and discontinuity location
    */
    private void prepareDiscontinuities() {
        if ( configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration.DiscontinuityMode.NO_DISCONTINUITIES ) {
            return;
        }
        if ( configuration.getDiscontinuities() == DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES ) {
            for ( int m = 0; m < meshesRef.size(); m++ ) {
                if ( meshesRef.get(m).getSelfEmittedRadiance().maximumComponent() > 0.0 ) {
                    meshesRef.get(m).setSourceLevel(1);
                }
            }
            for ( currentLevel = 2; currentLevel <= configuration.getSourceLevels(); currentLevel++ ) {
                runPhase(Phase.SOURCE_LEVELS);
                for ( int m = 0; m < meshesRef.size(); m++ ) {
                    if ( meshesRef.get(m).isDirectlyLit() ) {
                        meshesRef.get(m).setSourceLevel(currentLevel);
                        meshesRef.get(m).setDirectlyLit(false);
                    }
                }
            }
            SourcePolygonBuilder.build(meshesRef, configuration.getSourceLevels(), sources);
        }
        // Only needed by the location
        occluderIndex = new OccluderIndex(meshesRef);
        runPhase(Phase.LOCATION);
        occluderIndex = null;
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
    /// BORROW: `linkRef`: valid during the call.
    private LinkDecision decide(TriangleLink linkRef) {
        /// BORROW: result of `TriangleLink.getReceiver`; valid in this method.
        final TriangleElement receiverRef = linkRef.getReceiver();
        /// BORROW: result of `TriangleLink.getSource`; valid in this method.
        final TriangleElement sourceRef = linkRef.getSource();
        // The extrema are taken at cubature samples. They do not guarantee a
        // mathematical bound on form-factor or visibility variation between samples.
        final ColorRgb error = receiverRef.getMesh().getReflectance()
            .multiply(sourceRef.getRadiance())
            .multiply(linkRef.getMaximumPointFormFactor() - linkRef.getMinimumPointFormFactor())
            .absolute();
        final double threshold = powerErrorThresholdNumerator / (Math.PI * receiverRef.getArea());
        if ( error.maximumComponent() <= threshold ) {
            return LinkDecision.KEEP;
        }
        if ( linkRef.getVisibility() == ShadowRegions.Visibility.PARTIAL
          && receiverRef.getArea() > minimumArea
          && receiverRef.hasRelevantSegments(sourceRef.getMesh().getSourcePolygonIndex()) ) {
            return LinkDecision.SPLIT_RECEIVER;
        }
        if ( receiverRef.getArea() > sourceRef.getArea() ) {
            return receiverRef.getArea() > minimumArea ? LinkDecision.SPLIT_RECEIVER : LinkDecision.KEEP;
        }
        return sourceRef.getArea() > minimumArea ? LinkDecision.SPLIT_SOURCE : LinkDecision.KEEP;
    }

    /**
    Phase A over one tree: the elements that the links ask to split go to the
    worker's requests
    */
    /// BORROW: `elementRef`, `workerScratchRef`: valid during the call.
    private void evaluateTree(TriangleElement elementRef, WorkerScratch workerScratchRef) {
        for ( int i = 0; i < elementRef.getNumberOfLinks(); i++ ) {
            /// BORROW: result of `TriangleElement.getLink`; valid in this method.
            final TriangleLink linkRef = elementRef.getLink(i);
            switch ( decide(linkRef) ) {
                case SPLIT_RECEIVER:
                    workerScratchRef.countLinkToRefine();
                    if ( linkRef.getReceiver().isLeaf() ) {
                        workerScratchRef.getSplitRequests().add(linkRef.getReceiver());
                    }
                    break;
                case SPLIT_SOURCE:
                    workerScratchRef.countLinkToRefine();
                    if ( linkRef.getSource().isLeaf() ) {
                        workerScratchRef.getSplitRequests().add(linkRef.getSource());
                    }
                    break;
                default:
                    break;
            }
        }
        for ( int i = 0; i < elementRef.getNumberOfChildren(); i++ ) {
            evaluateTree(elementRef.getChild(i), workerScratchRef);
        }
    }

    /**
    Phase B: marks the requested leaves, then splits them in tree order. Returns
    whether any link asked for a split (of a leaf, or of an element already
    split, whose children take the link in phase C)
    */
    private boolean splitRequested() {
        boolean anyLink = false;
        boolean anyLeaf = false;
        for ( int w = 0; w < scratch.size(); w++ ) {
            if ( scratch.get(w).getLinksToRefine() > 0 ) {
                anyLink = true;
            }
            scratch.get(w).clearLinksToRefine();
            /// BORROW: result of `WorkerScratch.getSplitRequests`; valid in this method.
            final ArrayList<TriangleElement> requestsRef = scratch.get(w).getSplitRequests();
            for ( int i = 0; i < requestsRef.size(); i++ ) {
                requestsRef.get(i).setSplitRequested(true);
                anyLeaf = true;
            }
            requestsRef.clear();
        }
        if ( anyLeaf ) {
            for ( int m = 0; m < meshesRef.size(); m++ ) {
                for ( int i = 0; i < meshesRef.get(m).getNumberOfRoots(); i++ ) {
                    splitTree(meshesRef.get(m).getRoot(i));
                }
            }
        }
        return anyLink;
    }

    /// ARENA: `elementRef`: element of the tree of its `PatchMesh`; released with the patch mesh.
    private void splitTree(TriangleElement elementRef) {
        if ( elementRef.isLeaf() ) {
            if ( elementRef.isSplitRequested() ) {
                elementRef.setSplitRequested(false);
                TriangleSplitter.split(elementRef, numberOfElements, minimumArea, elementRef.getMesh().getLengthTolerance());
            }
            return;
        }
        for ( int i = 0; i < elementRef.getNumberOfChildren(); i++ ) {
            splitTree(elementRef.getChild(i));
        }
    }

    /**
    Phase C over one tree: the children first, so that the links an element
    hands down to its children wait for the next round. The decision of a link
    is the one of phase A (same inputs)
    */
    /// BORROW: `elementRef`, `workerScratchRef`: valid during the call.
    private void relinkTree(TriangleElement elementRef, WorkerScratch workerScratchRef) {
        for ( int i = 0; i < elementRef.getNumberOfChildren(); i++ ) {
            relinkTree(elementRef.getChild(i), workerScratchRef);
        }
        if ( elementRef.getNumberOfLinks() == 0 ) {
            return;
        }
        final ArrayList<TriangleLink> links = new ArrayList<>();
        elementRef.releaseLinks(links);
        for ( int i = 0; i < links.size(); i++ ) {
            /// OWN: taken from the element by `releaseLinks`; released here when it is split, else
            /// given back with `addLink`.
            final TriangleLink link = links.get(i);
            final LinkDecision decision = decide(link);
            /// BORROW: result of `TriangleLink.getReceiver`; valid in this method.
            final TriangleElement receiverRef = link.getReceiver();
            /// BORROW: result of `TriangleLink.getSource`; valid in this method.
            final TriangleElement sourceRef = link.getSource();
            if ( decision == LinkDecision.SPLIT_RECEIVER && !receiverRef.isLeaf() ) {
                for ( int c = 0; c < receiverRef.getNumberOfChildren(); c++ ) {
                    /// OWN: handed to list `links`.
                    final TriangleLink child = TriangleFormFactor.createLink(
                        receiverRef.getChild(c), sourceRef, receiverRule, sourceRule, classifier, visibilityQueryRef, workerScratchRef,
                        epsilon);
                    if ( child != null ) {
                        receiverRef.getChild(c).addLink(child);
                    }
                }
            }
            else if ( decision == LinkDecision.SPLIT_SOURCE && !sourceRef.isLeaf() ) {
                for ( int c = 0; c < sourceRef.getNumberOfChildren(); c++ ) {
                    /// OWN: handed to list `links`.
                    final TriangleLink child = TriangleFormFactor.createLink(
                        receiverRef, sourceRef.getChild(c), receiverRule, sourceRule, classifier, visibilityQueryRef, workerScratchRef,
                        epsilon);
                    if ( child != null ) {
                        elementRef.addLink(child);
                    }
                }
            }
            else {
                elementRef.addLink(link);
            }
        }
    }

    /**
    Received radiance of every element of the tree: the sum over its links, in
    list order, of the form factor times the source radiance of the previous
    iteration
    */
    /// BORROW: `elementRef`: valid during the call.
    private void gatherTree(TriangleElement elementRef) {
        ColorRgb received = new ColorRgb(0.0, 0.0, 0.0);
        elementRef.setClusterReceived(new ColorRgb());
        for ( int i = 0; i < elementRef.getNumberOfLinks(); i++ ) {
            /// BORROW: result of `TriangleElement.getLink`; valid in this method.
            final TriangleLink linkRef = elementRef.getLink(i);
            received = received.addScaled(linkRef.getFormFactor(), linkRef.getSource().getRadiance());
        }
        elementRef.setReceivedRadiance(received);
        final int clusterKey = clusters.getNumberOfClusters() + elementRef.getId();
        if ( clusterGatherHeads[clusterKey] >= 0 ) {
            gatherClusterReceiver(clusterKey);
        }
        for ( int i = 0; i < elementRef.getNumberOfChildren(); i++ ) {
            gatherTree(elementRef.getChild(i));
        }
    }

    /**
    Constant basis push-pull: the received radiance is pushed down to the
    leaves, where B = E + rho (received), and the area average is pulled up
    */
    /// BORROW: `elementRef`, `meshRef`: valid during the call.
    private static ColorRgb pushPullTree(TriangleElement elementRef, ColorRgb receivedAbove, PatchMesh meshRef) {
        final ColorRgb received = receivedAbove.add(elementRef.getReceivedRadiance());
        final ColorRgb radiance;
        if ( elementRef.isLeaf() ) {
            radiance = meshRef.getSelfEmittedRadiance().add(meshRef.getReflectance().multiply(received));
        }
        else {
            ColorRgb sum = new ColorRgb(0.0, 0.0, 0.0);
            for ( int i = 0; i < elementRef.getNumberOfChildren(); i++ ) {
                /// BORROW: result of `TriangleElement.getChild`; valid in this method.
                final TriangleElement childRef = elementRef.getChild(i);
                sum = sum.addScaled(childRef.getArea(), pushPullTree(childRef, received, meshRef));
            }
            radiance = sum.multiply(1.0 / elementRef.getArea());
        }
        elementRef.setRadiance(radiance);
        return radiance;
    }

    /// BORROW: `elementRef`: valid during the call.
    private static long countLinks(TriangleElement elementRef) {
        long count = elementRef.getNumberOfLinks();
        for ( int i = 0; i < elementRef.getNumberOfChildren(); i++ ) {
            count += countLinks(elementRef.getChild(i));
        }
        return count;
    }

    /// BORROW: `meshRef`: kept in attribute `meshRef` (see its owner).
    private void buildLocalMesh(PatchMesh meshRef) {
        /// BORROW: one of the triangulators of this method; valid in this method.
        final PolygonTriangulator triangulatorRef;
        if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration.LocalPass.CONFORMING_LOCAL_PASS ) {
            triangulatorRef = new ConformingTriangulator();
        }
        else if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration.LocalPass.REFINED_LOCAL_PASS ) {
            triangulatorRef = new RefinedTriangulator();
        }
        else {
            triangulatorRef = new DelaunayTriangulator();
        }
        meshRef.setLocalMesh(new LocalMesh(meshRef, triangulatorRef));
    }

    /**
    Phase LOCAL_SHADE over the global node indices first to last - 1, which may
    span several patches. Each node value depends only on the solved hierarchy,
    so the blocks give the same values at any number of workers
    */
    /// BORROW: `workerScratchRef`: valid during the call.
    private void shadeLocalNodes(long first, long last, WorkerScratch workerScratchRef) {
        LinkShader.Method method = LinkShader.Method.METHOD_D;
        if ( configuration.getShading() == DiscontinuityMeshingConfiguration.Shading.SHADING_A ) {
            method = LinkShader.Method.METHOD_A;
        }
        else if ( configuration.getShading() == DiscontinuityMeshingConfiguration.Shading.SHADING_B ) {
            method = LinkShader.Method.METHOD_B;
        }
        final boolean recomputeVisibility = configuration.getDiscontinuities()
            == DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES;
        // The patch of the first node: the last start not after it
        int low = 0;
        int high = meshesRef.size() - 1;
        while ( low < high ) {
            final int middle = (low + high + 1) / 2;
            if ( localNodeStart[middle] <= first ) {
                low = middle;
            }
            else {
                high = middle - 1;
            }
        }
        for ( int m = low; m < meshesRef.size() && localNodeStart[m] < last; m++ ) {
            final long from = first > localNodeStart[m] ? first : localNodeStart[m];
            final long to = last < localNodeStart[m + 1] ? last : localNodeStart[m + 1];
            if ( from < to ) {
                meshesRef.get(m).getLocalMeshForUpdate().shadeNodes(
                    (int)(from - localNodeStart[m]), (int)(to - localNodeStart[m]),
                    method, recomputeVisibility, visibilityQueryRef, workerScratchRef, epsilon);
            }
        }
    }

    /** One Jacobi iteration; the first one links the root elements first */
    public void iterate(double inEpsilon) {
        epsilon = inEpsilon;
        long start = System.nanoTime();
        if ( iterationNumber == 0 ) {
            prepareDiscontinuities();
            clusters.markDiscontinuities();
            locationSeconds = (double)(System.nanoTime() - start) * 1.0e-9;
            start = System.nanoTime();
            initialClusterLinks();
        }
        iterationNumber++;

        refinementRounds = 0;
        boolean refining = true;
        while ( refining && refinementRounds < MAXIMUM_REFINEMENT_ROUNDS ) {
            runPhase(Phase.EVALUATE);
            runPhase(Phase.EVALUATE_CLUSTERS);
            refining = splitRequested();
            if ( refining ) {
                relinkClusterLinks();
                refinementRounds++;
            }
        }

        gatherClusterLinks();
        clusters.pushReceived();
        runPhase(Phase.PUSH_PULL);
        clusters.updateRadiance();

        numberOfLinks = clusterLinks.size();
        for ( int m = 0; m < meshesRef.size(); m++ ) {
            for ( int i = 0; i < meshesRef.get(m).getNumberOfRoots(); i++ ) {
                numberOfLinks += countLinks(meshesRef.get(m).getRoot(i));
            }
        }
        globalSeconds += (double)(System.nanoTime() - start) * 1.0e-9;
    }

    /** The local mesh of every patch from the current solution, unless the local pass is disabled */
    public void buildLocalPass() {
        if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS ) {
            return;
        }
        final long start = System.nanoTime();
        runPhase(Phase.LOCAL_PASS);
        localNodeStart = new long[meshesRef.size() + 1];
        localNodeStart[0] = 0;
        for ( int m = 0; m < meshesRef.size(); m++ ) {
            localNodeStart[m + 1] = localNodeStart[m] + meshesRef.get(m).getLocalMesh().getNumberOfNodes();
        }
        runPhase(Phase.LOCAL_SHADE);
        localNodeStart = null;
        runPhase(Phase.LOCAL_FINISH);
        localSeconds = (double)(System.nanoTime() - start) * 1.0e-9;
        localTriangles = 0;
        for ( int m = 0; m < meshesRef.size(); m++ ) {
            localTriangles += meshesRef.get(m).getLocalMesh().getNumberOfTriangles();
        }
    }

    public int getIterationNumber() {
        return iterationNumber;
    }

    public int getNumberOfElements() {
        return numberOfElements[0];
    }

    public int getNumberOfClusters() {
        return clusters.getNumberOfClusters();
    }

    public long getNumberOfLinks() {
        return numberOfLinks;
    }

    public long getNumberOfClusterLinks() {
        return clusterLinks.size();
    }

    public int getRefinementRounds() {
        return refinementRounds;
    }

    public long getShadowRays() {
        long rays = 0;
        for ( int i = 0; i < scratch.size(); i++ ) {
            rays += scratch.get(i).getShadowRays();
        }
        return rays;
    }

    public ArrayList<SourcePolygon> getSources() {
        return sources;
    }

    /** Wall time of the source levels and the discontinuity location */
    public double getLocationSeconds() {
        return locationSeconds;
    }

    /** Wall time of the global pass (links and iterations), all iterations */
    public double getGlobalSeconds() {
        return globalSeconds;
    }

    /** Wall time of the last local pass */
    public double getLocalSeconds() {
        return localSeconds;
    }

    /** Triangles of the last local pass */
    public long getLocalTriangles() {
        return localTriangles;
    }
}
