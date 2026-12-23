import { System } from "../../../../../../../java/lang/System.js";
import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import { ConformingTriangulator } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.js";
import { DelaunayTriangulator } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.js";
import { RefinedTriangulator } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.js";
import type { PolygonTriangulator } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.js";
import { CubatureDegree } from "../../../../../numericalAnalysis/cubatureRules/CubatureDegree.js";
import { CubatureFamily } from "../../../../../numericalAnalysis/cubatureRules/CubatureFamily.js";
import { TriangleCubatureRule } from "../../../../../numericalAnalysis/cubatureRules/TriangleCubatureRule.js";
import type { GalerkinGeometryTable } from "../../hierarchicalModel/GalerkinGeometryTable.js";
import type { GalerkinRadiometry } from "../../hierarchicalModel/GalerkinRadiometry.js";
import type { GalerkinVisibilityQuery } from "../../shaftCulling/GalerkinVisibilityQuery.js";
import { ClusterHierarchy } from "../clustering/ClusterHierarchy.js";
import { ClusterLink } from "../clustering/ClusterLink.js";
import type { ClusterNode } from "../clustering/ClusterNode.js";
import { ClusterPair } from "../clustering/ClusterPair.js";
import { ClusterRefinement } from "../clustering/ClusterRefinement.js";
import { ClusterRelinkResult } from "../clustering/ClusterRelinkResult.js";
import { DiscontinuityLocator } from "../discontinuities/DiscontinuityLocator.js";
import { OccluderIndex } from "../discontinuities/OccluderIndex.js";
import { ShadowRegions } from "../discontinuities/ShadowRegions.js";
import { DiscontinuityMeshingConfiguration } from "../DiscontinuityMeshingConfiguration.js";
import type { SourcePolygon } from "../geometry/SourcePolygon.js";
import { SourcePolygonBuilder } from "../geometry/SourcePolygonBuilder.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";
import { TriangleSplitter } from "../hierarchy/TriangleSplitter.js";
import type { TriangleLink } from "../linking/TriangleLink.js";
import { LinkShader } from "../reconstruction/LinkShader.js";
import { LocalMesh } from "../reconstruction/LocalMesh.js";
import { TriangleFormFactor } from "../transport/TriangleFormFactor.js";
import { VisibilityClassifier } from "../transport/VisibilityClassifier.js";
import { MemoryGuard } from "./MemoryGuard.js";
import { WorkerPool } from "./WorkerPool.js";
import { WorkerScratch } from "./WorkerScratch.js";

enum Phase {
    SOURCE_LEVELS,
    LOCATION,
    EVALUATE,
    EVALUATE_CLUSTERS,
    RELINK,
    GATHER,
    PUSH_PULL,
    LOCAL_PASS, // Triangulation and nodes of each patch
    LOCAL_SHADE, // Node values, in blocks over the nodes of all the patches
    LOCAL_FINISH, // Quadratic triangles and grid of each patch
}

enum LinkDecision {
    KEEP,
    SPLIT_RECEIVER,
    SPLIT_SOURCE,
}

/**
The task of one phase on the pool: every worker takes patches (or blocks)
from the counters of the phase until there are none left
*/
class PhaseTask implements WorkerPool.Task {
    // The solver's work of one worker in one phase (C++: the solver and its workOnPhase)
    private readonly workOnPhase: (phase: Phase, worker: number) => void;
    private readonly phase: Phase;

    public constructor(inWorkOnPhase: (phase: Phase, worker: number) => void, inPhase: Phase) {
        this.workOnPhase = inWorkOnPhase;
        this.phase = inPhase;
    }

    public work(worker: number): void {
        this.workOnPhase(this.phase, worker);
    }
}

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
The phases run on a WorkerPool created with the solver. Triangle-link
phases run over patches, handed out to workers by a counter. A MemoryGuard
stops the solve when the resident memory goes over the limit of the
configuration. Cluster-link evaluation and relinking use worker-owned
requests and outputs, with an ordered merge. Cluster gathering gives each
receiver one writer and preserves its link order.
TypeScript: the WorkerPool runs the workers one after the other in the
calling thread (see WorkerPool), so the counters are plain numbers; the
phases, the per worker scratch and the ordered merges are kept as in C++,
and give its results.
*/
export class ParallelJacobiSolver {
    private static readonly RECEIVER_CUBATURE_DEGREE = CubatureDegree.DEGREE_5;
    private static readonly SOURCE_CUBATURE_DEGREE = CubatureDegree.DEGREE_4;
    // Guard against a refinement that would not end
    private static readonly MAXIMUM_REFINEMENT_ROUNDS = 64;
    // Items a worker takes at once from the shared counters of the cluster phases
    private static readonly CLUSTER_LINK_BLOCK = 1024;
    private static readonly CLUSTER_GATHER_BLOCK = 16;
    private static readonly LOCAL_NODE_BLOCK = 64;
    // Exit status of a solve stopped by the memory guard
    private static readonly OUT_OF_MEMORY_EXIT_STATUS = 3;
    private static readonly BYTES_PER_GIB = 1024.0 * 1024.0 * 1024.0;

