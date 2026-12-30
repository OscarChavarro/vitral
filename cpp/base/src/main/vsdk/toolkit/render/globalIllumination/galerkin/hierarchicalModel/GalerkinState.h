#ifndef __GALERKIN_STATE__
#define __GALERKIN_STATE__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/BoxCubatureRule.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinBasisType.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinClusteringStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElementTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkListTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinErrorNorm.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinIterationMethod.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinShaftCullMode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftCullStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinDirectPotentials.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterMaximumRadiance.h"

class ScratchVisibilityWorkspace;

class QueuedLinkEvaluator;
class ResidentTransport;

class GalerkinState {
  private:
    // The faces of the scene, the input of the solve (not owned)
    /// BORROW: table of the host; must outlive the solve; never deleted here.
    const GalerkinFaceTable *facesRef;
    // The geometry hierarchies over the faces, the input of the solve (not owned)
    /// BORROW: table of the host; must outlive the solve; never deleted here.
    const GalerkinGeometryTable *geometriesRef;
    // The occluder candidates of a visibility test against the whole scene:
    // the top-level nodes of the cluster hierarchy and of the scene hierarchy
    // (not owned)
    /// BORROW: candidate list of the `GalerkinSolver` that owns this state; never deleted here.
    const GalerkinCandidateList *clusterWorldRef;
    /// BORROW: candidate list of the `GalerkinSolver` that owns this state; never deleted here.
    const GalerkinCandidateList *sceneWorldRef;
    // The host's visibility query, and the workspace of the serial solver
    // with it (not owned)
    /// BORROW: visibility query of the host; must outlive the solve; never deleted here.
    const GalerkinVisibilityQuery *visibilityRef;
    /// BORROW: owned by the `GalerkinSolver`; deleted in
    /// `GalerkinSolver::deleteVisibilityWorkspace`.
    GalerkinVisibilityWorkspace *visibilityWorkspaceRef;
    // The one that computes the links of the refinement in waves, or null for
    // the threads of the host
    /// BORROW: evaluator of the host; must outlive the solve; never deleted here.
    QueuedLinkEvaluator *linkEvaluatorRef;
    // Keeps the links and the radiance of a solve elsewhere (a device); null
    // when the host transports the light
    /// BORROW: transport of the solver, which owns it; never deleted here.
    ResidentTransport *residentTransportRef;
    // The top-level (surface) element of each face, by face index: an owned
    // array of numberOfTopLevelElements entries (null for a face without
    // element), grown by setTopLevelElement
    /// OWN: array deleted when it grows and in the destructor; its elements are deleted by
    /// `GalerkinState::deleteTopLevelElement`, also called by the destructor.
    GalerkinElement **topLevelElements;
    int numberOfTopLevelElements;
    // The cluster element of each node of the cluster hierarchy, by node index
    // (null for the nodes of the scene hierarchy)
    /// ARENA: cluster of the tree of the top cluster; deleted by
    /// `ClusterCreationStrategy::destroyClusterHierarchy`.
    java::ArrayList<GalerkinElement *> clusterElements;
    /// OWN: deleted in `GalerkinState::prepareElements`, `GalerkinState::~GalerkinState`.
    GalerkinElementTable *elements;
    /// OWN: deleted in `GalerkinState::prepareElements`, `GalerkinState::~GalerkinState`.
    GalerkinLinkListTable *linkLists;
    /// OWN: deleted in `GalerkinState::prepareElements`, `GalerkinState::prepareLinks`,
    /// `GalerkinState::~GalerkinState`.
    GalerkinLinkTable *links;
    // During the refinement of a Jacobi iteration; empty the rest of the time
    ClusterMaximumRadiance clusterMaximumRadiance;
    // The radiometric summary of the faces, an input of the solve
    GalerkinRadiometry radiometry;
    // The direct potentials of the faces, an input of the solve (not owned)
    /// BORROW: table of the host, or `noDirectPotentials` of the solver; never deleted here.
    const GalerkinDirectPotentials *directPotentialsRef;
    // The output of the solve: set by an iteration that changed the radiance
    // of the faces, cleared by the host once it has read the new radiance
    bool radianceChanged;
    RenderRayStatistics shadowStatistics;
    static constexpr int MINIMUM_TOP_LEVEL_CAPACITY = 64;
    static constexpr bool DEFAULT_GAL_HIERARCHICAL = true;
    static constexpr GalerkinIterationMethod DEFAULT_GAL_ITERATION_METHOD = GalerkinIterationMethod::JACOBI;
    static constexpr double DEFAULT_GAL_REL_MIN_ELEM_AREA = 1e-6;
    static constexpr double DEFAULT_GAL_REL_LINK_ERROR_THRESHOLD = 1e-5;
    static constexpr bool DEFAULT_GAL_IMPORTANCE_DRIVEN = false;
    static constexpr bool DEFAULT_GAL_CLUSTERED = true;
    static constexpr bool DEFAULT_GAL_LAZY_LINKING = true;
    static constexpr bool DEFAULT_GAL_AMBIENT_RADIANCE = false;
    static constexpr CubatureDegree DEFAULT_GAL_RCV_CUBATURE_DEGREE = CubatureDegree::DEGREE_5;
    static constexpr CubatureFamily DEFAULT_GAL_RCV_CUBATURE_FAMILY = CubatureFamily::NON_PRODUCT;
    static constexpr CubatureDegree DEFAULT_GAL_SRC_CUBATURE_DEGREE = CubatureDegree::DEGREE_4;
    static constexpr CubatureFamily DEFAULT_GAL_SRC_CUBATURE_FAMILY = CubatureFamily::NON_PRODUCT;
    static constexpr GalerkinClusteringStrategy DEFAULT_GAL_CLUSTERING_STRATEGY = GalerkinClusteringStrategy::ISOTROPIC;
    static constexpr GalerkinShaftCullMode DEFAULT_GAL_SHAFT_CULL_MODE = GalerkinShaftCullMode::NEVER_DO_SHAFT_CULLING;
    static constexpr GalerkinErrorNorm DEFAULT_GAL_ERROR_NORM = GalerkinErrorNorm::POWER_ERROR;
    static constexpr GalerkinBasisType DEFAULT_GAL_BASIS_TYPE = GalerkinBasisType::GALERKIN_LINEAR;
    static constexpr bool DEFAULT_GAL_CONSTANT_RADIANCE = false;
    static constexpr bool DEFAULT_GAL_EXACT_VISIBILITY = true;
    static constexpr bool DEFAULT_GAL_MULTI_RESOLUTION_VISIBILITY = false;
    static constexpr int DEFAULT_GAL_SCRATCH_FRAME_BUFFER_SIDE_SIZE_IN_PIXELS = 200;
    static constexpr ShaftCullStrategy DEFAULT_GAL_SHAFT_CULL_STRATEGY = ShaftCullStrategy::OVERLAP_OPEN;
    static constexpr int DEFAULT_GAL_ITERATION_NOT_INITIALIZED = -1;

