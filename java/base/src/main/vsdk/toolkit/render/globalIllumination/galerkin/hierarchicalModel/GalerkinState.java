package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.common.statistics.RenderRayStatistics;
import vsdk.toolkit.numericalAnalysis.cubatureRules.BoxCubatureRule;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureDegree;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureFamily;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureRule;
import vsdk.toolkit.numericalAnalysis.cubatureRules.QuadrilateralCubatureRule;
import vsdk.toolkit.numericalAnalysis.cubatureRules.TriangleCubatureRule;

import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinBasisType;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinClusteringStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinErrorNorm;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinCandidateList;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinShaftCullMode;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.ShaftCullStrategy;

public class GalerkinState {
    private int iterationNumber;
    private boolean hierarchical; // Set true for hierarchical refinement
    private int importanceDriven; // Set true for potential-driven comp
    private int clustered; // Set true for clustering
    private GalerkinIterationMethod galerkinIterationMethod; // How to solve the resulting linear set
    private int numberOfThreads; // Threads of PARALLEL_JACOBI; 0 for one per online processor
    private int lazyLinking; // Set true for lazy linking
    private int exactVisibility; // For more exact treatment of visibility
    private int multiResolutionVisibility; // For multi-resolution visibility determination
    private int useConstantRadiance; // Set true for constant radiance initialization
    private int useAmbientRadiance; // Ambient radiance (for visualisation only)
    private ColorRgb constantRadiance;
    private ColorRgb ambientRadiance;
    private GalerkinShaftCullMode shaftCullMode; // When to do shaft culling

    // Global variables concerning clustering
    private GalerkinElement topCluster; // Top level cluster containing the whole scene

    // Parameters that control accuracy
    private GalerkinErrorNorm errorNorm; // Control radiance or power error?
    private double relMinElemArea; // Subdivision of elements that are smaller than the total
                                 // surface area of the scene times this number, will not be allowed
    private double relLinkErrorThreshold;  // Relative to maximum self-emitted radiance
                                         // when controlling the radiance error and to the maximum
                                         // self-emitted power when controlling the power error

    // Cached once per refineInteractions() call so hierarchic refinement does not
    // repeat the same Statistics lookups and error-threshold arithmetic for every interaction
    private double refinementMinimumArea;
    private double refinementRadianceErrorThreshold;
    private double refinementPowerErrorThresholdNumerator;
    private double refinementMaxDirectPotential;

    private GalerkinBasisType basisType; // Determines max. approximation order

    // Clustering strategy
    private GalerkinClusteringStrategy clusteringStrategy;

    // Scratch offscreen renderer of the serial solver for the Z-visibility
    // clustering strategy (parallel Jacobi workers have their own)
    private ScratchVisibilityWorkspace scratchVisibilityWorkspace;
    private int scratchFrameBufferSize;

    private long lastClock; // For CPU timing (nanoseconds)
    private double cpuSeconds;

    private ShaftCullStrategy shaftCullStrategy;

    // The faces of the scene, the input of the solve (not owned)
    private GalerkinFaceTable faces = null;
    // The geometry hierarchies over the faces, the input of the solve (not owned)
    private GalerkinGeometryTable geometries = null;
    // The occluder candidates of a visibility test against the whole scene:
    // the top-level nodes of the cluster hierarchy and of the scene hierarchy
    // (not owned)
    private GalerkinCandidateList clusterWorld = null;
    private GalerkinCandidateList sceneWorld = null;
    // The host's visibility query, and the workspace of the serial solver
    // with it (not owned)
    private GalerkinVisibilityQuery visibility = null;
    private GalerkinVisibilityWorkspace visibilityWorkspace = null;
    // The top-level (surface) element of each face, by face index: an array
    // of numberOfTopLevelElements entries (null for a face without element),
    // grown by setTopLevelElement
    private GalerkinElement[] topLevelElements = null;
    private int numberOfTopLevelElements = 0;
    // The cluster element of each node of the cluster hierarchy, by node index
    // (null for the nodes of the scene hierarchy)
    private final ArrayList<GalerkinElement> clusterElements = new ArrayList<>();