    private readonly configuration: DiscontinuityMeshingConfiguration;
    private readonly meshes: readonly PatchMesh[];
    private readonly clusters: ClusterHierarchy;
    private clusterLinks: ClusterLink[];
    private clusterRelinkResults: ClusterRelinkResult[] | null;
    private clusterGatherHeads: Int32Array | null;
    private clusterGatherNext: Int32Array | null;
    private clusterGatherTasks: Int32Array | null;
    private clusterGatherTaskCount: number;
    private readonly visibilityQuery: GalerkinVisibilityQuery;
    private readonly receiverRule: TriangleCubatureRule;
    private readonly sourceRule: TriangleCubatureRule;
    private readonly numberOfThreads: number;
    private readonly minimumArea: number;
    private readonly powerErrorThresholdNumerator: number;
    private readonly classifier: VisibilityClassifier;
    private readonly scratch: WorkerScratch[]; // One per worker
    private readonly pool: WorkerPool;
    private readonly memoryGuard: MemoryGuard;
    private readonly sources: SourcePolygon[];
    private occluderIndex: OccluderIndex | null; // During the location only
    private currentLevel: number; // Level whose sources the SOURCE_LEVELS phase looks for
    private nextMesh: number;
    private nextClusterLink: number;
    private nextLocalNode: number;
    private localNodeStart: number[] | null; // Of the LOCAL_SHADE phase: first global node index of each patch, and the total
    private readonly numberOfElements: number[]; // One element: TriangleSplitter advances it
    private iterationNumber: number;
    private refinementRounds: number;
    private numberOfLinks: number;
    private epsilon: number;
    private locationSeconds: number;
    private globalSeconds: number;
    private localSeconds: number; // Of the last local pass
    private localTriangles: number;

    /**
    @param firstElementId id of the first element the solver creates
    */
    public constructor(
        inConfiguration: DiscontinuityMeshingConfiguration,
        inMeshes: readonly PatchMesh[],
        geometries: GalerkinGeometryTable | null,
        clusterRoot: number,
        meshesByFace: readonly (PatchMesh | null)[],
        inVisibilityQuery: GalerkinVisibilityQuery,
        radiometry: GalerkinRadiometry,
        firstElementId: number,
    ) {
        this.configuration = inConfiguration;
        this.meshes = inMeshes;
        this.clusters = new ClusterHierarchy(geometries, clusterRoot, meshesByFace);
        this.clusterLinks = [];
        this.clusterRelinkResults = null;
        this.clusterGatherHeads = null;
        this.clusterGatherNext = null;
        this.clusterGatherTasks = null;
        this.clusterGatherTaskCount = 0;
        this.visibilityQuery = inVisibilityQuery;
        this.receiverRule = new TriangleCubatureRule(
            ParallelJacobiSolver.RECEIVER_CUBATURE_DEGREE,
            CubatureFamily.NON_PRODUCT,
        );
        this.sourceRule = new TriangleCubatureRule(
            ParallelJacobiSolver.SOURCE_CUBATURE_DEGREE,
            CubatureFamily.NON_PRODUCT,
        );
        this.numberOfThreads = inConfiguration.resolveNumberOfThreads();
        this.minimumArea = radiometry.getTotalArea() * inConfiguration.getMinimumElementArea();
        this.powerErrorThresholdNumerator =
            radiometry.getMaxSelfEmittedPower().maximumComponent() * inConfiguration.getLinkErrorThreshold();
        this.classifier = new VisibilityClassifier(
            inConfiguration.getDiscontinuities() ===
                DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES,
        );
        this.scratch = [];
        this.memoryGuard = new MemoryGuard(inConfiguration.resolveMemoryLimitBytes(MemoryGuard.physicalBytes()));
        this.sources = [];
        this.occluderIndex = null;
        this.currentLevel = 0;
        this.nextMesh = 0;
        this.nextClusterLink = 0;
        this.nextLocalNode = 0;
        this.localNodeStart = null;
        this.numberOfElements = [firstElementId];
        this.iterationNumber = 0;
        this.refinementRounds = 0;
        this.numberOfLinks = 0;
        this.epsilon = 0.0;
        this.locationSeconds = 0.0;
        this.globalSeconds = 0.0;
        this.localSeconds = 0.0;
        this.localTriangles = 0;
        for (let w = 0; w < this.numberOfThreads; w++) {
            this.scratch.push(new WorkerScratch(this.visibilityQuery));
        }
        this.pool = new WorkerPool(this.numberOfThreads);
    }