    // Cubature rules for computing form factors: receiver and source rules
    // per patch shape, and the rule over the bounding box of a cluster
    const TriangleCubatureRule receiverTriangleCubatureRule;
    const QuadrilateralCubatureRule receiverQuadCubatureRule;
    const TriangleCubatureRule sourceTriangleCubatureRule;
    const QuadrilateralCubatureRule sourceQuadCubatureRule;
    const BoxCubatureRule clusterRule;

    // Not copyable: declared, not defined
    GalerkinState(const GalerkinState &);
    GalerkinState &operator=(const GalerkinState &);

  private:
    int iterationNumber;
    bool hierarchical; // Set true for hierarchical refinement
    int importanceDriven; // Set true for potential-driven comp
    int clustered; // Set true for clustering
    GalerkinIterationMethod galerkinIterationMethod; // How to solve the resulting linear set
    int numberOfThreads; // Threads of PARALLEL_JACOBI; 0 for one per online processor
    int lazyLinking; // Set true for lazy linking
    int exactVisibility; // For more exact treatment of visibility
    int multiResolutionVisibility; // For multi-resolution visibility determination
    int useConstantRadiance; // Set true for constant radiance initialization
    int useAmbientRadiance; // Ambient radiance (for visualisation only)
    ColorRgb constantRadiance;
    ColorRgb ambientRadiance;
    GalerkinShaftCullMode shaftCullMode; // When to do shaft culling