    // Shadow rays of the solve; declared before the workspace that counts into it
    private final RenderRayStatistics shadowStatistics = new RenderRayStatistics();
    // The radiometric summary of the faces, an input of the solve
    private GalerkinRadiometry radiometry = new GalerkinRadiometry();
    // The direct potentials of the faces, an input of the solve (not owned)
    private GalerkinDirectPotentials directPotentials = null;
    // The output of the solve: set by an iteration that changed the radiance
    // of the faces, cleared by the host once it has read the new radiance
    private boolean radianceChanged = false;

    // Form factor scratch owned by the solver
    private final FormFactorWorkspace formFactorWorkspace = new FormFactorWorkspace(shadowStatistics);

    private static final int MINIMUM_TOP_LEVEL_CAPACITY = 64;
    private static final boolean DEFAULT_GAL_HIERARCHICAL = true;
    private static final GalerkinIterationMethod DEFAULT_GAL_ITERATION_METHOD = GalerkinIterationMethod.JACOBI;
    private static final double DEFAULT_GAL_REL_MIN_ELEM_AREA = 1e-6;
    private static final double DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD = 1e-5;
    private static final boolean DEFAULT_GAL_IMPORTANCE_DRIVEN = false;
    private static final boolean DEFAULT_GAL_CLUSTERED = true;
    private static final boolean DEFAULT_GAL_LAZY_LINKING = true;
    private static final boolean DEFAULT_GAL_AMBIENT_RADIANCE = false;
    private static final CubatureDegree DEFAULT_GAL_RCV_CUBATURE_DEGREE = CubatureDegree.DEGREE_5;
    private static final CubatureFamily DEFAULT_GAL_RCV_CUBATURE_FAMILY = CubatureFamily.NON_PRODUCT;
    private static final CubatureDegree DEFAULT_GAL_SRC_CUBATURE_DEGREE = CubatureDegree.DEGREE_4;
    private static final CubatureFamily DEFAULT_GAL_SRC_CUBATURE_FAMILY = CubatureFamily.NON_PRODUCT;
    private static final GalerkinClusteringStrategy DEFAULT_GAL_CLUSTERING_STRATEGY = GalerkinClusteringStrategy.ISOTROPIC;
    private static final GalerkinShaftCullMode DEFAULT_GAL_SHAFT_CULL_MODE = GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING;
    private static final GalerkinErrorNorm DEFAULT_GAL_ERROR_NORM = GalerkinErrorNorm.POWER_ERROR;
    private static final GalerkinBasisType DEFAULT_GAL_BASIS_TYPE = GalerkinBasisType.GALERKIN_LINEAR;
    private static final boolean DEFAULT_GAL_CONSTANT_RADIANCE = false;
    private static final boolean DEFAULT_GAL_EXACT_VISIBILITY = true;
    private static final boolean DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY = false;
    private static final int DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS = 200;
    private static final ShaftCullStrategy DEFAULT_GAL_SHAFT_CULL_STRATEGY = ShaftCullStrategy.OVERLAP_OPEN;
    private static final int DEFAULT_GAL_ITERATION_NOT_INITIALIZED = -1;

    // Cubature rules for computing form factors: receiver and source rules
    // per patch shape, and the rule over the bounding box of a cluster
    private final TriangleCubatureRule receiverTriangleCubatureRule =
        new TriangleCubatureRule(DEFAULT_GAL_RCV_CUBATURE_DEGREE, DEFAULT_GAL_RCV_CUBATURE_FAMILY);
    private final QuadrilateralCubatureRule receiverQuadCubatureRule =
        new QuadrilateralCubatureRule(DEFAULT_GAL_RCV_CUBATURE_DEGREE, DEFAULT_GAL_RCV_CUBATURE_FAMILY);
    private final TriangleCubatureRule sourceTriangleCubatureRule =
        new TriangleCubatureRule(DEFAULT_GAL_SRC_CUBATURE_DEGREE, DEFAULT_GAL_SRC_CUBATURE_FAMILY);
    private final QuadrilateralCubatureRule sourceQuadCubatureRule =
        new QuadrilateralCubatureRule(DEFAULT_GAL_SRC_CUBATURE_DEGREE, DEFAULT_GAL_SRC_CUBATURE_FAMILY);
    private final BoxCubatureRule clusterRule = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