    private addPair(pair: ClusterPair, output: ClusterLink[]): void {
        const receiver = pair.getReceiver().getTriangle();
        const source = pair.getSource().getTriangle();
        if (receiver !== null && source !== null) {
            if (
                receiver.getMesh() === source.getMesh() ||
                !receiver.getMesh().getFace().facing(source.getMesh().getFace())
            ) {
                return;
            }
            const link = TriangleFormFactor.createLink(
                receiver,
                source,
                this.receiverRule,
                this.sourceRule,
                this.classifier,
                this.visibilityQuery,
                this.scratch[0]!,
                this.epsilon,
            );
            if (link !== null) {
                receiver.addLink(link);
            }
        } else {
            output.push(new ClusterLink(pair, this.visibilityQuery, this.scratch[0]!, this.epsilon));
        }
    }

    private initialClusterLinks(): void {
        const pairs: ClusterPair[] = [];
        ClusterPair.buildInitial(this.clusters.getRoot(), pairs);
        for (let i = 0; i < pairs.length; i++) {
            this.addPair(pairs[i]!, this.clusterLinks);
        }
    }

    private evaluateClusterLink(index: number, work: WorkerScratch): void {
        const link = this.clusterLinks[index]!;
        const decision = ClusterRefinement.decide(
            link.getPair(),
            link.getTransport(),
            this.minimumArea,
            this.powerErrorThresholdNumerator,
        );
        if (decision === ClusterRefinement.Decision.KEEP) {
            return;
        }
        work.countLinkToRefine();
        const endpoint =
            decision === ClusterRefinement.Decision.SPLIT_RECEIVER
                ? link.getPair().getReceiver()
                : link.getPair().getSource();
        const element = endpoint.getTriangle();
        if (element !== null && element.isLeaf()) {
            work.getSplitRequests().push(element);
        }
    }

    private addRelinkedPair(pair: ClusterPair, output: ClusterRelinkResult, work: WorkerScratch): void {
        const receiver = pair.getReceiver().getTriangle();
        const source = pair.getSource().getTriangle();
        if (receiver !== null && source !== null) {
            if (
                receiver.getMesh() === source.getMesh() ||
                !receiver.getMesh().getFace().facing(source.getMesh().getFace())
            ) {
                return;
            }
            const link = TriangleFormFactor.createLink(
                receiver,
                source,
                this.receiverRule,
                this.sourceRule,
                this.classifier,
                this.visibilityQuery,
                work,
                this.epsilon,
            );
            if (link !== null) {
                output.addTriangle(link);
            }
        } else {
            output.addCluster(new ClusterLink(pair, this.visibilityQuery, work, this.epsilon));
        }
    }

    private relinkClusterLink(index: number, work: WorkerScratch): void {
        const link = this.clusterLinks[index]!;
        const pair = link.getPair();
        const output = this.clusterRelinkResults![index]!;
        const decision = ClusterRefinement.decide(
            pair,
            link.getTransport(),
            this.minimumArea,
            this.powerErrorThresholdNumerator,
        );
        const endpoint = decision === ClusterRefinement.Decision.SPLIT_RECEIVER ? pair.getReceiver() : pair.getSource();
        if (decision === ClusterRefinement.Decision.KEEP || endpoint.getNumberOfChildren() === 0) {
            output.keep(link);
            return;
        }
        for (let j = 0; j < endpoint.getNumberOfChildren(); j++) {
            this.addRelinkedPair(
                decision === ClusterRefinement.Decision.SPLIT_RECEIVER
                    ? new ClusterPair(endpoint.getChild(j), pair.getSource())
                    : new ClusterPair(pair.getReceiver(), endpoint.getChild(j)),
                output,
                work,
            );
        }
    }

    private relinkClusterLinks(): void {
        const count = this.clusterLinks.length;
        const results: ClusterRelinkResult[] = [];
        for (let i = 0; i < count; i++) {
            results.push(new ClusterRelinkResult());
        }
        this.clusterRelinkResults = results;
        this.runPhase(Phase.RELINK);
        const next: ClusterLink[] = [];
        for (let i = 0; i < count; i++) {
            results[i]!.mergeInto(next);
        }
        this.clusterRelinkResults = null;
        this.clusterLinks = next;
    }

    private static clearClusterReceived(node: ClusterNode | null): void {
        if (node === null) {
            return;
        }
        node.setReceivedRadiance(new ColorRgb());
        for (let i = 0; i < node.getNumberOfChildren(); i++) {
            ParallelJacobiSolver.clearClusterReceived(node.getChild(i));
        }
    }