    // Global variables concerning clustering
    /// OWN: root of the cluster tree; deleted by `GalerkinState::deleteClusters`, also called by the
    /// destructor.
    GalerkinElement *topCluster; // Top level cluster containing the whole scene

    // Parameters that control accuracy
    GalerkinErrorNorm errorNorm; // Control radiance or power error?
    double relMinElemArea; // Subdivision of elements that are smaller than the total
        // surface area of the scene times this number, will not be allowed
    double relLinkErrorThreshold;  // Relative to maximum self-emitted radiance
        // when controlling the radiance error and to the maximum
        // self-emitted power when controlling the power error
    double refinementMinimumArea;
    double refinementRadianceErrorThreshold;
    double refinementPowerErrorThresholdNumerator;
    double refinementMaxDirectPotential;

    GalerkinBasisType basisType; // Determines max. approximation order

    // Clustering strategy
    GalerkinClusteringStrategy clusteringStrategy;

    // Scratch offscreen renderer of the serial solver for the Z-visibility
    // clustering strategy (parallel Jacobi workers have their own)
    /// OWN: made by `ScratchVisibilityStrategy::scratchInit`; deleted by
    /// `GalerkinState::deleteScratchVisibilityWorkspace`, also called by the destructor.
    ScratchVisibilityWorkspace *scratchVisibilityWorkspace;
    int scratchFrameBufferSize;

    long long lastClock; // For CPU timing (nanoseconds)
    double cpuSeconds;

    ShaftCullStrategy shaftCullStrategy;

    // Form factor scratch owned by the solver
    /// OWN: deleted in `GalerkinState::~GalerkinState`.
    FormFactorWorkspace *formFactorWorkspace;

  public:

    GalerkinState();
    ~GalerkinState();

    /// BORROW (return): address of `receiverTriangleCubatureRule`; never deleted by the caller.
    const CubatureRule *getReceiverTriangleCubatureRule() const;
    /// BORROW (return): address of `receiverQuadCubatureRule`; never deleted by the caller.
    const CubatureRule *getReceiverQuadCubatureRule() const;
    /// BORROW (return): address of `sourceTriangleCubatureRule`; never deleted by the caller.
    const CubatureRule *getSourceTriangleCubatureRule() const;
    /// BORROW (return): address of `sourceQuadCubatureRule`; never deleted by the caller.
    const CubatureRule *getSourceQuadCubatureRule() const;
    /// BORROW (return): address of `clusterRule`; never deleted by the caller.
    const CubatureRule *getClusterRule() const;

    /** Jacobi iterations, serial or parallel: both gather with the radiance of the previous iteration */
    bool isJacobi() const;