    public GalerkinState() {
        constantRadiance = new ColorRgb();
        ambientRadiance = new ColorRgb();
        topCluster = null;
        lastClock = 0;
        cpuSeconds = 0.0;

        hierarchical = DEFAULT_GAL_HIERARCHICAL;
        galerkinIterationMethod = DEFAULT_GAL_ITERATION_METHOD;
        numberOfThreads = 0;
        relMinElemArea = DEFAULT_GAL_REL_MIN_ELEM_AREA;
        relLinkErrorThreshold = DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD;
        refinementMinimumArea = 0.0;
        refinementRadianceErrorThreshold = 0.0;
        refinementPowerErrorThresholdNumerator = 0.0;
        refinementMaxDirectPotential = 0.0;
        importanceDriven = DEFAULT_GAL_IMPORTANCE_DRIVEN ? 1 : 0;
        clustered = DEFAULT_GAL_CLUSTERED ? 1 : 0;
        lazyLinking = DEFAULT_GAL_LAZY_LINKING ? 1 : 0;
        useAmbientRadiance = DEFAULT_GAL_AMBIENT_RADIANCE ? 1 : 0;

        clusteringStrategy = DEFAULT_GAL_CLUSTERING_STRATEGY;
        shaftCullMode = DEFAULT_GAL_SHAFT_CULL_MODE;
        errorNorm = DEFAULT_GAL_ERROR_NORM;
        basisType = DEFAULT_GAL_BASIS_TYPE;
        useConstantRadiance = DEFAULT_GAL_CONSTANT_RADIANCE ? 1 : 0;
        exactVisibility = DEFAULT_GAL_EXACT_VISIBILITY ? 1 : 0;
        multiResolutionVisibility = DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY ? 1 : 0;
        scratchFrameBufferSize = DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS;
        scratchVisibilityWorkspace = null;
        iterationNumber = DEFAULT_GAL_ITERATION_NOT_INITIALIZED;
        shaftCullStrategy = DEFAULT_GAL_SHAFT_CULL_STRATEGY;

        // The form factor workspace sizes its per-node arrays for at most
        // MAXIMUM_CUBATURE_NODES nodes per rule
        final CubatureRule[] rules = {
            receiverTriangleCubatureRule,
            receiverQuadCubatureRule,
            sourceTriangleCubatureRule,
            sourceQuadCubatureRule,
            clusterRule
        };
        for ( CubatureRule rule : rules ) {
            if ( rule.getNumberOfNodes() > FormFactorWorkspace.MAXIMUM_CUBATURE_NODES ) {
                Logger.reportMessage("GalerkinState", Logger.FATAL_ERROR, "GalerkinState",
                    "A cubature rule has more nodes than the form factor workspace holds");
            }
        }
    }

    public CubatureRule getReceiverTriangleCubatureRule() {
        return receiverTriangleCubatureRule;
    }

    public CubatureRule getReceiverQuadCubatureRule() {
        return receiverQuadCubatureRule;
    }

    public CubatureRule getSourceTriangleCubatureRule() {
        return sourceTriangleCubatureRule;
    }

    public CubatureRule getSourceQuadCubatureRule() {
        return sourceQuadCubatureRule;
    }

    public CubatureRule getClusterRule() {
        return clusterRule;
    }

    /** Jacobi iterations, serial or parallel: both gather with the radiance of the previous iteration */
    public boolean isJacobi() {
        return galerkinIterationMethod == GalerkinIterationMethod.JACOBI
            || galerkinIterationMethod == GalerkinIterationMethod.PARALLEL_JACOBI;
    }

    /** The faces of the solve, bound before any surface element is created */
    public GalerkinFaceTable getFaces() {
        return faces;
    }

    public void setFaces(GalerkinFaceTable inFaces) {
        faces = inFaces;
    }

    /** The geometry hierarchies of the solve, bound before the clusters are created */
    public GalerkinGeometryTable getGeometries() {
        return geometries;
    }