    private gatherClusterReceiver(index: number): void {
        const heads = this.clusterGatherHeads!;
        const next = this.clusterGatherNext!;
        for (let i = heads[index]!; i >= 0; i = next[i]!) {
            const link = this.clusterLinks[i]!;
            const source = link.getPair().getSource();
            const receiver = link.getPair().getReceiver();
            const sourceCluster = source.getCluster();
            const radiance = sourceCluster !== null ? sourceCluster.getRadiance() : source.getTriangle()!.getRadiance();
            const contribution = radiance.multiply(link.getTransport().getFormFactor());
            const node = receiver.getCluster();
            if (node !== null) {
                node.setReceivedRadiance(node.getReceivedRadiance().add(contribution));
            } else {
                const element = receiver.getTriangle()!;
                element.setReceivedRadiance(element.getReceivedRadiance().add(contribution));
                element.setClusterReceived(element.getClusterReceived().add(contribution));
            }
        }
    }

    private gatherClusterLinks(): void {
        ParallelJacobiSolver.clearClusterReceived(this.clusters.getRoot());
        const numberOfClusters = this.clusters.getNumberOfClusters();
        const keyCount = numberOfClusters + this.numberOfElements[0]!;
        const heads = new Int32Array(keyCount);
        const tails = new Int32Array(keyCount);
        const next = new Int32Array(this.clusterLinks.length);
        const tasks = new Int32Array(numberOfClusters);
        this.clusterGatherTaskCount = 0;
        for (let i = 0; i < keyCount; i++) {
            heads[i] = tails[i] = -1;
        }
        for (let i = 0; i < this.clusterLinks.length; i++) {
            const receiver = this.clusterLinks[i]!.getPair().getReceiver();
            const cluster = receiver.getCluster();
            const id = cluster !== null ? cluster.getId() : numberOfClusters + receiver.getTriangle()!.getId();
            next[i] = -1;
            if (tails[id]! < 0) {
                heads[id] = i;
            } else {
                next[tails[id]!] = i;
            }
            tails[id] = i;
        }
        for (let i = 0; i < numberOfClusters; i++) {
            if (heads[i]! >= 0) {
                tasks[this.clusterGatherTaskCount++] = i;
            }
        }
        this.clusterGatherHeads = heads;
        this.clusterGatherNext = next;
        this.clusterGatherTasks = tasks;
        this.runPhase(Phase.GATHER);
        this.clusterGatherHeads = this.clusterGatherNext = null;
        this.clusterGatherTasks = null;
        this.clusterGatherTaskCount = 0;
    }

    /**
    Runs one phase over every patch, on the workers, and waits for its end
    */
    private runPhase(phase: Phase): void {
        this.nextMesh = 0;
        this.nextClusterLink = 0;
        this.nextLocalNode = 0;
        const task = new PhaseTask((taskPhase, worker) => this.workOnPhase(taskPhase, worker), phase);
        this.pool.run(task);
        this.memoryGuard.checkNow();
        this.stopIfOutOfMemory();
    }

    /**
    A phase cut short by the memory guard leaves the solution inconsistent: the
    process ends, with the reason, before the machine runs out of memory
    */
    private stopIfOutOfMemory(): void {
        if (!this.memoryGuard.isTripped()) {
            return;
        }
        System.err.print(
            "Discontinuity meshing: resident memory " +
                (this.memoryGuard.getTrippedBytes() / ParallelJacobiSolver.BYTES_PER_GIB).toFixed(3) +
                " GiB over the limit of " +
                (this.memoryGuard.getLimitBytes() / ParallelJacobiSolver.BYTES_PER_GIB).toFixed(3) +
                " GiB (--discontinuity-meshing-memory-limit); the solve stops\n",
        );
        System.exit(ParallelJacobiSolver.OUT_OF_MEMORY_EXIT_STATUS);
    }

    /** The work of one worker in one phase (called by PhaseTask) */
    private workOnPhase(phase: Phase, worker: number): void {
        const workerScratch = this.scratch[worker]!;
        // Work is handed out in blocks of consecutive indices. Every item
        // writes only its own results, so the blocks do not change them
        if (phase === Phase.EVALUATE_CLUSTERS) {
            const count = this.clusterLinks.length;
            const block = ParallelJacobiSolver.CLUSTER_LINK_BLOCK;
            for (let first = this.takeClusterLinks(block); first < count; first = this.takeClusterLinks(block)) {
                const last = first + block < count ? first + block : count;
                if (this.memoryGuard.check()) {
                    return;
                }
                for (let i = first; i < last; i++) {
                    this.evaluateClusterLink(i, workerScratch);
                }
            }
            return;
        }
        if (phase === Phase.LOCAL_SHADE) {
            const count = this.localNodeStart![this.meshes.length]!;
            const block = ParallelJacobiSolver.LOCAL_NODE_BLOCK;
            for (let first = this.takeLocalNodes(block); first < count; first = this.takeLocalNodes(block)) {
                if (this.memoryGuard.check()) {
                    return;
                }
                this.shadeLocalNodes(first, first + block < count ? first + block : count, workerScratch);
            }
            return;
        }
        for (let i = this.nextMesh++; i < this.meshes.length; i = this.nextMesh++) {
            if (this.memoryGuard.check()) {
                return;
            }
            this.processMesh(phase, this.meshes[i]!, workerScratch);
        }
        if (phase === Phase.RELINK || phase === Phase.GATHER) {
            const count = phase === Phase.RELINK ? this.clusterLinks.length : this.clusterGatherTaskCount;
            const block =
                phase === Phase.RELINK
                    ? ParallelJacobiSolver.CLUSTER_LINK_BLOCK
                    : ParallelJacobiSolver.CLUSTER_GATHER_BLOCK;
            for (let first = this.takeClusterLinks(block); first < count; first = this.takeClusterLinks(block)) {
                const last = first + block < count ? first + block : count;
                if (this.memoryGuard.check()) {
                    return;
                }
                for (let i = first; i < last; i++) {
                    if (phase === Phase.RELINK) {
                        this.relinkClusterLink(i, workerScratch);
                    } else {
                        this.gatherClusterReceiver(this.clusterGatherTasks![i]!);
                    }
                }
            }
        }
    }