    /** The faces of the solve, bound before any surface element is created */
    /// BORROW (return): attribute `facesRef`; never deleted by the caller.
    const GalerkinFaceTable *getFaces() const;
    /// BORROW: `inFacesRef`: kept in attribute `facesRef` (see its owner); never deleted here.
    void setFaces(const GalerkinFaceTable *inFacesRef);
    /** The geometry hierarchies of the solve, bound before the clusters are created */
    /// BORROW (return): attribute `geometriesRef`; never deleted by the caller.
    const GalerkinGeometryTable *getGeometries() const;
    /// BORROW: `inGeometriesRef`: kept in attribute `geometriesRef` (see its owner); never deleted
    /// here.
    void setGeometries(const GalerkinGeometryTable *inGeometriesRef);
    /** The top-level nodes of the cluster hierarchy, as occluder candidates */
    /// BORROW (return): attribute `clusterWorldRef`; never deleted by the caller.
    const GalerkinCandidateList *getClusterWorld() const;
    /** The top-level nodes of the scene hierarchy, as occluder candidates */
    /// BORROW (return): attribute `sceneWorldRef`; never deleted by the caller.
    const GalerkinCandidateList *getSceneWorld() const;
    /// BORROW: `inClusterWorldRef`: kept in attribute `clusterWorldRef` (see its owner); never
    /// deleted here.
    /// BORROW: `inSceneWorldRef`: kept in attribute `sceneWorldRef` (see its owner); never deleted
    /// here.
    void setWorlds(const GalerkinCandidateList *inClusterWorldRef, const GalerkinCandidateList *inSceneWorldRef);
    /** The host's visibility query, bound before the first iteration */
    /// BORROW (return): attribute `visibilityRef`; never deleted by the caller.
    const GalerkinVisibilityQuery *getVisibility() const;
    /** The one that computes the links of the Jacobi iterations, or null: see GalerkinSolver */
    /// BORROW (return): attribute `linkEvaluatorRef`; never deleted by the caller.
    QueuedLinkEvaluator *getLinkEvaluator() const;
    /// BORROW: `inLinkEvaluatorRef`: kept in attribute `linkEvaluatorRef` (see its owner);
    /// never deleted here.
    void setLinkEvaluator(QueuedLinkEvaluator *inLinkEvaluatorRef);
    /// BORROW (return): attribute `residentTransportRef`; never deleted by the caller.
    ResidentTransport *getResidentTransport() const;
    /// BORROW: `inResidentTransportRef`: kept in attribute `residentTransportRef` (see its owner);
    /// never deleted here.
    void setResidentTransport(ResidentTransport *inResidentTransportRef);
    /** The workspace of the visibility query for the serial solver */
    /// BORROW (return): attribute `visibilityWorkspaceRef`; never deleted by the caller.
    GalerkinVisibilityWorkspace *getVisibilityWorkspace() const;
    /// BORROW: `inVisibilityRef`: kept in attribute `visibilityRef` (see its owner); never deleted
    /// here.
    /// BORROW: `inVisibilityWorkspaceRef`: kept in attribute `visibilityWorkspaceRef` (see its
    /// owner); never deleted here.
    void setVisibility(const GalerkinVisibilityQuery *inVisibilityRef, GalerkinVisibilityWorkspace *inVisibilityWorkspaceRef);

    /** Top-level element of a face, without checks (hot path) */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *topLevelElement(int faceIndex) const;
    /** Top-level element of a face, or nullptr when the face has none */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *topLevelElementOrNull(int faceIndex) const;
    /// OWN: `element`: ownership passes to `topLevelElements`; deleted by
    /// `GalerkinState::deleteTopLevelElement`.
    void setTopLevelElement(int faceIndex, GalerkinElement *element);
    /**
    Deletes the top-level element of a face, if there is one, with its regular
    sub-elements. When a cluster lists it, all the clusters are deleted first.
    */
    void deleteTopLevelElement(int faceIndex);
    /** Size of the top-level element array: faces from 0 to this number minus one may have one */
    int getNumberOfTopLevelElements() const;
    /** Cluster element of a node of the cluster hierarchy, or nullptr */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *clusterElement(int node) const;
    /// ARENA: `elementRef`: cluster of the tree of the top cluster; deleted by
    /// `ClusterCreationStrategy::destroyClusterHierarchy`.
    void setClusterElement(int node, GalerkinElement *elementRef);
    /** Forgets the cluster elements (it does not delete them) */
    void clearClusterElements();
    /** Deletes the cluster hierarchy, not the surface elements it lists */
    void deleteClusters();
    void deleteScratchVisibilityWorkspace();

    /**
    The scene's radiometric summary and direct potentials, bound when the
    method is initialized (null before): the refinement takes its thresholds
    and its potential error references from them
    */
    const GalerkinRadiometry &getRadiometry() const;
    void setRadiometry(const GalerkinRadiometry &inRadiometry);
    /// BORROW (return): attribute `directPotentialsRef`; never deleted by the caller.
    const GalerkinDirectPotentials *getDirectPotentials() const;
    /// BORROW: `inDirectPotentialsRef`: kept in attribute `directPotentialsRef` (see its owner);
    /// never deleted here.
    void setDirectPotentials(const GalerkinDirectPotentials *inDirectPotentialsRef);
    /** Whether an iteration changed the radiance of the faces since the host last read it */
    bool isRadianceChanged() const;
    void setRadianceChanged(bool inRadianceChanged);