    public void setGeometries(GalerkinGeometryTable inGeometries) {
        geometries = inGeometries;
    }

    /** The top-level nodes of the cluster hierarchy, as occluder candidates */
    public GalerkinCandidateList getClusterWorld() {
        return clusterWorld;
    }

    /** The top-level nodes of the scene hierarchy, as occluder candidates */
    public GalerkinCandidateList getSceneWorld() {
        return sceneWorld;
    }

    public void setWorlds(GalerkinCandidateList inClusterWorld, GalerkinCandidateList inSceneWorld) {
        clusterWorld = inClusterWorld;
        sceneWorld = inSceneWorld;
    }

    /** The host's visibility query, bound before the first iteration */
    public GalerkinVisibilityQuery getVisibility() {
        return visibility;
    }

    /** The workspace of the visibility query for the serial solver */
    public GalerkinVisibilityWorkspace getVisibilityWorkspace() {
        return visibilityWorkspace;
    }

    public void setVisibility(GalerkinVisibilityQuery inVisibility, GalerkinVisibilityWorkspace inVisibilityWorkspace) {
        visibility = inVisibility;
        visibilityWorkspace = inVisibilityWorkspace;
    }

    /** Top-level element of a face, without checks (hot path) */
    public GalerkinElement topLevelElement(int faceIndex) {
        return topLevelElements[faceIndex];
    }

    /** Top-level element of a face, or null when the face has none */
    public GalerkinElement topLevelElementOrNull(int faceIndex) {
        if ( faceIndex < 0 || faceIndex >= numberOfTopLevelElements ) {
            return null;
        }
        return topLevelElements[faceIndex];
    }

    /**
    Binds the top-level element of a face; the table grows to the face index,
    with null for the faces without element
    */
    public void setTopLevelElement(int faceIndex, GalerkinElement element) {
        if ( faceIndex >= numberOfTopLevelElements ) {
            int capacity = numberOfTopLevelElements > 0 ? numberOfTopLevelElements : MINIMUM_TOP_LEVEL_CAPACITY;
            while ( capacity <= faceIndex ) {
                capacity *= 2;
            }
            GalerkinElement[] grown = new GalerkinElement[capacity];
            for ( int i = 0; i < capacity; i++ ) {
                grown[i] = i < numberOfTopLevelElements ? topLevelElements[i] : null;
            }
            topLevelElements = grown;
            numberOfTopLevelElements = capacity;
        }
        topLevelElements[faceIndex] = element;
    }

    /** Size of the top-level element array: faces from 0 to this number minus one may have one */
    public int getNumberOfTopLevelElements() {
        return numberOfTopLevelElements;
    }

    /** Cluster element of a node of the cluster hierarchy, or null */
    public GalerkinElement clusterElement(int node) {
        if ( node < 0 || node >= clusterElements.size() ) {
            return null;
        }
        return clusterElements.get(node);
    }

    /**
    Binds the cluster element of a node; the table grows to the node index, with
    null for the nodes without cluster
    */
    public void setClusterElement(int node, GalerkinElement element) {
        while ( clusterElements.size() <= node ) {
            clusterElements.add(null);
        }
        clusterElements.set(node, element);
    }

    /** Forgets the cluster elements (it does not destroy them) */
    public void clearClusterElements() {
        clusterElements.clear();
    }

    /**
    The radiometric summary of the faces and their direct potentials, inputs
    of the solve: the refinement takes its thresholds and its potential error
    references from them
    */
    public GalerkinRadiometry getRadiometry() {
        return radiometry;
    }

    public void setRadiometry(GalerkinRadiometry inRadiometry) {
        radiometry = inRadiometry;
    }

    public GalerkinDirectPotentials getDirectPotentials() {
        return directPotentials;
    }

    public void setDirectPotentials(GalerkinDirectPotentials inDirectPotentials) {
        directPotentials = inDirectPotentials;
    }

    /** Whether an iteration changed the radiance of the faces since the host last read it */
    public boolean isRadianceChanged() {
        return radianceChanged;
    }