    /** C++ nextClusterLink.getAndAdd(block) */
    private takeClusterLinks(block: number): number {
        const first = this.nextClusterLink;
        this.nextClusterLink += block;
        return first;
    }

    /** C++ nextLocalNode.getAndAdd(block) */
    private takeLocalNodes(block: number): number {
        const first = this.nextLocalNode;
        this.nextLocalNode += block;
        return first;
    }

    private processMesh(phase: Phase, mesh: PatchMesh, workerScratch: WorkerScratch): void {
        switch (phase) {
            case Phase.EVALUATE_CLUSTERS:
            case Phase.LOCAL_SHADE:
                break; // Handled by workOnPhase
            case Phase.SOURCE_LEVELS:
                this.findDirectLight(mesh, workerScratch);
                break;
            case Phase.LOCATION:
                DiscontinuityLocator.locate(
                    mesh,
                    this.meshes,
                    this.sources,
                    this.occluderIndex!,
                    this.configuration.getDiscontinuities() ===
                        DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES,
                    workerScratch.getClipper(),
                );
                mesh.assignSegmentsToRoots();
                break;
            case Phase.EVALUATE:
                for (let i = 0; i < mesh.getNumberOfRoots(); i++) {
                    this.evaluateTree(mesh.getRoot(i), workerScratch);
                }
                break;
            case Phase.RELINK:
                for (let i = 0; i < mesh.getNumberOfRoots(); i++) {
                    this.relinkTree(mesh.getRoot(i), workerScratch);
                }
                break;
            case Phase.GATHER:
                for (let i = 0; i < mesh.getNumberOfRoots(); i++) {
                    this.gatherTree(mesh.getRoot(i));
                }
                break;
            case Phase.PUSH_PULL:
                for (let i = 0; i < mesh.getNumberOfRoots(); i++) {
                    ParallelJacobiSolver.pushPullTree(
                        mesh.getRoot(i),
                        this.clusters.getReceivedForFace(mesh.getFaceIndex()),
                        mesh,
                    );
                }
                break;
            case Phase.LOCAL_PASS:
                this.buildLocalMesh(mesh);
                break;
            case Phase.LOCAL_FINISH:
                mesh.getLocalMeshForUpdate()!.finish();
                break;
        }
    }