    /**
    The maximum radiance of the clusters while a Jacobi iteration refines, and
    empty otherwise
    */
    const ClusterMaximumRadiance &getClusterMaximumRadiance() const { return clusterMaximumRadiance; }
    ClusterMaximumRadiance &getClusterMaximumRadiance() { return clusterMaximumRadiance; }

    /** Shadow rays of the solve, with the ones the shadow cache answered */
    /// BORROW (return): address of `shadowStatistics`; never deleted by the caller.
    RenderRayStatistics *getShadowStatistics();
    /// BORROW (return): address of `shadowStatistics`; never deleted by the caller.
    const RenderRayStatistics *getShadowStatistics() const;

    /**
    Creates the element table of the solve, with the radiance coefficients
    per element of the largest basis of the basis type, and the link list
    table, if they do not exist yet; called before an element is created. A
    table of another basis is replaced when it has no elements (with the link
    list table and the link table), and is an error otherwise
    */
    /// BORROW (return): attribute `elements`; never deleted by the caller.
    GalerkinElementTable *prepareElements();

    /** The element table of the solve (see prepareElements) */
    /// BORROW (return): attribute `elements`; never deleted by the caller.
    GalerkinElementTable *getElements() const;

    /** The link lists of the elements of the solve, created with the element table (see prepareElements) */
    /// BORROW (return): attribute `linkLists`; never deleted by the caller.
    GalerkinLinkListTable *getLinkLists() const;

    /**
    Creates the link table of the solve, with the coefficients per link of
    the basis type, over the element table (prepareElements); called when the
    method is initialized, before any link exists (a table of the same basis
    over the same element table is kept)
    */
    void prepareLinks();

    /** The link table of the solve (see prepareLinks) */
    /// BORROW (return): attribute `links`; never deleted by the caller.
    GalerkinLinkTable *getLinks() const;

    /** Coefficients of the largest basis of the type */
    static int basisSizeOf(GalerkinBasisType type);

    /** Coefficients of a link between two elements of the largest basis of the type */
    static int coefficientsPerLink(GalerkinBasisType type);