    public void setRadianceChanged(boolean inRadianceChanged) {
        radianceChanged = inRadianceChanged;
    }

    /** Shadow rays of the solve, with the ones the shadow cache answered */
    public RenderRayStatistics getShadowStatistics() {
        return shadowStatistics;
    }


    /**
    Creates the element table of the solve, with the radiance coefficients
    per element of the largest basis of the basis type, if it does not exist
    yet; called before an element is created. A table of another basis is
    replaced when it has no elements (with the link table), and is an error
    otherwise
    */
    public GalerkinElementTable prepareElements() {
        final int coefficients = basisSizeOf(basisType);
        if ( elements != null && elements.getCoefficientsPerElement() == coefficients ) {
            return elements;
        }
        if ( elements != null ) {
            if ( elements.getNumberOfLiveElements() > 0 ) {
                Logger.reportMessage(null, Logger.FATAL_ERROR, "prepareElements", "Basis type changed while Galerkin elements exist");
            }
            links = null;
            linkLists = null;
        }
        elements = new GalerkinElementTable(coefficients, HeapArrayAllocator.getInstance());
        linkLists = new GalerkinLinkListTable(HeapArrayAllocator.getInstance());
        return elements;
    }

    /** The element table of the solve (see prepareElements) */
    public GalerkinElementTable getElements() {
        return elements;
    }

    /**
    Creates the link table of the solve, with the coefficients per link of
    the basis type, over the element table (prepareElements); called when the
    method is initialized, before any link exists (a table of the same basis
    over the same element table is kept)
    */
    public void prepareLinks() {
        final GalerkinElementTable elementTable = prepareElements();
        final int coefficients = coefficientsPerLink(basisType);
        if ( links != null && links.getCoefficientsPerLink() == coefficients && links.getElements() == elementTable ) {
            return;
        }
        links = new GalerkinLinkTable(coefficients, elementTable, HeapArrayAllocator.getInstance());
    }

    /** The link lists of the elements of the solve (created with the element table, see prepareElements) */
    public GalerkinLinkListTable getLinkLists() {
        return linkLists;
    }

    /** The link table of the solve (see prepareLinks) */
    public GalerkinLinkTable getLinks() {
        return links;
    }

    /** Coefficients of the largest basis of the type */
    public static int basisSizeOf(GalerkinBasisType type) {
        switch ( type ) {
            case GALERKIN_LINEAR:
                return 3;
            case GALERKIN_QUADRATIC:
                return 6;
            case GALERKIN_CUBIC:
                return 10;
            default:
                return 1;
        }
    }

    /** Coefficients of a link between two elements of the largest basis of the type */
    public static int coefficientsPerLink(GalerkinBasisType type) {
        final int basisSize = basisSizeOf(type);
        return basisSize * basisSize;
    }

    private GalerkinElementTable elements = null;

    private GalerkinLinkTable links = null;
    private GalerkinLinkListTable linkLists = null;

    public int getIterationNumber() {
        return iterationNumber;
    }

    public void setIterationNumber(int value) {
        iterationNumber = value;
    }

    public boolean isHierarchical() {
        return hierarchical;
    }

    public void setHierarchical(boolean value) {
        hierarchical = value;
    }

    public int getImportanceDriven() {
        return importanceDriven;
    }

    public void setImportanceDriven(int value) {
        importanceDriven = value;
    }

    public int getClustered() {
        return clustered;
    }

    public void setClustered(int value) {
        clustered = value;
    }

    public GalerkinIterationMethod getGalerkinIterationMethod() {
        return galerkinIterationMethod;
    }

    public void setGalerkinIterationMethod(GalerkinIterationMethod value) {
        galerkinIterationMethod = value;
    }

    public int getNumberOfThreads() {
        return numberOfThreads;
    }

    public void setNumberOfThreads(int value) {
        numberOfThreads = value;
    }

    public int getLazyLinking() {
        return lazyLinking;
    }

    public void setLazyLinking(int value) {
        lazyLinking = value;
    }

    public int getExactVisibility() {
        return exactVisibility;
    }

    public void setExactVisibility(int value) {
        exactVisibility = value;
    }