    /**
    Phase SOURCE_LEVELS: whether a reflecting patch that is not yet a source
    receives light directly from a patch of the previous level (some cubature
    node pair of their root elements is unoccluded)
    */
    private findDirectLight(mesh: PatchMesh, workerScratch: WorkerScratch): void {
        let lit = false;
        if (mesh.getSourceLevel() === 0 && mesh.getReflectance().maximumComponent() > 0.0) {
            for (let s = 0; s < this.meshes.length && !lit; s++) {
                const source = this.meshes[s]!;
                if (source.getSourceLevel() !== this.currentLevel - 1 || !mesh.getFace().facing(source.getFace())) {
                    continue;
                }
                for (let i = 0; i < mesh.getNumberOfRoots() && !lit; i++) {
                    for (let j = 0; j < source.getNumberOfRoots() && !lit; j++) {
                        // Before the location: always with shadow rays
                        const link = TriangleFormFactor.createLink(
                            mesh.getRoot(i),
                            source.getRoot(j),
                            this.receiverRule,
                            this.sourceRule,
                            new VisibilityClassifier(false),
                            this.visibilityQuery,
                            workerScratch,
                            this.epsilon,
                        );
                        lit = link !== null;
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
    private prepareDiscontinuities(): void {
        const mode = this.configuration.getDiscontinuities();
        if (mode === DiscontinuityMeshingConfiguration.DiscontinuityMode.NO_DISCONTINUITIES) {
            return;
        }
        if (mode === DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES) {
            for (let m = 0; m < this.meshes.length; m++) {
                if (this.meshes[m]!.getSelfEmittedRadiance().maximumComponent() > 0.0) {
                    this.meshes[m]!.setSourceLevel(1);
                }
            }
            for (
                this.currentLevel = 2;
                this.currentLevel <= this.configuration.getSourceLevels();
                this.currentLevel++
            ) {
                this.runPhase(Phase.SOURCE_LEVELS);
                for (let m = 0; m < this.meshes.length; m++) {
                    if (this.meshes[m]!.isDirectlyLit()) {
                        this.meshes[m]!.setSourceLevel(this.currentLevel);
                        this.meshes[m]!.setDirectlyLit(false);
                    }
                }
            }
            SourcePolygonBuilder.build(this.meshes, this.configuration.getSourceLevels(), this.sources);
        }
        // Only needed by the location
        this.occluderIndex = new OccluderIndex(this.meshes);
        this.runPhase(Phase.LOCATION);
        this.occluderIndex = null;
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
    private decide(link: TriangleLink): LinkDecision {
        const receiver = link.getReceiver();
        const source = link.getSource();
        // The extrema are taken at cubature samples. They do not guarantee a
        // mathematical bound on form-factor or visibility variation between samples.
        const error = receiver
            .getMesh()
            .getReflectance()
            .multiply(source.getRadiance())
            .multiply(link.getMaximumPointFormFactor() - link.getMinimumPointFormFactor())
            .absolute();
        const threshold = this.powerErrorThresholdNumerator / (Math.PI * receiver.getArea());
        if (error.maximumComponent() <= threshold) {
            return LinkDecision.KEEP;
        }
        if (
            link.getVisibility() === ShadowRegions.Visibility.PARTIAL &&
            receiver.getArea() > this.minimumArea &&
            receiver.hasRelevantSegments(source.getMesh().getSourcePolygonIndex())
        ) {
            return LinkDecision.SPLIT_RECEIVER;
        }
        if (receiver.getArea() > source.getArea()) {
            return receiver.getArea() > this.minimumArea ? LinkDecision.SPLIT_RECEIVER : LinkDecision.KEEP;
        }
        return source.getArea() > this.minimumArea ? LinkDecision.SPLIT_SOURCE : LinkDecision.KEEP;
    }

    /**
    Phase A over one tree: the elements that the links ask to split go to the
    worker's requests
    */
    private evaluateTree(element: TriangleElement, workerScratch: WorkerScratch): void {
        for (let i = 0; i < element.getNumberOfLinks(); i++) {
            const link = element.getLink(i);
            switch (this.decide(link)) {
                case LinkDecision.SPLIT_RECEIVER:
                    workerScratch.countLinkToRefine();
                    if (link.getReceiver().isLeaf()) {
                        workerScratch.getSplitRequests().push(link.getReceiver());
                    }
                    break;
                case LinkDecision.SPLIT_SOURCE:
                    workerScratch.countLinkToRefine();
                    if (link.getSource().isLeaf()) {
                        workerScratch.getSplitRequests().push(link.getSource());
                    }
                    break;
                default:
                    break;
            }
        }
        for (let i = 0; i < element.getNumberOfChildren(); i++) {
            this.evaluateTree(element.getChild(i), workerScratch);
        }
    }

    /**
    Phase B: marks the requested leaves, then splits them in tree order. Returns
    whether any link asked for a split (of a leaf, or of an element already
    split, whose children take the link in phase C)
    */
    private splitRequested(): boolean {
        let anyLink = false;
        let anyLeaf = false;
        for (let w = 0; w < this.scratch.length; w++) {
            const workerScratch = this.scratch[w]!;
            if (workerScratch.getLinksToRefine() > 0) {
                anyLink = true;
            }
            workerScratch.clearLinksToRefine();
            const requests = workerScratch.getSplitRequests();
            for (let i = 0; i < requests.length; i++) {
                requests[i]!.setSplitRequested(true);
                anyLeaf = true;
            }
            requests.length = 0;
        }
        if (anyLeaf) {
            for (let m = 0; m < this.meshes.length; m++) {
                for (let i = 0; i < this.meshes[m]!.getNumberOfRoots(); i++) {
                    this.splitTree(this.meshes[m]!.getRoot(i));
                }
            }
        }
        return anyLink;
    }

    private splitTree(element: TriangleElement): void {
        if (element.isLeaf()) {
            if (element.isSplitRequested()) {
                element.setSplitRequested(false);
                TriangleSplitter.split(
                    element,
                    this.numberOfElements,
                    this.minimumArea,
                    element.getMesh().getLengthTolerance(),
                );
            }
            return;
        }
        for (let i = 0; i < element.getNumberOfChildren(); i++) {
            this.splitTree(element.getChild(i));
        }
    }

    /**
    Phase C over one tree: the children first, so that the links an element
    hands down to its children wait for the next round. The decision of a link
    is the one of phase A (same inputs)
    */
    private relinkTree(element: TriangleElement, workerScratch: WorkerScratch): void {
        for (let i = 0; i < element.getNumberOfChildren(); i++) {
            this.relinkTree(element.getChild(i), workerScratch);
        }
        if (element.getNumberOfLinks() === 0) {
            return;
        }
        const links: TriangleLink[] = [];
        element.releaseLinks(links);
        for (let i = 0; i < links.length; i++) {
            const link = links[i]!;
            const decision = this.decide(link);
            const receiver = link.getReceiver();
            const source = link.getSource();
            if (decision === LinkDecision.SPLIT_RECEIVER && !receiver.isLeaf()) {
                for (let c = 0; c < receiver.getNumberOfChildren(); c++) {
                    const child = TriangleFormFactor.createLink(
                        receiver.getChild(c),
                        source,
                        this.receiverRule,
                        this.sourceRule,
                        this.classifier,
                        this.visibilityQuery,
                        workerScratch,
                        this.epsilon,
                    );
                    if (child !== null) {
                        receiver.getChild(c).addLink(child);
                    }
                }
            } else if (decision === LinkDecision.SPLIT_SOURCE && !source.isLeaf()) {
                for (let c = 0; c < source.getNumberOfChildren(); c++) {
                    const child = TriangleFormFactor.createLink(
                        receiver,
                        source.getChild(c),
                        this.receiverRule,
                        this.sourceRule,
                        this.classifier,
                        this.visibilityQuery,
                        workerScratch,
                        this.epsilon,
                    );
                    if (child !== null) {
                        element.addLink(child);
                    }
                }
            } else {
                element.addLink(link);
            }
        }
    }

    /**
    Received radiance of every element of the tree: the sum over its links, in
    list order, of the form factor times the source radiance of the previous
    iteration
    */
    private gatherTree(element: TriangleElement): void {
        let received = new ColorRgb(0.0, 0.0, 0.0);
        element.setClusterReceived(new ColorRgb());
        for (let i = 0; i < element.getNumberOfLinks(); i++) {
            const link = element.getLink(i);
            received = received.addScaled(link.getFormFactor(), link.getSource().getRadiance());
        }
        element.setReceivedRadiance(received);
        const clusterKey = this.clusters.getNumberOfClusters() + element.getId();
        if (this.clusterGatherHeads![clusterKey]! >= 0) {
            this.gatherClusterReceiver(clusterKey);
        }
        for (let i = 0; i < element.getNumberOfChildren(); i++) {
            this.gatherTree(element.getChild(i));
        }
    }

    /**
    Constant basis push-pull: the received radiance is pushed down to the
    leaves, where B = E + rho (received), and the area average is pulled up
    */
    private static pushPullTree(element: TriangleElement, receivedAbove: ColorRgb, mesh: PatchMesh): ColorRgb {
        const received = receivedAbove.add(element.getReceivedRadiance());
        let radiance: ColorRgb;
        if (element.isLeaf()) {
            radiance = mesh.getSelfEmittedRadiance().add(mesh.getReflectance().multiply(received));
        } else {
            let sum = new ColorRgb(0.0, 0.0, 0.0);
            for (let i = 0; i < element.getNumberOfChildren(); i++) {
                const child = element.getChild(i);
                sum = sum.addScaled(child.getArea(), ParallelJacobiSolver.pushPullTree(child, received, mesh));
            }
            radiance = sum.multiply(1.0 / element.getArea());
        }
        element.setRadiance(radiance);
        return radiance;
    }

    private static countLinks(element: TriangleElement): number {
        let count = element.getNumberOfLinks();
        for (let i = 0; i < element.getNumberOfChildren(); i++) {
            count += ParallelJacobiSolver.countLinks(element.getChild(i));
        }
        return count;
    }

    private buildLocalMesh(mesh: PatchMesh): void {
        let triangulator: PolygonTriangulator = new DelaunayTriangulator();
        if (this.configuration.getLocalPass() === DiscontinuityMeshingConfiguration.LocalPass.CONFORMING_LOCAL_PASS) {
            triangulator = new ConformingTriangulator();
        } else if (
            this.configuration.getLocalPass() === DiscontinuityMeshingConfiguration.LocalPass.REFINED_LOCAL_PASS
        ) {
            triangulator = new RefinedTriangulator();
        }
        mesh.setLocalMesh(new LocalMesh(mesh, triangulator));
    }

    /**
    Phase LOCAL_SHADE over the global node indices first to last - 1, which may
    span several patches. Each node value depends only on the solved hierarchy,
    so the blocks give the same values at any number of workers
    */
    private shadeLocalNodes(first: number, last: number, workerScratch: WorkerScratch): void {
        let method = LinkShader.Method.METHOD_D;
        if (this.configuration.getShading() === DiscontinuityMeshingConfiguration.Shading.SHADING_A) {
            method = LinkShader.Method.METHOD_A;
        } else if (this.configuration.getShading() === DiscontinuityMeshingConfiguration.Shading.SHADING_B) {
            method = LinkShader.Method.METHOD_B;
        }
        const recomputeVisibility =
            this.configuration.getDiscontinuities() ===
            DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES;
        const start = this.localNodeStart!;
        // The patch of the first node: the last start not after it
        let low = 0;
        let high = this.meshes.length - 1;
        while (low < high) {
            const middle = Math.trunc((low + high + 1) / 2);
            if (start[middle]! <= first) {
                low = middle;
            } else {
                high = middle - 1;
            }
        }
        for (let m = low; m < this.meshes.length && start[m]! < last; m++) {
            const from = first > start[m]! ? first : start[m]!;
            const to = last < start[m + 1]! ? last : start[m + 1]!;
            if (from < to) {
                this.meshes[m]!.getLocalMeshForUpdate()!.shadeNodes(
                    from - start[m]!,
                    to - start[m]!,
                    method,
                    recomputeVisibility,
                    this.visibilityQuery,
                    workerScratch,
                    this.epsilon,
                );
            }
        }
    }

    /** One Jacobi iteration; the first one links the root elements first */
    public iterate(inEpsilon: number): void {
        this.epsilon = inEpsilon;
        let start = System.nanoTime();
        if (this.iterationNumber === 0) {
            this.prepareDiscontinuities();
            this.clusters.markDiscontinuities();
            this.locationSeconds = (System.nanoTime() - start) * 1.0e-9;
            start = System.nanoTime();
            this.initialClusterLinks();
        }
        this.iterationNumber++;
        this.refinementRounds = 0;
        let refining = true;
        while (refining && this.refinementRounds < ParallelJacobiSolver.MAXIMUM_REFINEMENT_ROUNDS) {
            this.runPhase(Phase.EVALUATE);
            this.runPhase(Phase.EVALUATE_CLUSTERS);
            refining = this.splitRequested();
            if (refining) {
                this.relinkClusterLinks();
                this.refinementRounds++;
            }
        }
        this.gatherClusterLinks();
        this.clusters.pushReceived();
        this.runPhase(Phase.PUSH_PULL);
        this.clusters.updateRadiance();
        this.numberOfLinks = this.clusterLinks.length;
        for (let m = 0; m < this.meshes.length; m++) {
            for (let i = 0; i < this.meshes[m]!.getNumberOfRoots(); i++) {
                this.numberOfLinks += ParallelJacobiSolver.countLinks(this.meshes[m]!.getRoot(i));
            }
        }
        this.globalSeconds += (System.nanoTime() - start) * 1.0e-9;
    }

    /** The local mesh of every patch from the current solution, unless the local pass is disabled */
    public buildLocalPass(): void {
        if (this.configuration.getLocalPass() === DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS) {
            return;
        }
        const start = System.nanoTime();
        this.runPhase(Phase.LOCAL_PASS);
        const nodeStart: number[] = [0];
        for (let m = 0; m < this.meshes.length; m++) {
            nodeStart.push(nodeStart[m]! + this.meshes[m]!.getLocalMesh()!.getNumberOfNodes());
        }
        this.localNodeStart = nodeStart;
        this.runPhase(Phase.LOCAL_SHADE);
        this.localNodeStart = null;
        this.runPhase(Phase.LOCAL_FINISH);
        this.localSeconds = (System.nanoTime() - start) * 1.0e-9;
        this.localTriangles = 0;
        for (let m = 0; m < this.meshes.length; m++) {
            this.localTriangles += this.meshes[m]!.getLocalMesh()!.getNumberOfTriangles();
        }
    }

    public getLocationSeconds(): number {
        return this.locationSeconds;
    }

    public getGlobalSeconds(): number {
        return this.globalSeconds;
    }

    public getLocalSeconds(): number {
        return this.localSeconds;
    }

    public getLocalTriangles(): number {
        return this.localTriangles;
    }

    public getIterationNumber(): number {
        return this.iterationNumber;
    }

    public getNumberOfElements(): number {
        return this.numberOfElements[0]!;
    }

    public getNumberOfClusters(): number {
        return this.clusters.getNumberOfClusters();
    }

    public getNumberOfLinks(): number {
        return this.numberOfLinks;
    }

    public getNumberOfClusterLinks(): number {
        return this.clusterLinks.length;
    }

    public getRefinementRounds(): number {
        return this.refinementRounds;
    }

    public getShadowRays(): number {
        let rays = 0;
        for (let i = 0; i < this.scratch.length; i++) {
            rays += this.scratch[i]!.getShadowRays();
        }
        return rays;
    }

    public getSources(): readonly SourcePolygon[] {
        return this.sources;
    }
}