    int getIterationNumber() const { return iterationNumber; }
    void setIterationNumber(int value) { iterationNumber = value; }
    bool isHierarchical() const { return hierarchical; }
    void setHierarchical(bool value) { hierarchical = value; }
    int getImportanceDriven() const { return importanceDriven; }
    void setImportanceDriven(int value) { importanceDriven = value; }
    int getClustered() const { return clustered; }
    void setClustered(int value) { clustered = value; }
    GalerkinIterationMethod getGalerkinIterationMethod() const { return galerkinIterationMethod; }
    void setGalerkinIterationMethod(GalerkinIterationMethod value) { galerkinIterationMethod = value; }
    int getNumberOfThreads() const { return numberOfThreads; }
    void setNumberOfThreads(int value) { numberOfThreads = value; }
    int getLazyLinking() const { return lazyLinking; }
    void setLazyLinking(int value) { lazyLinking = value; }
    int getExactVisibility() const { return exactVisibility; }
    void setExactVisibility(int value) { exactVisibility = value; }
    int getMultiResolutionVisibility() const { return multiResolutionVisibility; }
    void setMultiResolutionVisibility(int value) { multiResolutionVisibility = value; }
    int getUseConstantRadiance() const { return useConstantRadiance; }
    void setUseConstantRadiance(int value) { useConstantRadiance = value; }
    int getUseAmbientRadiance() const { return useAmbientRadiance; }
    void setUseAmbientRadiance(int value) { useAmbientRadiance = value; }
    const ColorRgb &getConstantRadiance() const { return constantRadiance; }
    void setConstantRadiance(const ColorRgb &value) { constantRadiance = value; }
    const ColorRgb &getAmbientRadiance() const { return ambientRadiance; }
    void setAmbientRadiance(const ColorRgb &value) { ambientRadiance = value; }
    GalerkinShaftCullMode getShaftCullMode() const { return shaftCullMode; }
    void setShaftCullMode(GalerkinShaftCullMode value) { shaftCullMode = value; }
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *getTopCluster() const { return topCluster; }
    /// OWN: `value`: ownership passes to this state; deleted by `GalerkinState::deleteClusters`.
    void setTopCluster(GalerkinElement *value) { topCluster = value; }
    GalerkinErrorNorm getErrorNorm() const { return errorNorm; }
    void setErrorNorm(GalerkinErrorNorm value) { errorNorm = value; }
    double getRelMinElemArea() const { return relMinElemArea; }
    void setRelMinElemArea(double value) { relMinElemArea = value; }
    double getRelLinkErrorThreshold() const { return relLinkErrorThreshold; }
    void setRelLinkErrorThreshold(double value) { relLinkErrorThreshold = value; }
    double getRefinementMinimumArea() const { return refinementMinimumArea; }
    void setRefinementMinimumArea(double value) { refinementMinimumArea = value; }
    double getRefinementRadianceErrorThreshold() const { return refinementRadianceErrorThreshold; }
    void setRefinementRadianceErrorThreshold(double value) { refinementRadianceErrorThreshold = value; }
    double getRefinementPowerErrorThresholdNumerator() const { return refinementPowerErrorThresholdNumerator; }
    void setRefinementPowerErrorThresholdNumerator(double value) { refinementPowerErrorThresholdNumerator = value; }
    double getRefinementMaxDirectPotential() const { return refinementMaxDirectPotential; }
    void setRefinementMaxDirectPotential(double value) { refinementMaxDirectPotential = value; }
    GalerkinBasisType getBasisType() const { return basisType; }
    void setBasisType(GalerkinBasisType value) { basisType = value; }
    GalerkinClusteringStrategy getClusteringStrategy() const { return clusteringStrategy; }
    void setClusteringStrategy(GalerkinClusteringStrategy value) { clusteringStrategy = value; }
    /// BORROW (return): attribute `scratchVisibilityWorkspace`; never deleted by the caller.
    ScratchVisibilityWorkspace *getScratchVisibilityWorkspace() const { return scratchVisibilityWorkspace; }
    /// OWN: `value`: ownership passes to this state; deleted by
    /// `GalerkinState::deleteScratchVisibilityWorkspace`.
    void setScratchVisibilityWorkspace(ScratchVisibilityWorkspace *value) { scratchVisibilityWorkspace = value; }
    int getScratchFrameBufferSize() const { return scratchFrameBufferSize; }
    void setScratchFrameBufferSize(int value) { scratchFrameBufferSize = value; }
    long long getLastClock() const { return lastClock; }
    void setLastClock(long long value) { lastClock = value; }
    double getCpuSeconds() const { return cpuSeconds; }
    void setCpuSeconds(double value) { cpuSeconds = value; }
    ShaftCullStrategy getShaftCullStrategy() const { return shaftCullStrategy; }
    void setShaftCullStrategy(ShaftCullStrategy value) { shaftCullStrategy = value; }
    /// BORROW (return): attribute `formFactorWorkspace`; never deleted by the caller.
    FormFactorWorkspace *getFormFactorWorkspace() const { return formFactorWorkspace; }
};

inline const GalerkinRadiometry &
GalerkinState::getRadiometry() const {
    return radiometry;
}

inline void
GalerkinState::setRadiometry(const GalerkinRadiometry &inRadiometry) {
    radiometry = inRadiometry;
}

inline const GalerkinDirectPotentials *
GalerkinState::getDirectPotentials() const {
    return directPotentialsRef;
}

inline void
GalerkinState::setDirectPotentials(const GalerkinDirectPotentials *inDirectPotentialsRef) {
    directPotentialsRef = inDirectPotentialsRef;
}

inline bool
GalerkinState::isRadianceChanged() const {
    return radianceChanged;
}

inline void
GalerkinState::setRadianceChanged(const bool inRadianceChanged) {
    radianceChanged = inRadianceChanged;
}

inline RenderRayStatistics *
GalerkinState::getShadowStatistics() {
    return &shadowStatistics;
}

inline const RenderRayStatistics *
GalerkinState::getShadowStatistics() const {
    return &shadowStatistics;
}

inline GalerkinElementTable *
GalerkinState::getElements() const {
    return elements;
}

inline GalerkinLinkListTable *
GalerkinState::getLinkLists() const {
    return linkLists;
}

inline GalerkinLinkTable *
GalerkinState::getLinks() const {
    return links;
}

