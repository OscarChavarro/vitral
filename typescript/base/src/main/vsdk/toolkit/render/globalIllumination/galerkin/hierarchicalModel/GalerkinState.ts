import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { RenderRayStatistics } from "../../../../mathCore/statistics/RenderRayStatistics.js";
import { BoxCubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/BoxCubatureRule.js";
import { CubatureDegree } from "../../../../mathCore/numericalAnalysis/cubatureRules/CubatureDegree.js";
import { CubatureFamily } from "../../../../mathCore/numericalAnalysis/cubatureRules/CubatureFamily.js";
import type { CubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";
import { QuadrilateralCubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.js";
import { TriangleCubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.js";
import type { ArrayAllocator } from "../../../../common/memoryManagement/ArrayAllocator.js";
import { HeapArrayAllocator } from "../../../../common/memoryManagement/HeapArrayAllocator.js";
import { GalerkinBasisType } from "../configuration/GalerkinBasisType.js";
import { GalerkinClusteringStrategy } from "../configuration/GalerkinClusteringStrategy.js";
import { GalerkinErrorNorm } from "../configuration/GalerkinErrorNorm.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import type { GalerkinCandidateList } from "../shaftCulling/GalerkinCandidateList.js";
import { GalerkinShaftCullMode } from "../shaftCulling/GalerkinShaftCullMode.js";
import type { GalerkinVisibilityQuery } from "../shaftCulling/GalerkinVisibilityQuery.js";
import type { GalerkinVisibilityWorkspace } from "../shaftCulling/GalerkinVisibilityWorkspace.js";
import { ShaftCullStrategy } from "../shaftCulling/ShaftCullStrategy.js";
import type { GalerkinDirectPotentials } from "./GalerkinDirectPotentials.js";
import type { GalerkinElement } from "./GalerkinElement.js";
import { GalerkinElementTable } from "./GalerkinElementTable.js";
import type { GalerkinFaceTable } from "./GalerkinFaceTable.js";
import type { GalerkinGeometryTable } from "./GalerkinGeometryTable.js";
import { GalerkinLinkListTable } from "./GalerkinLinkListTable.js";
import { GalerkinLinkTable } from "./GalerkinLinkTable.js";
import { GalerkinRadiometry } from "./GalerkinRadiometry.js";
import { FormFactorWorkspace } from "./FormFactorWorkspace.js";
import type { ScratchVisibilityWorkspace } from "./ScratchVisibilityWorkspace.js";

export class GalerkinState {
    private iterationNumber: number;
    private hierarchical: boolean;
    private importanceDriven: number;
    private clustered: number;
    private galerkinIterationMethod: GalerkinIterationMethod;
    private numberOfThreads: number; // Threads of PARALLEL_JACOBI; 0 for one per online processor
    private lazyLinking: number;
    private exactVisibility: number;
    private multiResolutionVisibility: number;
    private useConstantRadiance: number;
    private useAmbientRadiance: number;
    private constantRadiance: ColorRgbMutable;
    private ambientRadiance: ColorRgbMutable;
    private shaftCullMode: GalerkinShaftCullMode;

    /// OWN: root of the cluster tree; released with this object or by `GalerkinSolver.destroyClusters`
    private topCluster: GalerkinElement | null;

    private errorNorm: GalerkinErrorNorm;
    private relMinElemArea: number;
    private relLinkErrorThreshold: number;

    // Cached once per refineInteractions() call so hierarchic refinement does not
    // repeat the same radiometry lookups and error-threshold arithmetic for every interaction
    private refinementMinimumArea: number;
    private refinementRadianceErrorThreshold: number;
    private refinementPowerErrorThresholdNumerator: number;
    private refinementMaxDirectPotential: number;

    private basisType: GalerkinBasisType;
    private clusteringStrategy: GalerkinClusteringStrategy;

    // Scratch offscreen renderer of the serial solver for the Z-visibility
    // clustering strategy (parallel Jacobi workers have their own)
    /// OWN: made by `ScratchVisibilityStrategy.scratchInit`; released with this object or by `scratchTerminate`
    private scratchVisibilityWorkspace: ScratchVisibilityWorkspace | null;
    private scratchFrameBufferSize: number;

    private lastClock: number; // System.nanoTime of the start of the step
    private cpuSeconds: number;

    private shaftCullStrategy: ShaftCullStrategy;

    // The faces of the scene, the input of the solve (not owned)
    /// BORROW: table of the host; must outlive the solve
    private facesRef: GalerkinFaceTable | null = null;
    // The geometry hierarchies over the faces, the input of the solve (not owned)
    /// BORROW: table of the host; must outlive the solve
    private geometriesRef: GalerkinGeometryTable | null = null;
    // The occluder candidates of a visibility test against the whole scene:
    // the top-level nodes of the cluster hierarchy and of the scene hierarchy
    // (not owned)
    /// BORROW: candidate list of the `GalerkinSolver` that owns this state
    private clusterWorldRef: GalerkinCandidateList | null = null;
    /// BORROW: candidate list of the `GalerkinSolver` that owns this state
    private sceneWorldRef: GalerkinCandidateList | null = null;
    // The host's visibility query, and the workspace of the serial solver
    // with it (not owned)
    /// BORROW: visibility query of the host; must outlive the solve
    private visibilityRef: GalerkinVisibilityQuery | null = null;
    /// BORROW: owned by the `GalerkinSolver`; held until `GalerkinSolver.deleteVisibilityWorkspace`
    private visibilityWorkspaceRef: GalerkinVisibilityWorkspace | null = null;
    // The top-level (surface) element of each face, by face index (null for a
    // face without element), grown by setTopLevelElement. TypeScript: its
    // length is C++'s numberOfTopLevelElements
    /// OWN: elements released with this object or by `GalerkinSolver.destroyTopLevelElement`
    private topLevelElements: Array<GalerkinElement | null> = [];
    // The cluster element of each node of the cluster hierarchy, by node index
    // (null for the nodes of the scene hierarchy)
    /// ARENA: cluster of the tree of the top cluster; held until `ClusterCreationStrategy.destroyClusterHierarchy`
    private readonly clusterElements: Array<GalerkinElement | null> = [];
    // The radiometric summary of the faces, an input of the solve
    private radiometry: GalerkinRadiometry = new GalerkinRadiometry();
    // The direct potentials of the faces, an input of the solve (not owned)
    /// BORROW: table of the host, or `noDirectPotentials` of the solver
    private directPotentialsRef: GalerkinDirectPotentials | null = null;
    // The output of the solve: set by an iteration that changed the radiance
    // of the faces, cleared by the host once it has read the new radiance
    private radianceChanged = false;
    // Shadow rays of the solve; declared before the workspace that counts into it
    private readonly shadowStatistics = new RenderRayStatistics();

    // Form factor scratch owned by the solver
    /// OWN: part of this object; released with it
    private readonly formFactorWorkspace = new FormFactorWorkspace(this.shadowStatistics);

    private static readonly MINIMUM_TOP_LEVEL_CAPACITY = 64;
    private static readonly DEFAULT_GAL_HIERARCHICAL = true;
    private static readonly DEFAULT_GAL_ITERATION_METHOD = GalerkinIterationMethod.JACOBI;
    private static readonly DEFAULT_GAL_REL_MIN_ELEM_AREA = 1e-6;
    private static readonly DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD = 1e-5;
    private static readonly DEFAULT_GAL_IMPORTANCE_DRIVEN = false;
    private static readonly DEFAULT_GAL_CLUSTERED = true;
    private static readonly DEFAULT_GAL_LAZY_LINKING = true;
    private static readonly DEFAULT_GAL_AMBIENT_RADIANCE = false;
    private static readonly DEFAULT_GAL_RCV_CUBATURE_DEGREE = CubatureDegree.DEGREE_5;
    private static readonly DEFAULT_GAL_RCV_CUBATURE_FAMILY = CubatureFamily.NON_PRODUCT;
    private static readonly DEFAULT_GAL_SRC_CUBATURE_DEGREE = CubatureDegree.DEGREE_4;
    private static readonly DEFAULT_GAL_SRC_CUBATURE_FAMILY = CubatureFamily.NON_PRODUCT;
    private static readonly DEFAULT_GAL_CLUSTERING_STRATEGY = GalerkinClusteringStrategy.ISOTROPIC;
    private static readonly DEFAULT_GAL_SHAFT_CULL_MODE = GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING;
    private static readonly DEFAULT_GAL_ERROR_NORM = GalerkinErrorNorm.POWER_ERROR;
    private static readonly DEFAULT_GAL_BASIS_TYPE = GalerkinBasisType.GALERKIN_LINEAR;
    private static readonly DEFAULT_GAL_CONSTANT_RADIANCE = false;
    private static readonly DEFAULT_GAL_EXACT_VISIBILITY = true;
    private static readonly DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY = false;
    private static readonly DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS = 200;
    private static readonly DEFAULT_GAL_SHAFT_CULL_STRATEGY = ShaftCullStrategy.OVERLAP_OPEN;
    private static readonly DEFAULT_GAL_ITERATION_NOT_INITIALIZED = -1;

    // Cubature rules for computing form factors: receiver and source rules
    // per patch shape, and the rule over the bounding box of a cluster
    private readonly receiverTriangleCubatureRule: TriangleCubatureRule;
    private readonly receiverQuadCubatureRule: QuadrilateralCubatureRule;
    private readonly sourceTriangleCubatureRule: TriangleCubatureRule;
    private readonly sourceQuadCubatureRule: QuadrilateralCubatureRule;
    private readonly clusterRule: BoxCubatureRule;

    /// OWN: part of this object until `GalerkinState.prepareElements`
    private elements: GalerkinElementTable | null = null;
    /// OWN: part of this object until `GalerkinState.prepareElements` or `GalerkinState.prepareLinks`
    private links: GalerkinLinkTable | null = null;
    /// OWN: part of this object until `GalerkinState.prepareElements`
    private linkLists: GalerkinLinkListTable | null = null;
    // Where the tables are allocated: null for the heap (HeapArrayAllocator);
    // a SharedArrayAllocator for parallel Jacobi (RefinementWorkers)
    /// BORROW: allocator of the caller, null for ordinary arrays; must outlive this state
    private arrayAllocatorRef: ArrayAllocator | null = null;

    /**
    Sets where the tables of the solve are allocated (null: the heap); only
    before they exist (the first element)
    */
    /// BORROW: `allocatorRef`: kept in attribute `arrayAllocatorRef`
    public setArrayAllocator(allocatorRef: ArrayAllocator | null): void {
        if (this.elements !== null) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "GalerkinState::setArrayAllocator",
                "The Galerkin tables already exist",
            );
        }
        this.arrayAllocatorRef = allocatorRef;
    }

    /** True once the element table of the solve exists (prepareElements) */
    public hasElements(): boolean {
        return this.elements !== null;
    }

    /// BORROW (return): attribute `arrayAllocatorRef`, result of `HeapArrayAllocator.getInstance`
    public getArrayAllocator(): ArrayAllocator {
        return this.arrayAllocatorRef ?? HeapArrayAllocator.getInstance();
    }

    /**
    TypeScript, parallel Jacobi worker (RefinementWorkers): the tables of the
    solve become the attached views of the owner's shared tables
    */
    /// OWN: `inElements`: ownership passes to `elements`
    /// OWN: `inLinks`: ownership passes to `links`
    /// OWN: `inLinkLists`: ownership passes to `linkLists`
    public setAttachedTables(
        inElements: GalerkinElementTable,
        inLinks: GalerkinLinkTable,
        inLinkLists: GalerkinLinkListTable,
    ): void {
        this.elements = inElements;
        this.links = inLinks;
        this.linkLists = inLinkLists;
    }

    /**
    Creates the element table of the solve, with the radiance coefficients
    per element of the largest basis of the basis type, if it does not exist
    yet; called before an element is created. A table of another basis is
    replaced when it has no elements (with the link table), and is an error
    otherwise. The link list table is created with it. The tables are
    allocated through getArrayAllocator (the heap, or shared memory for
    parallel Jacobi)
    */
    /// BORROW (return): attribute `elements`
    public prepareElements(): GalerkinElementTable {
        const coefficients = GalerkinState.basisSizeOf(this.basisType);
        if (this.elements !== null && this.elements.getCoefficientsPerElement() === coefficients) {
            return this.elements;
        }
        if (this.elements !== null) {
            if (this.elements.getNumberOfLiveElements() > 0) {
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.FATAL_ERROR,
                    "GalerkinState::prepareElements",
                    "Basis type changed while Galerkin elements exist",
                );
            }
            this.links = null;
            this.linkLists = null;
        }
        this.elements = new GalerkinElementTable(coefficients, this.getArrayAllocator());
        this.linkLists = new GalerkinLinkListTable(this.getArrayAllocator());
        return this.elements;
    }

    /** The element table of the solve (see prepareElements) */
    /// BORROW (return): attribute `elements`
    public getElements(): GalerkinElementTable {
        return this.elements!;
    }

    /**
    Creates the link table of the solve, with the coefficients per link of
    the basis type, over the element table (prepareElements); called when the
    method is initialized, before any link exists (a table of the same basis
    over the same element table is kept)
    */
    public prepareLinks(): void {
        /// BORROW: result of `GalerkinState.prepareElements`; valid in this function
        const elementTableRef = this.prepareElements();
        const coefficients = GalerkinState.coefficientsPerLink(this.basisType);
        if (
            this.links !== null &&
            this.links.getCoefficientsPerLink() === coefficients &&
            this.links.getElements() === elementTableRef
        ) {
            return;
        }
        this.links = new GalerkinLinkTable(coefficients, elementTableRef, this.getArrayAllocator());
    }

    /** The link list table of the solve, created with the element table (prepareElements) */
    /// BORROW (return): attribute `linkLists`
    public getLinkLists(): GalerkinLinkListTable {
        return this.linkLists!;
    }

    /** The link table of the solve (see prepareLinks) */
    /// BORROW (return): attribute `links`
    public getLinks(): GalerkinLinkTable {
        return this.links!;
    }

    /** Coefficients of the largest basis of the type */
    public static basisSizeOf(type: GalerkinBasisType): number {
        switch (type) {
            case GalerkinBasisType.GALERKIN_LINEAR:
                return 3;
            case GalerkinBasisType.GALERKIN_QUADRATIC:
                return 6;
            case GalerkinBasisType.GALERKIN_CUBIC:
                return 10;
            default:
                return 1;
        }
    }

    /** Coefficients of a link between two elements of the largest basis of the type */
    public static coefficientsPerLink(type: GalerkinBasisType): number {
        const basisSize = GalerkinState.basisSizeOf(type);
        return basisSize * basisSize;
    }

    /// BORROW (return): attribute `receiverTriangleCubatureRule`
    public getReceiverTriangleCubatureRule(): CubatureRule {
        return this.receiverTriangleCubatureRule;
    }

    /// BORROW (return): attribute `receiverQuadCubatureRule`
    public getReceiverQuadCubatureRule(): CubatureRule {
        return this.receiverQuadCubatureRule;
    }

    /// BORROW (return): attribute `sourceTriangleCubatureRule`
    public getSourceTriangleCubatureRule(): CubatureRule {
        return this.sourceTriangleCubatureRule;
    }

    /// BORROW (return): attribute `sourceQuadCubatureRule`
    public getSourceQuadCubatureRule(): CubatureRule {
        return this.sourceQuadCubatureRule;
    }

    /// BORROW (return): attribute `clusterRule`
    public getClusterRule(): CubatureRule {
        return this.clusterRule;
    }

    /** Jacobi iterations, serial or parallel: both gather with the radiance of the previous iteration */
    public isJacobi(): boolean {
        return (
            this.galerkinIterationMethod === GalerkinIterationMethod.JACOBI ||
            this.galerkinIterationMethod === GalerkinIterationMethod.PARALLEL_JACOBI
        );
    }

    /** The faces of the solve, bound before any surface element is created */
    /// BORROW (return): attribute `facesRef`
    public getFaces(): GalerkinFaceTable | null {
        return this.facesRef;
    }

    /// BORROW: `inFacesRef`: kept in attribute `facesRef`
    public setFaces(inFacesRef: GalerkinFaceTable | null): void {
        this.facesRef = inFacesRef;
    }

    /** The geometry hierarchies of the solve, bound before the clusters are created */
    /// BORROW (return): attribute `geometriesRef`
    public getGeometries(): GalerkinGeometryTable | null {
        return this.geometriesRef;
    }

    /// BORROW: `inGeometriesRef`: kept in attribute `geometriesRef`
    public setGeometries(inGeometriesRef: GalerkinGeometryTable | null): void {
        this.geometriesRef = inGeometriesRef;
    }

    /** The top-level nodes of the cluster hierarchy, as occluder candidates */
    /// BORROW (return): attribute `clusterWorldRef`
    public getClusterWorld(): GalerkinCandidateList | null {
        return this.clusterWorldRef;
    }

    /** The top-level nodes of the scene hierarchy, as occluder candidates */
    /// BORROW (return): attribute `sceneWorldRef`
    public getSceneWorld(): GalerkinCandidateList | null {
        return this.sceneWorldRef;
    }

    /// BORROW: `inClusterWorldRef`: kept in attribute `clusterWorldRef`
    /// BORROW: `inSceneWorldRef`: kept in attribute `sceneWorldRef`
    public setWorlds(
        inClusterWorldRef: GalerkinCandidateList | null,
        inSceneWorldRef: GalerkinCandidateList | null,
    ): void {
        this.clusterWorldRef = inClusterWorldRef;
        this.sceneWorldRef = inSceneWorldRef;
    }

    /** The host's visibility query, bound before the first iteration */
    /// BORROW (return): attribute `visibilityRef`
    public getVisibility(): GalerkinVisibilityQuery | null {
        return this.visibilityRef;
    }

    /** The workspace of the visibility query for the serial solver */
    /// BORROW (return): attribute `visibilityWorkspaceRef`
    public getVisibilityWorkspace(): GalerkinVisibilityWorkspace | null {
        return this.visibilityWorkspaceRef;
    }

    /// BORROW: `inVisibilityRef`: kept in attribute `visibilityRef`
    /// BORROW: `inVisibilityWorkspaceRef`: kept in attribute `visibilityWorkspaceRef`
    public setVisibility(
        inVisibilityRef: GalerkinVisibilityQuery | null,
        inVisibilityWorkspaceRef: GalerkinVisibilityWorkspace | null,
    ): void {
        this.visibilityRef = inVisibilityRef;
        this.visibilityWorkspaceRef = inVisibilityWorkspaceRef;
    }

    /** Top-level element of a face, without checks (hot path) */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public topLevelElement(faceIndex: number): GalerkinElement {
        return this.topLevelElements[faceIndex]!;
    }

    /** Top-level element of a face, or null when the face has none */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public topLevelElementOrNull(faceIndex: number): GalerkinElement | null {
        if (faceIndex < 0 || faceIndex >= this.topLevelElements.length) {
            return null;
        }
        return this.topLevelElements[faceIndex] ?? null;
    }

    /**
    Binds the top-level element of a face; the table grows to the face index,
    with null for the faces without element
    */
    /// OWN: `element`: ownership passes to `topLevelElements`; released with this object
    public setTopLevelElement(faceIndex: number, element: GalerkinElement | null): void {
        const numberOfTopLevelElements = this.topLevelElements.length;
        if (faceIndex >= numberOfTopLevelElements) {
            let capacity =
                numberOfTopLevelElements > 0 ? numberOfTopLevelElements : GalerkinState.MINIMUM_TOP_LEVEL_CAPACITY;
            while (capacity <= faceIndex) {
                capacity *= 2;
            }
            for (let i = numberOfTopLevelElements; i < capacity; i++) {
                this.topLevelElements.push(null);
            }
        }
        this.topLevelElements[faceIndex] = element;
    }

    /** Size of the top-level element array: faces from 0 to this number minus one may have one */
    public getNumberOfTopLevelElements(): number {
        return this.topLevelElements.length;
    }

    /** Cluster element of a node of the cluster hierarchy, or null */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public clusterElement(node: number): GalerkinElement | null {
        if (node < 0 || node >= this.clusterElements.length) {
            return null;
        }
        return this.clusterElements[node] ?? null;
    }

    /**
    Binds the cluster element of a node; the table grows to the node index, with
    null for the nodes without cluster
    */
    /// ARENA: `elementRef`: cluster of the tree of the top cluster; held until
    /// `ClusterCreationStrategy.destroyClusterHierarchy`
    public setClusterElement(node: number, elementRef: GalerkinElement | null): void {
        while (this.clusterElements.length <= node) {
            this.clusterElements.push(null);
        }
        this.clusterElements[node] = elementRef;
    }

    /** Forgets the cluster elements (it does not delete them) */
    public clearClusterElements(): void {
        this.clusterElements.length = 0;
    }

    /**
    The scene's radiometric summary and direct potentials, bound when the
    method is initialized (null before): the refinement takes its thresholds
    and its potential error references from them
    */
    public getRadiometry(): GalerkinRadiometry {
        return this.radiometry;
    }

    public setRadiometry(inRadiometry: GalerkinRadiometry): void {
        this.radiometry = inRadiometry;
    }

    /// BORROW (return): attribute `directPotentialsRef`
    public getDirectPotentials(): GalerkinDirectPotentials | null {
        return this.directPotentialsRef;
    }

    /// BORROW: `inDirectPotentialsRef`: kept in attribute `directPotentialsRef`
    public setDirectPotentials(inDirectPotentialsRef: GalerkinDirectPotentials | null): void {
        this.directPotentialsRef = inDirectPotentialsRef;
    }

    /** Whether an iteration changed the radiance of the faces since the host last read it */
    public isRadianceChanged(): boolean {
        return this.radianceChanged;
    }

    public setRadianceChanged(inRadianceChanged: boolean): void {
        this.radianceChanged = inRadianceChanged;
    }

    /** Shadow rays of the solve, with the ones the shadow cache answered */
    /// BORROW (return): attribute `shadowStatistics`
    public getShadowStatistics(): RenderRayStatistics {
        return this.shadowStatistics;
    }

    public constructor() {
        this.receiverTriangleCubatureRule = new TriangleCubatureRule(
            GalerkinState.DEFAULT_GAL_RCV_CUBATURE_DEGREE,
            GalerkinState.DEFAULT_GAL_RCV_CUBATURE_FAMILY,
        );
        this.receiverQuadCubatureRule = new QuadrilateralCubatureRule(
            GalerkinState.DEFAULT_GAL_RCV_CUBATURE_DEGREE,
            GalerkinState.DEFAULT_GAL_RCV_CUBATURE_FAMILY,
        );
        this.sourceTriangleCubatureRule = new TriangleCubatureRule(
            GalerkinState.DEFAULT_GAL_SRC_CUBATURE_DEGREE,
            GalerkinState.DEFAULT_GAL_SRC_CUBATURE_FAMILY,
        );
        this.sourceQuadCubatureRule = new QuadrilateralCubatureRule(
            GalerkinState.DEFAULT_GAL_SRC_CUBATURE_DEGREE,
            GalerkinState.DEFAULT_GAL_SRC_CUBATURE_FAMILY,
        );
        this.clusterRule = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);
        this.constantRadiance = new ColorRgbMutable();
        this.ambientRadiance = new ColorRgbMutable();
        this.topCluster = null;
        this.lastClock = 0;
        this.cpuSeconds = 0.0;

        this.hierarchical = GalerkinState.DEFAULT_GAL_HIERARCHICAL;
        this.galerkinIterationMethod = GalerkinState.DEFAULT_GAL_ITERATION_METHOD;
        this.numberOfThreads = 0;
        this.relMinElemArea = GalerkinState.DEFAULT_GAL_REL_MIN_ELEM_AREA;
        this.relLinkErrorThreshold = GalerkinState.DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD;
        this.refinementMinimumArea = 0.0;
        this.refinementRadianceErrorThreshold = 0.0;
        this.refinementPowerErrorThresholdNumerator = 0.0;
        this.refinementMaxDirectPotential = 0.0;
        this.importanceDriven = GalerkinState.DEFAULT_GAL_IMPORTANCE_DRIVEN ? 1 : 0;
        this.clustered = GalerkinState.DEFAULT_GAL_CLUSTERED ? 1 : 0;
        this.lazyLinking = GalerkinState.DEFAULT_GAL_LAZY_LINKING ? 1 : 0;
        this.useAmbientRadiance = GalerkinState.DEFAULT_GAL_AMBIENT_RADIANCE ? 1 : 0;

        this.clusteringStrategy = GalerkinState.DEFAULT_GAL_CLUSTERING_STRATEGY;
        this.shaftCullMode = GalerkinState.DEFAULT_GAL_SHAFT_CULL_MODE;
        this.errorNorm = GalerkinState.DEFAULT_GAL_ERROR_NORM;
        this.basisType = GalerkinState.DEFAULT_GAL_BASIS_TYPE;
        this.useConstantRadiance = GalerkinState.DEFAULT_GAL_CONSTANT_RADIANCE ? 1 : 0;
        this.exactVisibility = GalerkinState.DEFAULT_GAL_EXACT_VISIBILITY ? 1 : 0;
        this.multiResolutionVisibility = GalerkinState.DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY ? 1 : 0;
        this.scratchFrameBufferSize = GalerkinState.DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS;
        this.scratchVisibilityWorkspace = null;
        this.iterationNumber = GalerkinState.DEFAULT_GAL_ITERATION_NOT_INITIALIZED;
        this.shaftCullStrategy = GalerkinState.DEFAULT_GAL_SHAFT_CULL_STRATEGY;

        // The form factor workspace sizes its per-node arrays for at most
        // MAXIMUM_CUBATURE_NODES nodes per rule
        /// BORROW: a cubature rule of this state; valid in this function
        const rulesRef: CubatureRule[] = [
            this.receiverTriangleCubatureRule,
            this.receiverQuadCubatureRule,
            this.sourceTriangleCubatureRule,
            this.sourceQuadCubatureRule,
            this.clusterRule,
        ];
        /// BORROW: a cubature rule of this state; valid in this function
        for (const ruleRef of rulesRef) {
            if (ruleRef.getNumberOfNodes() > FormFactorWorkspace.MAXIMUM_CUBATURE_NODES) {
                VsdkLogger.reportMessage(
                    this,
                    VsdkLogger.FATAL_ERROR,
                    "GalerkinState",
                    "A cubature rule has more nodes than the form factor workspace holds",
                );
            }
        }
    }

    /**
    TypeScript, parallel Jacobi worker (RefinementWorkerInput): the options and
    scalar values of the state (its number, boolean and string fields, and the
    constant and ambient radiance), for a worker that does not parse the
    command line
    */
    public describeOptions(): { [key: string]: number | boolean | string | number[] } {
        const values: { [key: string]: number | boolean | string | number[] } = {};
        const fields = this as unknown as { [key: string]: unknown };
        for (const key of Object.keys(fields)) {
            const value = fields[key];
            if (typeof value === "number" || typeof value === "boolean" || typeof value === "string") {
                values[key] = value;
            }
        }
        values["constantRadiance"] = [
            this.constantRadiance.getRed(),
            this.constantRadiance.getGreen(),
            this.constantRadiance.getBlue(),
        ];
        values["ambientRadiance"] = [
            this.ambientRadiance.getRed(),
            this.ambientRadiance.getGreen(),
            this.ambientRadiance.getBlue(),
        ];
        return values;
    }

    /** The inverse of describeOptions, on a new state (its cubature rules are the constructor's) */
    public restoreOptions(values: { readonly [key: string]: unknown }): void {
        const fields = this as unknown as { [key: string]: unknown };
        for (const key of Object.keys(values)) {
            const value = values[key];
            if (
                typeof value === typeof fields[key] &&
                (typeof value === "number" || typeof value === "boolean" || typeof value === "string")
            ) {
                fields[key] = value;
            }
        }
        const constant = values["constantRadiance"] as number[];
        const ambient = values["ambientRadiance"] as number[];
        this.constantRadiance.set(constant[0]!, constant[1]!, constant[2]!);
        this.ambientRadiance.set(ambient[0]!, ambient[1]!, ambient[2]!);
    }

    public getIterationNumber(): number {
        return this.iterationNumber;
    }

    public setIterationNumber(value: number): void {
        this.iterationNumber = value;
    }

    public isHierarchical(): boolean {
        return this.hierarchical;
    }

    public setHierarchical(value: boolean): void {
        this.hierarchical = value;
    }

    public getImportanceDriven(): number {
        return this.importanceDriven;
    }

    public setImportanceDriven(value: number): void {
        this.importanceDriven = value;
    }

    public getClustered(): number {
        return this.clustered;
    }

    public setClustered(value: number): void {
        this.clustered = value;
    }

    public getGalerkinIterationMethod(): GalerkinIterationMethod {
        return this.galerkinIterationMethod;
    }

    public setGalerkinIterationMethod(value: GalerkinIterationMethod): void {
        this.galerkinIterationMethod = value;
    }

    public getNumberOfThreads(): number {
        return this.numberOfThreads;
    }

    public setNumberOfThreads(value: number): void {
        this.numberOfThreads = value;
    }

    public getLazyLinking(): number {
        return this.lazyLinking;
    }

    public setLazyLinking(value: number): void {
        this.lazyLinking = value;
    }

    public getExactVisibility(): number {
        return this.exactVisibility;
    }

    public getMultiResolutionVisibility(): number {
        return this.multiResolutionVisibility;
    }

    public getUseConstantRadiance(): number {
        return this.useConstantRadiance;
    }

    public getUseAmbientRadiance(): number {
        return this.useAmbientRadiance;
    }

    public setUseAmbientRadiance(value: number): void {
        this.useAmbientRadiance = value;
    }

    public getConstantRadiance(): ColorRgbMutable {
        return this.constantRadiance;
    }

    public getAmbientRadiance(): ColorRgbMutable {
        return this.ambientRadiance;
    }

    public getShaftCullMode(): GalerkinShaftCullMode {
        return this.shaftCullMode;
    }

    public setShaftCullMode(value: GalerkinShaftCullMode): void {
        this.shaftCullMode = value;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getTopCluster(): GalerkinElement | null {
        return this.topCluster;
    }

    /// OWN: `value`: ownership passes to this state; released with it
    public setTopCluster(value: GalerkinElement | null): void {
        this.topCluster = value;
    }

    public getErrorNorm(): GalerkinErrorNorm {
        return this.errorNorm;
    }

    public getRelMinElemArea(): number {
        return this.relMinElemArea;
    }

    public setRelMinElemArea(value: number): void {
        this.relMinElemArea = value;
    }

    public getRelLinkErrorThreshold(): number {
        return this.relLinkErrorThreshold;
    }

    public setRelLinkErrorThreshold(value: number): void {
        this.relLinkErrorThreshold = value;
    }

    public getRefinementMinimumArea(): number {
        return this.refinementMinimumArea;
    }

    public setRefinementMinimumArea(value: number): void {
        this.refinementMinimumArea = value;
    }

    public getRefinementRadianceErrorThreshold(): number {
        return this.refinementRadianceErrorThreshold;
    }

    public setRefinementRadianceErrorThreshold(value: number): void {
        this.refinementRadianceErrorThreshold = value;
    }

    public getRefinementPowerErrorThresholdNumerator(): number {
        return this.refinementPowerErrorThresholdNumerator;
    }

    public setRefinementPowerErrorThresholdNumerator(value: number): void {
        this.refinementPowerErrorThresholdNumerator = value;
    }

    public getRefinementMaxDirectPotential(): number {
        return this.refinementMaxDirectPotential;
    }

    public setRefinementMaxDirectPotential(value: number): void {
        this.refinementMaxDirectPotential = value;
    }

    public getBasisType(): GalerkinBasisType {
        return this.basisType;
    }

    public setBasisType(value: GalerkinBasisType): void {
        this.basisType = value;
    }

    public getClusteringStrategy(): GalerkinClusteringStrategy {
        return this.clusteringStrategy;
    }

    public setClusteringStrategy(value: GalerkinClusteringStrategy): void {
        this.clusteringStrategy = value;
    }

    /// BORROW (return): attribute `scratchVisibilityWorkspace`
    public getScratchVisibilityWorkspace(): ScratchVisibilityWorkspace | null {
        return this.scratchVisibilityWorkspace;
    }

    /// OWN: `value`: ownership passes to this state; released with it
    public setScratchVisibilityWorkspace(value: ScratchVisibilityWorkspace | null): void {
        this.scratchVisibilityWorkspace = value;
    }

    public getScratchFrameBufferSize(): number {
        return this.scratchFrameBufferSize;
    }

    public setScratchFrameBufferSize(value: number): void {
        this.scratchFrameBufferSize = value;
    }

    public getLastClock(): number {
        return this.lastClock;
    }

    public setLastClock(value: number): void {
        this.lastClock = value;
    }

    public getCpuSeconds(): number {
        return this.cpuSeconds;
    }

    public setCpuSeconds(value: number): void {
        this.cpuSeconds = value;
    }

    public getShaftCullStrategy(): ShaftCullStrategy {
        return this.shaftCullStrategy;
    }

    /// BORROW (return): attribute `formFactorWorkspace`
    public getFormFactorWorkspace(): FormFactorWorkspace {
        return this.formFactorWorkspace;
    }
}
