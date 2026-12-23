package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver;

import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicLong;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.conforming.ConformingTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunay.DelaunayTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement.RefinedTriangulator;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureDegree;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureFamily;
import vsdk.toolkit.numericalAnalysis.cubatureRules.TriangleCubatureRule;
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
    private final ArrayList<PatchMesh> meshes;
    private final ClusterHierarchy clusters;
    private ArrayList<ClusterLink> clusterLinks;
    private ClusterRelinkResult[] clusterRelinkResults;
    private int[] clusterGatherHeads;
    private int[] clusterGatherNext;
    private int[] clusterGatherTasks;
    private int clusterGatherTaskCount;
    private final GalerkinVisibilityQuery visibilityQuery;
    private final TriangleCubatureRule receiverRule;
    private final TriangleCubatureRule sourceRule;
    private final int numberOfThreads;
    private final double minimumArea;
    private final double powerErrorThresholdNumerator;
    private final VisibilityClassifier classifier;
    private final ArrayList<WorkerScratch> scratch; // One per worker
    private final WorkerPool pool;
    private final MemoryGuard memoryGuard;
    private final ArrayList<SourcePolygon> sources;
    private OccluderIndex occluderIndex; // During the location only
    private int currentLevel; // Level whose sources the SOURCE_LEVELS phase looks for
    private final AtomicLong nextMesh;
    private final AtomicLong nextClusterLink;
    private final AtomicLong nextLocalNode;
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
    public ParallelJacobiSolver(
        DiscontinuityMeshingConfiguration inConfiguration,
        ArrayList<PatchMesh> inMeshes,
        GalerkinGeometryTable geometries,
        int clusterRoot,
        ArrayList<PatchMesh> meshesByFace,
        GalerkinVisibilityQuery inVisibilityQuery,
        GalerkinRadiometry radiometry,
        int firstElementId) {
        configuration = inConfiguration;
        meshes = inMeshes;
        clusters = new ClusterHierarchy(geometries, clusterRoot, meshesByFace);
        clusterLinks = new ArrayList<>();
        clusterRelinkResults = null;
        clusterGatherHeads = null;
        clusterGatherNext = null;
        clusterGatherTasks = null;
        clusterGatherTaskCount = 0;
        visibilityQuery = inVisibilityQuery;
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
            scratch.add(new WorkerScratch(visibilityQuery));
        }
        pool = new WorkerPool(numberOfThreads);
    }

    /** Stops the pool threads and releases the cluster tree: the counterpart of the C++ destructor */
    public void destroy() {
        pool.destroy();
        occluderIndex = null;
        clusters.destroy();
    }

    private void addPair(ClusterPair pair, ArrayList<ClusterLink> output) {
        final TriangleElement receiver = pair.getReceiver().getTriangle();
        final TriangleElement source = pair.getSource().getTriangle();
        if ( receiver != null && source != null ) {
            if ( receiver.getMesh() == source.getMesh()
              || !receiver.getMesh().getFace().facing(source.getMesh().getFace()) ) {
                return;
            }
            final TriangleLink link = TriangleFormFactor.createLink(receiver, source, receiverRule, sourceRule,
                classifier, visibilityQuery, scratch.get(0), epsilon);
            if ( link != null ) {
                receiver.addLink(link);
            }
        }
        else {
            output.add(new ClusterLink(pair, visibilityQuery, scratch.get(0), epsilon));
        }
    }

    private void initialClusterLinks() {
        final ArrayList<ClusterPair> pairs = new ArrayList<>();
        ClusterPair.buildInitial(clusters.getRoot(), pairs);
        for ( int i = 0; i < pairs.size(); i++ ) {
            addPair(pairs.get(i), clusterLinks);
        }
    }

    private void evaluateClusterLink(int index, WorkerScratch work) {
        final ClusterLink link = clusterLinks.get(index);
        final ClusterRefinement.Decision decision = ClusterRefinement.decide(
            link.getPair(), link.getTransport(), minimumArea, powerErrorThresholdNumerator);
        if ( decision == ClusterRefinement.Decision.KEEP ) {
            return;
        }
        work.countLinkToRefine();
        final ClusterEndpoint endpoint = decision == ClusterRefinement.Decision.SPLIT_RECEIVER
            ? link.getPair().getReceiver() : link.getPair().getSource();
        final TriangleElement element = endpoint.getTriangle();
        if ( element != null && element.isLeaf() ) {
            work.getSplitRequests().add(element);
        }
    }

    private void addRelinkedPair(ClusterPair pair, ClusterRelinkResult output, WorkerScratch work) {
        final TriangleElement receiver = pair.getReceiver().getTriangle();
        final TriangleElement source = pair.getSource().getTriangle();
        if ( receiver != null && source != null ) {
            if ( receiver.getMesh() == source.getMesh()
              || !receiver.getMesh().getFace().facing(source.getMesh().getFace()) ) {
                return;
            }
            final TriangleLink link = TriangleFormFactor.createLink(receiver, source, receiverRule, sourceRule,
                classifier, visibilityQuery, work, epsilon);
            if ( link != null ) {
                output.addTriangle(link);
            }
        }
        else {
            output.addCluster(new ClusterLink(pair, visibilityQuery, work, epsilon));
        }
    }

    private void relinkClusterLink(int index, WorkerScratch work) {
        final ClusterLink link = clusterLinks.get(index);
        final ClusterPair pair = link.getPair();
        final ClusterRelinkResult output = clusterRelinkResults[index];
        final ClusterRefinement.Decision decision = ClusterRefinement.decide(
            pair, link.getTransport(), minimumArea, powerErrorThresholdNumerator);
        final ClusterEndpoint endpoint = decision == ClusterRefinement.Decision.SPLIT_RECEIVER
            ? pair.getReceiver() : pair.getSource();
        if ( decision == ClusterRefinement.Decision.KEEP || endpoint.getNumberOfChildren() == 0 ) {
            output.keep(link);
            return;
        }
        for ( int j = 0; j < endpoint.getNumberOfChildren(); j++ ) {
            addRelinkedPair(decision == ClusterRefinement.Decision.SPLIT_RECEIVER
                ? new ClusterPair(endpoint.getChild(j), pair.getSource())
                : new ClusterPair(pair.getReceiver(), endpoint.getChild(j)), output, work);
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

    private static void clearClusterReceived(ClusterNode node) {
        if ( node == null ) {
            return;
        }
        node.setReceivedRadiance(new ColorRgb());
        for ( int i = 0; i < node.getNumberOfChildren(); i++ ) {
            clearClusterReceived(node.getChild(i));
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
                final ClusterNode node = receiver.getCluster();
                node.setReceivedRadiance(node.getReceivedRadiance().add(contribution));
            }
            else {
                final TriangleElement element = receiver.getTriangle();
                element.setReceivedRadiance(element.getReceivedRadiance().add(contribution));
                element.setClusterReceived(element.getClusterReceived().add(contribution));
            }
        }
    }

    private void gatherClusterLinks() {
        clearClusterReceived(clusters.getRoot());
        final int keyCount = clusters.getNumberOfClusters() + numberOfElements[0];
        clusterGatherHeads = new int[keyCount];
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
        final WorkerScratch workerScratch = scratch.get(worker);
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
                    evaluateClusterLink((int)i, workerScratch);
                }
            }
            return;
        }
        if ( phase == Phase.LOCAL_SHADE ) {
            final long count = localNodeStart[meshes.size()];
            for ( long first = nextLocalNode.getAndAdd(LOCAL_NODE_BLOCK); first < count;
                  first = nextLocalNode.getAndAdd(LOCAL_NODE_BLOCK) ) {
                if ( memoryGuard.check() ) {
                    return;
                }
                shadeLocalNodes(first, first + LOCAL_NODE_BLOCK < count ? first + LOCAL_NODE_BLOCK : count,
                    workerScratch);
            }
            return;
        }
        for ( long i = nextMesh.getAndIncrement(); i < meshes.size(); i = nextMesh.getAndIncrement() ) {
            if ( memoryGuard.check() ) {
                return;
            }
            processMesh(phase, meshes.get((int)i), workerScratch);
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
                        relinkClusterLink((int)i, workerScratch);
                    }
                    else {
                        gatherClusterReceiver(clusterGatherTasks[(int)i]);
                    }
                }
            }
        }
    }

    private void processMesh(Phase phase, PatchMesh mesh, WorkerScratch workerScratch) {
        switch ( phase ) {
            case EVALUATE_CLUSTERS:
            case LOCAL_SHADE:
                break; // Handled by workOnPhase
            case SOURCE_LEVELS:
                findDirectLight(mesh, workerScratch);
                break;
            case LOCATION:
                DiscontinuityLocator.locate(
                    mesh,
                    meshes,
                    sources,
                    occluderIndex,
                    configuration.getDiscontinuities()
                        == DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES,
                    workerScratch.getClipper());
                mesh.assignSegmentsToRoots();
                break;
            case EVALUATE:
                for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
                    evaluateTree(mesh.getRoot(i), workerScratch);
                }
                break;
            case RELINK:
                for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
                    relinkTree(mesh.getRoot(i), workerScratch);
                }
                break;
            case GATHER:
                for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
                    gatherTree(mesh.getRoot(i));
                }
                break;
            case PUSH_PULL:
                for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
                    pushPullTree(mesh.getRoot(i), clusters.getReceivedForFace(mesh.getFaceIndex()), mesh);
                }
                break;
            case LOCAL_PASS:
                buildLocalMesh(mesh);
                break;
            case LOCAL_FINISH:
                mesh.getLocalMeshForUpdate().finish();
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
    private void findDirectLight(PatchMesh mesh, WorkerScratch workerScratch) {
        boolean lit = false;
        if ( mesh.getSourceLevel() == 0 && mesh.getReflectance().maximumComponent() > 0.0 ) {
            final VisibilityClassifier noRegions = new VisibilityClassifier(false);
            for ( int s = 0; s < meshes.size() && !lit; s++ ) {
                final PatchMesh source = meshes.get(s);
                if ( source.getSourceLevel() != currentLevel - 1 || !mesh.getFace().facing(source.getFace()) ) {
                    continue;
                }
                for ( int i = 0; i < mesh.getNumberOfRoots() && !lit; i++ ) {
                    for ( int j = 0; j < source.getNumberOfRoots() && !lit; j++ ) {
                        // Before the location: always with shadow rays
                        final TriangleLink link = TriangleFormFactor.createLink(
                            mesh.getRoot(i), source.getRoot(j), receiverRule, sourceRule, noRegions,
                            visibilityQuery, workerScratch, epsilon);
                        lit = link != null;
                    }
                }
            }
        }
        mesh.setDirectlyLit(lit);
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
            for ( int m = 0; m < meshes.size(); m++ ) {
                if ( meshes.get(m).getSelfEmittedRadiance().maximumComponent() > 0.0 ) {
                    meshes.get(m).setSourceLevel(1);
                }
            }
            for ( currentLevel = 2; currentLevel <= configuration.getSourceLevels(); currentLevel++ ) {
                runPhase(Phase.SOURCE_LEVELS);
                for ( int m = 0; m < meshes.size(); m++ ) {
                    if ( meshes.get(m).isDirectlyLit() ) {
                        meshes.get(m).setSourceLevel(currentLevel);
                        meshes.get(m).setDirectlyLit(false);
                    }
                }
            }
            SourcePolygonBuilder.build(meshes, configuration.getSourceLevels(), sources);
        }
        // Only needed by the location
        occluderIndex = new OccluderIndex(meshes);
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
    private LinkDecision decide(TriangleLink link) {
        final TriangleElement receiver = link.getReceiver();
        final TriangleElement source = link.getSource();
        // The extrema are taken at cubature samples. They do not guarantee a
        // mathematical bound on form-factor or visibility variation between samples.
        final ColorRgb error = receiver.getMesh().getReflectance()
            .multiply(source.getRadiance())
            .multiply(link.getMaximumPointFormFactor() - link.getMinimumPointFormFactor())
            .absolute();
        final double threshold = powerErrorThresholdNumerator / (Math.PI * receiver.getArea());
        if ( error.maximumComponent() <= threshold ) {
            return LinkDecision.KEEP;
        }
        if ( link.getVisibility() == ShadowRegions.Visibility.PARTIAL
          && receiver.getArea() > minimumArea
          && receiver.hasRelevantSegments(source.getMesh().getSourcePolygonIndex()) ) {
            return LinkDecision.SPLIT_RECEIVER;
        }
        if ( receiver.getArea() > source.getArea() ) {
            return receiver.getArea() > minimumArea ? LinkDecision.SPLIT_RECEIVER : LinkDecision.KEEP;
        }
        return source.getArea() > minimumArea ? LinkDecision.SPLIT_SOURCE : LinkDecision.KEEP;
    }

    /**
    Phase A over one tree: the elements that the links ask to split go to the
    worker's requests
    */
    private void evaluateTree(TriangleElement element, WorkerScratch workerScratch) {
        for ( int i = 0; i < element.getNumberOfLinks(); i++ ) {
            final TriangleLink link = element.getLink(i);
            switch ( decide(link) ) {
                case SPLIT_RECEIVER:
                    workerScratch.countLinkToRefine();
                    if ( link.getReceiver().isLeaf() ) {
                        workerScratch.getSplitRequests().add(link.getReceiver());
                    }
                    break;
                case SPLIT_SOURCE:
                    workerScratch.countLinkToRefine();
                    if ( link.getSource().isLeaf() ) {
                        workerScratch.getSplitRequests().add(link.getSource());
                    }
                    break;
                default:
                    break;
            }
        }
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            evaluateTree(element.getChild(i), workerScratch);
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
            final ArrayList<TriangleElement> requests = scratch.get(w).getSplitRequests();
            for ( int i = 0; i < requests.size(); i++ ) {
                requests.get(i).setSplitRequested(true);
                anyLeaf = true;
            }
            requests.clear();
        }
        if ( anyLeaf ) {
            for ( int m = 0; m < meshes.size(); m++ ) {
                for ( int i = 0; i < meshes.get(m).getNumberOfRoots(); i++ ) {
                    splitTree(meshes.get(m).getRoot(i));
                }
            }
        }
        return anyLink;
    }

    private void splitTree(TriangleElement element) {
        if ( element.isLeaf() ) {
            if ( element.isSplitRequested() ) {
                element.setSplitRequested(false);
                TriangleSplitter.split(element, numberOfElements, minimumArea, element.getMesh().getLengthTolerance());
            }
            return;
        }
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            splitTree(element.getChild(i));
        }
    }

    /**
    Phase C over one tree: the children first, so that the links an element
    hands down to its children wait for the next round. The decision of a link
    is the one of phase A (same inputs)
    */
    private void relinkTree(TriangleElement element, WorkerScratch workerScratch) {
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            relinkTree(element.getChild(i), workerScratch);
        }
        if ( element.getNumberOfLinks() == 0 ) {
            return;
        }
        final ArrayList<TriangleLink> links = new ArrayList<>();
        element.releaseLinks(links);
        for ( int i = 0; i < links.size(); i++ ) {
            final TriangleLink link = links.get(i);
            final LinkDecision decision = decide(link);
            final TriangleElement receiver = link.getReceiver();
            final TriangleElement source = link.getSource();
            if ( decision == LinkDecision.SPLIT_RECEIVER && !receiver.isLeaf() ) {
                for ( int c = 0; c < receiver.getNumberOfChildren(); c++ ) {
                    final TriangleLink child = TriangleFormFactor.createLink(
                        receiver.getChild(c), source, receiverRule, sourceRule, classifier, visibilityQuery, workerScratch,
                        epsilon);
                    if ( child != null ) {
                        receiver.getChild(c).addLink(child);
                    }
                }
            }
            else if ( decision == LinkDecision.SPLIT_SOURCE && !source.isLeaf() ) {
                for ( int c = 0; c < source.getNumberOfChildren(); c++ ) {
                    final TriangleLink child = TriangleFormFactor.createLink(
                        receiver, source.getChild(c), receiverRule, sourceRule, classifier, visibilityQuery, workerScratch,
                        epsilon);
                    if ( child != null ) {
                        element.addLink(child);
                    }
                }
            }
            else {
                element.addLink(link);
            }
        }
    }

    /**
    Received radiance of every element of the tree: the sum over its links, in
    list order, of the form factor times the source radiance of the previous
    iteration
    */
    private void gatherTree(TriangleElement element) {
        ColorRgb received = new ColorRgb(0.0, 0.0, 0.0);
        element.setClusterReceived(new ColorRgb());
        for ( int i = 0; i < element.getNumberOfLinks(); i++ ) {
            final TriangleLink link = element.getLink(i);
            received = received.addScaled(link.getFormFactor(), link.getSource().getRadiance());
        }
        element.setReceivedRadiance(received);
        final int clusterKey = clusters.getNumberOfClusters() + element.getId();
        if ( clusterGatherHeads[clusterKey] >= 0 ) {
            gatherClusterReceiver(clusterKey);
        }
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            gatherTree(element.getChild(i));
        }
    }

    /**
    Constant basis push-pull: the received radiance is pushed down to the
    leaves, where B = E + rho (received), and the area average is pulled up
    */
    private static ColorRgb pushPullTree(TriangleElement element, ColorRgb receivedAbove, PatchMesh mesh) {
        final ColorRgb received = receivedAbove.add(element.getReceivedRadiance());
        final ColorRgb radiance;
        if ( element.isLeaf() ) {
            radiance = mesh.getSelfEmittedRadiance().add(mesh.getReflectance().multiply(received));
        }
        else {
            ColorRgb sum = new ColorRgb(0.0, 0.0, 0.0);
            for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
                final TriangleElement child = element.getChild(i);
                sum = sum.addScaled(child.getArea(), pushPullTree(child, received, mesh));
            }
            radiance = sum.multiply(1.0 / element.getArea());
        }
        element.setRadiance(radiance);
        return radiance;
    }

    private static long countLinks(TriangleElement element) {
        long count = element.getNumberOfLinks();
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            count += countLinks(element.getChild(i));
        }
        return count;
    }

    private void buildLocalMesh(PatchMesh mesh) {
        final PolygonTriangulator triangulator;
        if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration.LocalPass.CONFORMING_LOCAL_PASS ) {
            triangulator = new ConformingTriangulator();
        }
        else if ( configuration.getLocalPass() == DiscontinuityMeshingConfiguration.LocalPass.REFINED_LOCAL_PASS ) {
            triangulator = new RefinedTriangulator();
        }
        else {
            triangulator = new DelaunayTriangulator();
        }
        mesh.setLocalMesh(new LocalMesh(mesh, triangulator));
    }

    /**
    Phase LOCAL_SHADE over the global node indices first to last - 1, which may
    span several patches. Each node value depends only on the solved hierarchy,
    so the blocks give the same values at any number of workers
    */
    private void shadeLocalNodes(long first, long last, WorkerScratch workerScratch) {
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
        int high = meshes.size() - 1;
        while ( low < high ) {
            final int middle = (low + high + 1) / 2;
            if ( localNodeStart[middle] <= first ) {
                low = middle;
            }
            else {
                high = middle - 1;
            }
        }
        for ( int m = low; m < meshes.size() && localNodeStart[m] < last; m++ ) {
            final long from = first > localNodeStart[m] ? first : localNodeStart[m];
            final long to = last < localNodeStart[m + 1] ? last : localNodeStart[m + 1];
            if ( from < to ) {
                meshes.get(m).getLocalMeshForUpdate().shadeNodes(
                    (int)(from - localNodeStart[m]), (int)(to - localNodeStart[m]),
                    method, recomputeVisibility, visibilityQuery, workerScratch, epsilon);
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
        for ( int m = 0; m < meshes.size(); m++ ) {
            for ( int i = 0; i < meshes.get(m).getNumberOfRoots(); i++ ) {
                numberOfLinks += countLinks(meshes.get(m).getRoot(i));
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
        localNodeStart = new long[meshes.size() + 1];
        localNodeStart[0] = 0;
        for ( int m = 0; m < meshes.size(); m++ ) {
            localNodeStart[m + 1] = localNodeStart[m] + meshes.get(m).getLocalMesh().getNumberOfNodes();
        }
        runPhase(Phase.LOCAL_SHADE);
        localNodeStart = null;
        runPhase(Phase.LOCAL_FINISH);
        localSeconds = (double)(System.nanoTime() - start) * 1.0e-9;
        localTriangles = 0;
        for ( int m = 0; m < meshes.size(); m++ ) {
            localTriangles += meshes.get(m).getLocalMesh().getNumberOfTriangles();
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