inline const GalerkinFaceTable *
GalerkinState::getFaces() const {
    return facesRef;
}

inline void
GalerkinState::setFaces(const GalerkinFaceTable *inFacesRef) {
    facesRef = inFacesRef;
}

inline const GalerkinVisibilityQuery *
GalerkinState::getVisibility() const {
    return visibilityRef;
}

inline QueuedLinkEvaluator *
GalerkinState::getLinkEvaluator() const {
    return linkEvaluatorRef;
}

inline void
GalerkinState::setLinkEvaluator(QueuedLinkEvaluator *inLinkEvaluatorRef) {
    linkEvaluatorRef = inLinkEvaluatorRef;
}

inline ResidentTransport *
GalerkinState::getResidentTransport() const {
    return residentTransportRef;
}

inline void
GalerkinState::setResidentTransport(ResidentTransport *inResidentTransportRef) {
    residentTransportRef = inResidentTransportRef;
}

inline GalerkinVisibilityWorkspace *
GalerkinState::getVisibilityWorkspace() const {
    return visibilityWorkspaceRef;
}

inline void
GalerkinState::setVisibility(const GalerkinVisibilityQuery *inVisibilityRef, GalerkinVisibilityWorkspace *inVisibilityWorkspaceRef) {
    visibilityRef = inVisibilityRef;
    visibilityWorkspaceRef = inVisibilityWorkspaceRef;
}

inline const GalerkinGeometryTable *
GalerkinState::getGeometries() const {
    return geometriesRef;
}

inline void
GalerkinState::setGeometries(const GalerkinGeometryTable *inGeometriesRef) {
    geometriesRef = inGeometriesRef;
}

inline const GalerkinCandidateList *
GalerkinState::getClusterWorld() const {
    return clusterWorldRef;
}

inline const GalerkinCandidateList *
GalerkinState::getSceneWorld() const {
    return sceneWorldRef;
}

inline void
GalerkinState::setWorlds(const GalerkinCandidateList *inClusterWorldRef, const GalerkinCandidateList *inSceneWorldRef) {
    clusterWorldRef = inClusterWorldRef;
    sceneWorldRef = inSceneWorldRef;
}

inline GalerkinElement *
GalerkinState::topLevelElement(const int faceIndex) const {
    return topLevelElements[faceIndex];
}

inline int
GalerkinState::getNumberOfTopLevelElements() const {
    return numberOfTopLevelElements;
}

inline GalerkinElement *
GalerkinState::topLevelElementOrNull(const int faceIndex) const {
    if ( faceIndex < 0 || faceIndex >= numberOfTopLevelElements ) {
        return nullptr;
    }
    return topLevelElements[faceIndex];
}

/**
Link at the index of the list of the element (defined here, where both
classes are complete)
*/
inline const PlanarFace &
GalerkinElement::getFace() const {
    return galerkinStateRef->getFaces()->getFace(faceIndex);
}

inline const AxisAlignedBoundingBox &
GalerkinElement::getClusterBounds() const {
    return galerkinStateRef->getGeometries()->getBounds(node);
}

inline Interaction *
GalerkinElement::getInteraction(int index) const {
    return galerkinStateRef->getLinks()->getLink(linkListsRef->get(number, index));
}

inline bool
GalerkinState::isJacobi() const {
    return galerkinIterationMethod == GalerkinIterationMethod::JACOBI
        || galerkinIterationMethod == GalerkinIterationMethod::PARALLEL_JACOBI;
}

inline const CubatureRule *
GalerkinState::getReceiverTriangleCubatureRule() const {
    return &receiverTriangleCubatureRule;
}

inline const CubatureRule *
GalerkinState::getReceiverQuadCubatureRule() const {
    return &receiverQuadCubatureRule;
}

inline const CubatureRule *
GalerkinState::getSourceTriangleCubatureRule() const {
    return &sourceTriangleCubatureRule;
}

inline const CubatureRule *
GalerkinState::getSourceQuadCubatureRule() const {
    return &sourceQuadCubatureRule;
}

inline const CubatureRule *
GalerkinState::getClusterRule() const {
    return &clusterRule;
}

#endif