    public int getMultiResolutionVisibility() {
        return multiResolutionVisibility;
    }

    public void setMultiResolutionVisibility(int value) {
        multiResolutionVisibility = value;
    }

    public int getUseConstantRadiance() {
        return useConstantRadiance;
    }

    public void setUseConstantRadiance(int value) {
        useConstantRadiance = value;
    }

    public int getUseAmbientRadiance() {
        return useAmbientRadiance;
    }

    public void setUseAmbientRadiance(int value) {
        useAmbientRadiance = value;
    }

    public ColorRgb getConstantRadiance() {
        return constantRadiance;
    }

    public void setConstantRadiance(ColorRgb value) {
        constantRadiance = value;
    }

    public ColorRgb getAmbientRadiance() {
        return ambientRadiance;
    }

    public void setAmbientRadiance(ColorRgb value) {
        ambientRadiance = value;
    }

    public GalerkinShaftCullMode getShaftCullMode() {
        return shaftCullMode;
    }

    public void setShaftCullMode(GalerkinShaftCullMode value) {
        shaftCullMode = value;
    }

    public GalerkinElement getTopCluster() {
        return topCluster;
    }

    public void setTopCluster(GalerkinElement value) {
        topCluster = value;
    }

    public GalerkinErrorNorm getErrorNorm() {
        return errorNorm;
    }

    public void setErrorNorm(GalerkinErrorNorm value) {
        errorNorm = value;
    }

    public double getRelMinElemArea() {
        return relMinElemArea;
    }

    public void setRelMinElemArea(double value) {
        relMinElemArea = value;
    }

    public double getRelLinkErrorThreshold() {
        return relLinkErrorThreshold;
    }

    public void setRelLinkErrorThreshold(double value) {
        relLinkErrorThreshold = value;
    }

    public double getRefinementMinimumArea() {
        return refinementMinimumArea;
    }

    public void setRefinementMinimumArea(double value) {
        refinementMinimumArea = value;
    }

    public double getRefinementRadianceErrorThreshold() {
        return refinementRadianceErrorThreshold;
    }

    public void setRefinementRadianceErrorThreshold(double value) {
        refinementRadianceErrorThreshold = value;
    }

    public double getRefinementPowerErrorThresholdNumerator() {
        return refinementPowerErrorThresholdNumerator;
    }

    public void setRefinementPowerErrorThresholdNumerator(double value) {
        refinementPowerErrorThresholdNumerator = value;
    }

    public double getRefinementMaxDirectPotential() {
        return refinementMaxDirectPotential;
    }

    public void setRefinementMaxDirectPotential(double value) {
        refinementMaxDirectPotential = value;
    }

    public GalerkinBasisType getBasisType() {
        return basisType;
    }

    public void setBasisType(GalerkinBasisType value) {
        basisType = value;
    }

    public GalerkinClusteringStrategy getClusteringStrategy() {
        return clusteringStrategy;
    }

    public void setClusteringStrategy(GalerkinClusteringStrategy value) {
        clusteringStrategy = value;
    }

    public ScratchVisibilityWorkspace getScratchVisibilityWorkspace() {
        return scratchVisibilityWorkspace;
    }

    public void setScratchVisibilityWorkspace(ScratchVisibilityWorkspace value) {
        scratchVisibilityWorkspace = value;
    }

    public int getScratchFrameBufferSize() {
        return scratchFrameBufferSize;
    }

    public void setScratchFrameBufferSize(int value) {
        scratchFrameBufferSize = value;
    }

    public long getLastClock() {
        return lastClock;
    }

    public void setLastClock(long value) {
        lastClock = value;
    }

    public double getCpuSeconds() {
        return cpuSeconds;
    }

    public void setCpuSeconds(double value) {
        cpuSeconds = value;
    }

    public ShaftCullStrategy getShaftCullStrategy() {
        return shaftCullStrategy;
    }

    public void setShaftCullStrategy(ShaftCullStrategy value) {
        shaftCullStrategy = value;
    }

    public FormFactorWorkspace getFormFactorWorkspace() {
        return formFactorWorkspace;
    }
}
