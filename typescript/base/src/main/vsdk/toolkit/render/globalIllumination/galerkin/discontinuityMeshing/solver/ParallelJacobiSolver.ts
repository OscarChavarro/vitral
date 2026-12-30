import { System } from "../../../../../../../java/lang/System.js";
import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import { ConformingTriangulator } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.js";
import { DelaunayTriangulator } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.js";
import { RefinedTriangulator } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.js";
import type { PolygonTriangulator } from "../../../../../environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.js";
import { CubatureDegree } from "../../../../../mathCore/numericalAnalysis/cubatureRules/CubatureDegree.js";
import { CubatureFamily } from "../../../../../mathCore/numericalAnalysis/cubatureRules/CubatureFamily.js";
import { TriangleCubatureRule } from "../../../../../mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.js";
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

    /// BORROW: `inWorkOnPhaseRef`: kept in attribute `workOnPhase`; must outlive this object
    public constructor(inWorkOnPhaseRef: (phase: Phase, worker: number) => void, inPhase: Phase) {
        this.workOnPhase = inWorkOnPhaseRef;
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
    /// BORROW: list of the caller; it and its patch meshes must outlive this solver
    private readonly meshesRef: readonly PatchMesh[];
    private readonly clusters: ClusterHierarchy;
    private clusterLinks: ClusterLink[];
    /// OWN: part of this object until `ParallelJacobiSolver.relinkClusterLinks`
    private clusterRelinkResults: ClusterRelinkResult[] | null;
    /// OWN: part of this object until `ParallelJacobiSolver.gatherClusterLinks`
    private clusterGatherHeads: Int32Array | null;
    /// OWN: part of this object until `ParallelJacobiSolver.gatherClusterLinks`
    private clusterGatherNext: Int32Array | null;
    /// OWN: part of this object until `ParallelJacobiSolver.gatherClusterLinks`
    private clusterGatherTasks: Int32Array | null;
    private clusterGatherTaskCount: number;
    /// BORROW: visibility query of the caller; must outlive this solver
    private readonly visibilityQueryRef: GalerkinVisibilityQuery;
    private readonly receiverRule: TriangleCubatureRule;
    private readonly sourceRule: TriangleCubatureRule;
    private readonly numberOfThreads: number;
    private readonly minimumArea: number;
    private readonly powerErrorThresholdNumerator: number;
    private readonly classifier: VisibilityClassifier;
    /// OWN: elements are part of this object; released with it
    private readonly scratch: WorkerScratch[]; // One per worker
    /// OWN: part of this object; released with it
    private readonly pool: WorkerPool;
    private readonly memoryGuard: MemoryGuard;
    /// OWN: elements are part of this object; released with it
    private readonly sources: SourcePolygon[];
    /// OWN: part of this object until `ParallelJacobiSolver.prepareDiscontinuities`
    private occluderIndex: OccluderIndex | null; // During the location only
    private currentLevel: number; // Level whose sources the SOURCE_LEVELS phase looks for
    private nextMesh: number;
    private nextClusterLink: number;
    private nextLocalNode: number;
    /// OWN: part of this object until `ParallelJacobiSolver.buildLocalPass`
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
    /// BORROW: `inMeshesRef`: kept in attribute `meshesRef`
    /// BORROW: `inVisibilityQueryRef`: kept in attribute `visibilityQueryRef`
    /// BORROW: `geometriesRef`: kept by the cluster hierarchy made here; must outlive this object
    public constructor(
        inConfiguration: DiscontinuityMeshingConfiguration,
        inMeshesRef: readonly PatchMesh[],
        geometriesRef: GalerkinGeometryTable | null,
        clusterRoot: number,
        meshesByFace: readonly (PatchMesh | null)[],
        inVisibilityQueryRef: GalerkinVisibilityQuery,
        radiometry: GalerkinRadiometry,
        firstElementId: number,
    ) {
        this.configuration = inConfiguration;
        this.meshesRef = inMeshesRef;
        this.clusters = new ClusterHierarchy(geometriesRef, clusterRoot, meshesByFace);
        this.clusterLinks = [];
        this.clusterRelinkResults = null;
        this.clusterGatherHeads = null;
        this.clusterGatherNext = null;
        this.clusterGatherTasks = null;
        this.clusterGatherTaskCount = 0;
        this.visibilityQueryRef = inVisibilityQueryRef;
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
            this.scratch.push(new WorkerScratch(this.visibilityQueryRef));
        }
        this.pool = new WorkerPool(this.numberOfThreads);
    }

    /// BORROW: `outputRef`: valid during the call
    private addPair(pair: ClusterPair, outputRef: ClusterLink[]): void {
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this function
        const receiverRef = pair.getReceiver().getTriangle();
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this function
        const sourceRef = pair.getSource().getTriangle();
        if (receiverRef !== null && sourceRef !== null) {
            if (
                receiverRef.getMesh() === sourceRef.getMesh() ||
                !receiverRef.getMesh().getFace().facing(sourceRef.getMesh().getFace())
            ) {
                return;
            }
            /// OWN: handed to `TriangleElement.addLink`
            const link = TriangleFormFactor.createLink(
                receiverRef,
                sourceRef,
                this.receiverRule,
                this.sourceRule,
                this.classifier,
                this.visibilityQueryRef,
                this.scratch[0]!,
                this.epsilon,
            );
            if (link !== null) {
                receiverRef.addLink(link);
            }
        } else {
            outputRef.push(new ClusterLink(pair, this.visibilityQueryRef, this.scratch[0]!, this.epsilon));
        }
    }

    private initialClusterLinks(): void {
        const pairs: ClusterPair[] = [];
        ClusterPair.buildInitial(this.clusters.getRoot(), pairs);
        for (let i = 0; i < pairs.length; i++) {
            this.addPair(pairs[i]!, this.clusterLinks);
        }
    }

    /// BORROW: `workRef`: valid during the call
    private evaluateClusterLink(index: number, workRef: WorkerScratch): void {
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
        workRef.countLinkToRefine();
        const endpoint =
            decision === ClusterRefinement.Decision.SPLIT_RECEIVER
                ? link.getPair().getReceiver()
                : link.getPair().getSource();
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this function
        const elementRef = endpoint.getTriangle();
        if (elementRef !== null && elementRef.isLeaf()) {
            workRef.getSplitRequests().push(elementRef);
        }
    }

    /// BORROW: `outputRef`, `workRef`: valid during the call
    private addRelinkedPair(pair: ClusterPair, outputRef: ClusterRelinkResult, workRef: WorkerScratch): void {
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this function
        const receiverRef = pair.getReceiver().getTriangle();
        /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this function
        const sourceRef = pair.getSource().getTriangle();
        if (receiverRef !== null && sourceRef !== null) {
            if (
                receiverRef.getMesh() === sourceRef.getMesh() ||
                !receiverRef.getMesh().getFace().facing(sourceRef.getMesh().getFace())
            ) {
                return;
            }
            /// OWN: handed to `ClusterRelinkResult.addTriangle`
            const link = TriangleFormFactor.createLink(
                receiverRef,
                sourceRef,
                this.receiverRule,
                this.sourceRule,
                this.classifier,
                this.visibilityQueryRef,
                workRef,
                this.epsilon,
            );
            if (link !== null) {
                outputRef.addTriangle(link);
            }
        } else {
            outputRef.addCluster(new ClusterLink(pair, this.visibilityQueryRef, workRef, this.epsilon));
        }
    }

    /// BORROW: `workRef`: valid during the call
    private relinkClusterLink(index: number, workRef: WorkerScratch): void {
        const link = this.clusterLinks[index]!;
        const pair = link.getPair();
        /// BORROW: element of `clusterRelinkResults`; valid in this function
        const outputRef = this.clusterRelinkResults![index]!;
        const decision = ClusterRefinement.decide(
            pair,
            link.getTransport(),
            this.minimumArea,
            this.powerErrorThresholdNumerator,
        );
        const endpoint = decision === ClusterRefinement.Decision.SPLIT_RECEIVER ? pair.getReceiver() : pair.getSource();
        if (decision === ClusterRefinement.Decision.KEEP || endpoint.getNumberOfChildren() === 0) {
            outputRef.keep(link);
            return;
        }
        for (let j = 0; j < endpoint.getNumberOfChildren(); j++) {
            this.addRelinkedPair(
                decision === ClusterRefinement.Decision.SPLIT_RECEIVER
                    ? new ClusterPair(endpoint.getChild(j), pair.getSource())
                    : new ClusterPair(pair.getReceiver(), endpoint.getChild(j)),
                outputRef,
                workRef,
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

    /// BORROW: `nodeRef`: valid during the call
    private static clearClusterReceived(nodeRef: ClusterNode | null): void {
        if (nodeRef === null) {
            return;
        }
        nodeRef.setReceivedRadiance(new ColorRgb());
        for (let i = 0; i < nodeRef.getNumberOfChildren(); i++) {
            ParallelJacobiSolver.clearClusterReceived(nodeRef.getChild(i));
        }
    }

    private gatherClusterReceiver(index: number): void {
        const heads = this.clusterGatherHeads!;
        const next = this.clusterGatherNext!;
        for (let i = heads[index]!; i >= 0; i = next[i]!) {
            const link = this.clusterLinks[i]!;
            const source = link.getPair().getSource();
            const receiver = link.getPair().getReceiver();
            /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
            const sourceClusterRef = source.getCluster();
            const radiance =
                sourceClusterRef !== null ? sourceClusterRef.getRadiance() : source.getTriangle()!.getRadiance();
            const contribution = radiance.multiply(link.getTransport().getFormFactor());
            /// BORROW: result of `ClusterEndpoint.getCluster`; valid in this function
            const nodeRef = receiver.getCluster();
            if (nodeRef !== null) {
                nodeRef.setReceivedRadiance(nodeRef.getReceivedRadiance().add(contribution));
            } else {
                /// BORROW: result of `ClusterEndpoint.getTriangle`; valid in this function
                const elementRef = receiver.getTriangle()!;
                elementRef.setReceivedRadiance(elementRef.getReceivedRadiance().add(contribution));
                elementRef.setClusterReceived(elementRef.getClusterReceived().add(contribution));
            }
        }
    }

    private gatherClusterLinks(): void {
        ParallelJacobiSolver.clearClusterReceived(this.clusters.getRoot());
        const numberOfClusters = this.clusters.getNumberOfClusters();
        const keyCount = numberOfClusters + this.numberOfElements[0]!;
        const heads = new Int32Array(keyCount);
        /// OWN: released at the end of this function
        const tails = new Int32Array(keyCount);
        const next = new Int32Array(this.clusterLinks.length);
        const tasks = new Int32Array(numberOfClusters);
        this.clusterGatherTaskCount = 0;
        for (let i = 0; i < keyCount; i++) {
            heads[i] = tails[i] = -1;
        }
        for (let i = 0; i < this.clusterLinks.length; i++) {
            const receiver = this.clusterLinks[i]!.getPair().getReceiver();
            /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
            const clusterRef = receiver.getCluster();
            const id = clusterRef !== null ? clusterRef.getId() : numberOfClusters + receiver.getTriangle()!.getId();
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
        /// BORROW: element of `scratch`; valid in this function
        const workerScratchRef = this.scratch[worker]!;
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
                    this.evaluateClusterLink(i, workerScratchRef);
                }
            }
            return;
        }
        if (phase === Phase.LOCAL_SHADE) {
            const count = this.localNodeStart![this.meshesRef.length]!;
            const block = ParallelJacobiSolver.LOCAL_NODE_BLOCK;
            for (let first = this.takeLocalNodes(block); first < count; first = this.takeLocalNodes(block)) {
                if (this.memoryGuard.check()) {
                    return;
                }
                this.shadeLocalNodes(first, first + block < count ? first + block : count, workerScratchRef);
            }
            return;
        }
        for (let i = this.nextMesh++; i < this.meshesRef.length; i = this.nextMesh++) {
            if (this.memoryGuard.check()) {
                return;
            }
            this.processMesh(phase, this.meshesRef[i]!, workerScratchRef);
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
                        this.relinkClusterLink(i, workerScratchRef);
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

    /// BORROW: `meshRef`: kept in attribute `meshRef`
    /// BORROW: `workerScratchRef`: valid during the call
    private processMesh(phase: Phase, meshRef: PatchMesh, workerScratchRef: WorkerScratch): void {
        switch (phase) {
            case Phase.EVALUATE_CLUSTERS:
            case Phase.LOCAL_SHADE:
                break; // Handled by workOnPhase
            case Phase.SOURCE_LEVELS:
                this.findDirectLight(meshRef, workerScratchRef);
                break;
            case Phase.LOCATION:
                DiscontinuityLocator.locate(
                    meshRef,
                    this.meshesRef,
                    this.sources,
                    this.occluderIndex!,
                    this.configuration.getDiscontinuities() ===
                        DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES,
                    workerScratchRef.getClipper(),
                );
                meshRef.assignSegmentsToRoots();
                break;
            case Phase.EVALUATE:
                for (let i = 0; i < meshRef.getNumberOfRoots(); i++) {
                    this.evaluateTree(meshRef.getRoot(i), workerScratchRef);
                }
                break;
            case Phase.RELINK:
                for (let i = 0; i < meshRef.getNumberOfRoots(); i++) {
                    this.relinkTree(meshRef.getRoot(i), workerScratchRef);
                }
                break;
            case Phase.GATHER:
                for (let i = 0; i < meshRef.getNumberOfRoots(); i++) {
                    this.gatherTree(meshRef.getRoot(i));
                }
                break;
            case Phase.PUSH_PULL:
                for (let i = 0; i < meshRef.getNumberOfRoots(); i++) {
                    ParallelJacobiSolver.pushPullTree(
                        meshRef.getRoot(i),
                        this.clusters.getReceivedForFace(meshRef.getFaceIndex()),
                        meshRef,
                    );
                }
                break;
            case Phase.LOCAL_PASS:
                this.buildLocalMesh(meshRef);
                break;
            case Phase.LOCAL_FINISH:
                meshRef.getLocalMeshForUpdate()!.finish();
                break;
        }
    }

    /**
    Phase SOURCE_LEVELS: whether a reflecting patch that is not yet a source
    receives light directly from a patch of the previous level (some cubature
    node pair of their root elements is unoccluded)
    */
    /// BORROW: `meshRef`, `workerScratchRef`: valid during the call
    private findDirectLight(meshRef: PatchMesh, workerScratchRef: WorkerScratch): void {
        let lit = false;
        if (meshRef.getSourceLevel() === 0 && meshRef.getReflectance().maximumComponent() > 0.0) {
            for (let s = 0; s < this.meshesRef.length && !lit; s++) {
                /// BORROW: element of `meshesRef`; valid in this function
                const sourceRef = this.meshesRef[s]!;
                if (
                    sourceRef.getSourceLevel() !== this.currentLevel - 1 ||
                    !meshRef.getFace().facing(sourceRef.getFace())
                ) {
                    continue;
                }
                for (let i = 0; i < meshRef.getNumberOfRoots() && !lit; i++) {
                    for (let j = 0; j < sourceRef.getNumberOfRoots() && !lit; j++) {
                        // Before the location: always with shadow rays
                        /// OWN: released at the end of this function
                        const link = TriangleFormFactor.createLink(
                            meshRef.getRoot(i),
                            sourceRef.getRoot(j),
                            this.receiverRule,
                            this.sourceRule,
                            new VisibilityClassifier(false),
                            this.visibilityQueryRef,
                            workerScratchRef,
                            this.epsilon,
                        );
                        lit = link !== null;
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
    private prepareDiscontinuities(): void {
        const mode = this.configuration.getDiscontinuities();
        if (mode === DiscontinuityMeshingConfiguration.DiscontinuityMode.NO_DISCONTINUITIES) {
            return;
        }
        if (mode === DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES) {
            for (let m = 0; m < this.meshesRef.length; m++) {
                if (this.meshesRef[m]!.getSelfEmittedRadiance().maximumComponent() > 0.0) {
                    this.meshesRef[m]!.setSourceLevel(1);
                }
            }
            for (
                this.currentLevel = 2;
                this.currentLevel <= this.configuration.getSourceLevels();
                this.currentLevel++
            ) {
                this.runPhase(Phase.SOURCE_LEVELS);
                for (let m = 0; m < this.meshesRef.length; m++) {
                    if (this.meshesRef[m]!.isDirectlyLit()) {
                        this.meshesRef[m]!.setSourceLevel(this.currentLevel);
                        this.meshesRef[m]!.setDirectlyLit(false);
                    }
                }
            }
            SourcePolygonBuilder.build(this.meshesRef, this.configuration.getSourceLevels(), this.sources);
        }
        // Only needed by the location
        this.occluderIndex = new OccluderIndex(this.meshesRef);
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
    /// BORROW: `linkRef`: valid during the call
    private decide(linkRef: TriangleLink): LinkDecision {
        /// BORROW: result of `TriangleLink.getReceiver`; valid in this function
        const receiverRef = linkRef.getReceiver();
        /// BORROW: result of `TriangleLink.getSource`; valid in this function
        const sourceRef = linkRef.getSource();
        // The extrema are taken at cubature samples. They do not guarantee a
        // mathematical bound on form-factor or visibility variation between samples.
        const error = receiverRef
            .getMesh()
            .getReflectance()
            .multiply(sourceRef.getRadiance())
            .multiply(linkRef.getMaximumPointFormFactor() - linkRef.getMinimumPointFormFactor())
            .absolute();
        const threshold = this.powerErrorThresholdNumerator / (Math.PI * receiverRef.getArea());
        if (error.maximumComponent() <= threshold) {
            return LinkDecision.KEEP;
        }
        if (
            linkRef.getVisibility() === ShadowRegions.Visibility.PARTIAL &&
            receiverRef.getArea() > this.minimumArea &&
            receiverRef.hasRelevantSegments(sourceRef.getMesh().getSourcePolygonIndex())
        ) {
            return LinkDecision.SPLIT_RECEIVER;
        }
        if (receiverRef.getArea() > sourceRef.getArea()) {
            return receiverRef.getArea() > this.minimumArea ? LinkDecision.SPLIT_RECEIVER : LinkDecision.KEEP;
        }
        return sourceRef.getArea() > this.minimumArea ? LinkDecision.SPLIT_SOURCE : LinkDecision.KEEP;
    }

    /**
    Phase A over one tree: the elements that the links ask to split go to the
    worker's requests
    */
    /// BORROW: `elementRef`, `workerScratchRef`: valid during the call
    private evaluateTree(elementRef: TriangleElement, workerScratchRef: WorkerScratch): void {
        for (let i = 0; i < elementRef.getNumberOfLinks(); i++) {
            /// BORROW: result of `TriangleElement.getLink`; valid in this function
            const linkRef = elementRef.getLink(i);
            switch (this.decide(linkRef)) {
                case LinkDecision.SPLIT_RECEIVER:
                    workerScratchRef.countLinkToRefine();
                    if (linkRef.getReceiver().isLeaf()) {
                        workerScratchRef.getSplitRequests().push(linkRef.getReceiver());
                    }
                    break;
                case LinkDecision.SPLIT_SOURCE:
                    workerScratchRef.countLinkToRefine();
                    if (linkRef.getSource().isLeaf()) {
                        workerScratchRef.getSplitRequests().push(linkRef.getSource());
                    }
                    break;
                default:
                    break;
            }
        }
        for (let i = 0; i < elementRef.getNumberOfChildren(); i++) {
            this.evaluateTree(elementRef.getChild(i), workerScratchRef);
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
            /// BORROW: element of `scratch`; valid in this function
            const workerScratchRef = this.scratch[w]!;
            if (workerScratchRef.getLinksToRefine() > 0) {
                anyLink = true;
            }
            workerScratchRef.clearLinksToRefine();
            /// BORROW: result of `WorkerScratch.getSplitRequests`; valid in this function
            const requestsRef = workerScratchRef.getSplitRequests();
            for (let i = 0; i < requestsRef.length; i++) {
                requestsRef[i]!.setSplitRequested(true);
                anyLeaf = true;
            }
            requestsRef.length = 0;
        }
        if (anyLeaf) {
            for (let m = 0; m < this.meshesRef.length; m++) {
                for (let i = 0; i < this.meshesRef[m]!.getNumberOfRoots(); i++) {
                    this.splitTree(this.meshesRef[m]!.getRoot(i));
                }
            }
        }
        return anyLink;
    }

    /// ARENA: `elementRef`: element of the tree of its `PatchMesh`; released with the patch mesh
    private splitTree(elementRef: TriangleElement): void {
        if (elementRef.isLeaf()) {
            if (elementRef.isSplitRequested()) {
                elementRef.setSplitRequested(false);
                TriangleSplitter.split(
                    elementRef,
                    this.numberOfElements,
                    this.minimumArea,
                    elementRef.getMesh().getLengthTolerance(),
                );
            }
            return;
        }
        for (let i = 0; i < elementRef.getNumberOfChildren(); i++) {
            this.splitTree(elementRef.getChild(i));
        }
    }

    /**
    Phase C over one tree: the children first, so that the links an element
    hands down to its children wait for the next round. The decision of a link
    is the one of phase A (same inputs)
    */
    /// BORROW: `elementRef`, `workerScratchRef`: valid during the call
    private relinkTree(elementRef: TriangleElement, workerScratchRef: WorkerScratch): void {
        for (let i = 0; i < elementRef.getNumberOfChildren(); i++) {
            this.relinkTree(elementRef.getChild(i), workerScratchRef);
        }
        if (elementRef.getNumberOfLinks() === 0) {
            return;
        }
        const links: TriangleLink[] = [];
        elementRef.releaseLinks(links);
        for (let i = 0; i < links.length; i++) {
            /// OWN: taken from the element by `releaseLinks`; released here when it is split, else given back with
            /// `addLink`
            const link = links[i]!;
            const decision = this.decide(link);
            /// BORROW: result of `TriangleLink.getReceiver`; valid in this function
            const receiverRef = link.getReceiver();
            /// BORROW: result of `TriangleLink.getSource`; valid in this function
            const sourceRef = link.getSource();
            if (decision === LinkDecision.SPLIT_RECEIVER && !receiverRef.isLeaf()) {
                for (let c = 0; c < receiverRef.getNumberOfChildren(); c++) {
                    /// OWN: handed to `TriangleElement.addLink`
                    const child = TriangleFormFactor.createLink(
                        receiverRef.getChild(c),
                        sourceRef,
                        this.receiverRule,
                        this.sourceRule,
                        this.classifier,
                        this.visibilityQueryRef,
                        workerScratchRef,
                        this.epsilon,
                    );
                    if (child !== null) {
                        receiverRef.getChild(c).addLink(child);
                    }
                }
            } else if (decision === LinkDecision.SPLIT_SOURCE && !sourceRef.isLeaf()) {
                for (let c = 0; c < sourceRef.getNumberOfChildren(); c++) {
                    /// OWN: handed to `TriangleElement.addLink`
                    const child = TriangleFormFactor.createLink(
                        receiverRef,
                        sourceRef.getChild(c),
                        this.receiverRule,
                        this.sourceRule,
                        this.classifier,
                        this.visibilityQueryRef,
                        workerScratchRef,
                        this.epsilon,
                    );
                    if (child !== null) {
                        elementRef.addLink(child);
                    }
                }
            } else {
                elementRef.addLink(link);
            }
        }
    }

    /**
    Received radiance of every element of the tree: the sum over its links, in
    list order, of the form factor times the source radiance of the previous
    iteration
    */
    /// BORROW: `elementRef`: valid during the call
    private gatherTree(elementRef: TriangleElement): void {
        let received = new ColorRgb(0.0, 0.0, 0.0);
        elementRef.setClusterReceived(new ColorRgb());
        for (let i = 0; i < elementRef.getNumberOfLinks(); i++) {
            /// BORROW: result of `TriangleElement.getLink`; valid in this function
            const linkRef = elementRef.getLink(i);
            received = received.addScaled(linkRef.getFormFactor(), linkRef.getSource().getRadiance());
        }
        elementRef.setReceivedRadiance(received);
        const clusterKey = this.clusters.getNumberOfClusters() + elementRef.getId();
        if (this.clusterGatherHeads![clusterKey]! >= 0) {
            this.gatherClusterReceiver(clusterKey);
        }
        for (let i = 0; i < elementRef.getNumberOfChildren(); i++) {
            this.gatherTree(elementRef.getChild(i));
        }
    }

    /**
    Constant basis push-pull: the received radiance is pushed down to the
    leaves, where B = E + rho (received), and the area average is pulled up
    */
    /// BORROW: `elementRef`, `meshRef`: valid during the call
    private static pushPullTree(elementRef: TriangleElement, receivedAbove: ColorRgb, meshRef: PatchMesh): ColorRgb {
        const received = receivedAbove.add(elementRef.getReceivedRadiance());
        let radiance: ColorRgb;
        if (elementRef.isLeaf()) {
            radiance = meshRef.getSelfEmittedRadiance().add(meshRef.getReflectance().multiply(received));
        } else {
            let sum = new ColorRgb(0.0, 0.0, 0.0);
            for (let i = 0; i < elementRef.getNumberOfChildren(); i++) {
                /// BORROW: result of `TriangleElement.getChild`; valid in this function
                const childRef = elementRef.getChild(i);
                sum = sum.addScaled(childRef.getArea(), ParallelJacobiSolver.pushPullTree(childRef, received, meshRef));
            }
            radiance = sum.multiply(1.0 / elementRef.getArea());
        }
        elementRef.setRadiance(radiance);
        return radiance;
    }

    /// BORROW: `elementRef`: valid during the call
    private static countLinks(elementRef: TriangleElement): number {
        let count = elementRef.getNumberOfLinks();
        for (let i = 0; i < elementRef.getNumberOfChildren(); i++) {
            count += ParallelJacobiSolver.countLinks(elementRef.getChild(i));
        }
        return count;
    }

    /// BORROW: `meshRef`: kept in attribute `meshRef`
    private buildLocalMesh(meshRef: PatchMesh): void {
        let triangulator: PolygonTriangulator = new DelaunayTriangulator();
        if (this.configuration.getLocalPass() === DiscontinuityMeshingConfiguration.LocalPass.CONFORMING_LOCAL_PASS) {
            triangulator = new ConformingTriangulator();
        } else if (
            this.configuration.getLocalPass() === DiscontinuityMeshingConfiguration.LocalPass.REFINED_LOCAL_PASS
        ) {
            triangulator = new RefinedTriangulator();
        }
        meshRef.setLocalMesh(new LocalMesh(meshRef, triangulator));
    }

    /**
    Phase LOCAL_SHADE over the global node indices first to last - 1, which may
    span several patches. Each node value depends only on the solved hierarchy,
    so the blocks give the same values at any number of workers
    */
    /// BORROW: `workerScratchRef`: valid during the call
    private shadeLocalNodes(first: number, last: number, workerScratchRef: WorkerScratch): void {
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
        let high = this.meshesRef.length - 1;
        while (low < high) {
            const middle = Math.trunc((low + high + 1) / 2);
            if (start[middle]! <= first) {
                low = middle;
            } else {
                high = middle - 1;
            }
        }
        for (let m = low; m < this.meshesRef.length && start[m]! < last; m++) {
            const from = first > start[m]! ? first : start[m]!;
            const to = last < start[m + 1]! ? last : start[m + 1]!;
            if (from < to) {
                this.meshesRef[m]!.getLocalMeshForUpdate()!.shadeNodes(
                    from - start[m]!,
                    to - start[m]!,
                    method,
                    recomputeVisibility,
                    this.visibilityQueryRef,
                    workerScratchRef,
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
        for (let m = 0; m < this.meshesRef.length; m++) {
            for (let i = 0; i < this.meshesRef[m]!.getNumberOfRoots(); i++) {
                this.numberOfLinks += ParallelJacobiSolver.countLinks(this.meshesRef[m]!.getRoot(i));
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
        for (let m = 0; m < this.meshesRef.length; m++) {
            nodeStart.push(nodeStart[m]! + this.meshesRef[m]!.getLocalMesh()!.getNumberOfNodes());
        }
        this.localNodeStart = nodeStart;
        this.runPhase(Phase.LOCAL_SHADE);
        this.localNodeStart = null;
        this.runPhase(Phase.LOCAL_FINISH);
        this.localSeconds = (System.nanoTime() - start) * 1.0e-9;
        this.localTriangles = 0;
        for (let m = 0; m < this.meshesRef.length; m++) {
            this.localTriangles += this.meshesRef[m]!.getLocalMesh()!.getNumberOfTriangles();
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
