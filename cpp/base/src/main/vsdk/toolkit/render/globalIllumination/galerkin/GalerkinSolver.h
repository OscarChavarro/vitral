#ifndef __GALERKIN_SOLVER__
#define __GALERKIN_SOLVER__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinDirectPotentials.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/ResidentTransport.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"

/**
Facade of the hierarchical Galerkin radiosity solver [COHE1993] [SILL1995b]:
the whole solve for an application that has planar diffuse faces, whatever
its scene model. The application gives, as plain data and one interface:
- the faces (GalerkinFaceTable): geometry, diffuse reflectance, emittance,
  light source flag and twin of every face
- the geometry hierarchies (GalerkinGeometryTable): the cluster hierarchy and
  the scene hierarchy, with their bounding boxes and face intervals
- the radiometric summary (GalerkinRadiometry, or GalerkinRadiometry::fromFaces)
- a visibility query (GalerkinVisibilityQuery): which front face, if any,
  blocks a ray
- for an importance-driven solve, the direct potentials of the faces
and reads back the radiance of a face, or of a point of a face.

Use:
1. configure the solve through getState() (basis, iteration method,
   clustering, thresholds)
2. setFaces, setGeometries, setRadiometry, setVisibility (and
   setDirectPotentials when importance-driven)
3. initialize, then doStep until it returns true
4. getFaceRadiance, getDisplayRadiance or radianceAt; isRadianceChanged tells
   when the radiance changed since acknowledgeRadianceChange

The state is the solver's own, so several solvers may live in a process; the
element and interaction counters (GalerkinElement, Interaction) and the
memory pool of the clustered linking are still shared by all of them.

The tables, the visibility query and the direct potentials are borrowed: the
caller keeps them alive while the solver uses them.
*/
class GalerkinSolver final {
  private:
    // Every worker of a parallel solve reads the state all the time: a cache
    // line of padding on each side keeps data that other code writes (the
    // host's own members, neighbouring heap blocks) off its cache lines. False
    // sharing there cost 6 to 15% of the run time of the parallel Jacobi
    // scenes of the RenderPark corpus
    static constexpr int CACHE_LINE_BYTES = 64;
    char isolationBefore[CACHE_LINE_BYTES];
    GalerkinState state;
    char isolationAfter[CACHE_LINE_BYTES];
    /// OWN: deleted in `GalerkinSolver::deleteGatheringStrategy`.
    GatheringStrategy *gatheringStrategy; // Owned; chosen by initialize from the clustering option
    // The top-level nodes of the cluster and scene hierarchies, as occluder candidates
    GalerkinCandidateList clusterWorld;
    GalerkinCandidateList sceneWorld;
    /// OWN: deleted in `GalerkinSolver::deleteVisibilityWorkspace`.
    GalerkinVisibilityWorkspace *visibilityWorkspace; // Owned; the serial solver's
    /// OWN: deleted in `GalerkinSolver::deleteResidentTransport`.
    ResidentTransport *residentTransport; // Owned; null when the host transports the light
    // The direct potentials bound when the caller gives none: zero for every face
    GalerkinDirectPotentials noDirectPotentials;

    // Not copyable: declared, not defined
    GalerkinSolver(const GalerkinSolver &);
    GalerkinSolver &operator=(const GalerkinSolver &);

    void initializeFace(int faceIndex);
    void bindNoDirectPotentials();
    void buildWorlds();
    void destroyClusters();
    void deleteGatheringStrategy();
    void deleteVisibilityWorkspace();
    void deleteTopLevelElements();
    void updateCpuSeconds();

    void deleteResidentTransport();

  public:
    GalerkinSolver();
    ~GalerkinSolver();

    /**
    The state of the solve: its configuration (to be set before initialize,
    and the basis before the first top-level element) and, read only, its
    elements and statistics
    */
    /// BORROW (return): address of `state`; never deleted by the caller.
    GalerkinState *getState();
    /// BORROW (return): address of `state`; never deleted by the caller.
    const GalerkinState *getState() const;

    /** Binds the faces of the solve; the table is borrowed */
    /// BORROW: `facesRef`: kept in attribute `facesRef` (see its owner); never deleted here.
    void setFaces(const GalerkinFaceTable *facesRef);
    /// BORROW (return): result of `GalerkinState::getFaces`; never deleted by the caller.
    const GalerkinFaceTable *getFaces() const;

    /**
    Creates the top-level element of a face of the table, replacing (and
    deleting) the one it had. initialize creates the missing ones itself:
    this is for a host that adds faces one by one
    */
    void createTopLevelElement(int faceIndex);
    /** Deletes the top-level element of a face, if it has one */
    void destroyTopLevelElement(int faceIndex);

    /** Binds the geometry hierarchies, read by initialize; the table is borrowed */
    /// BORROW: `geometriesRef`: kept in attribute `geometriesRef` (see its owner); never deleted
    /// here.
    void setGeometries(const GalerkinGeometryTable *geometriesRef);

    /** The radiometric summary of the faces; may be updated between iterations */
    void setRadiometry(const GalerkinRadiometry &radiometry);

    /**
    The direct potentials of the faces of an importance-driven solve; the
    table is borrowed and may be rewritten between iterations. nullptr (the
    default) stands for a zero potential on every face
    */
    /// BORROW: `directPotentialsRef`: kept in attribute `directPotentialsRef` (see its owner);
    /// never deleted here.
    void setDirectPotentials(const GalerkinDirectPotentials *directPotentialsRef);

    /**
    Binds the visibility query (borrowed) and the workspace of the serial
    solver with it, which the solver owns: nullptr asks the query for a new
    one. The parallel Jacobi workers ask the query for their own
    */
    /// BORROW: `visibilityRef`: kept in attribute `visibilityRef` (see its owner); never deleted
    /// here.
    /// OWN: `serialWorkspace`: ownership passes to this solver; deleted in
    /// `deleteVisibilityWorkspace`, or at once when there is no visibility query.
    void setVisibility(const GalerkinVisibilityQuery *visibilityRef, GalerkinVisibilityWorkspace *serialWorkspace);

    /**
    Gives the links of the refinement (their visibility, form factors and
    errors) to a queued evaluator, such as the one of a device, that has no
    elements yet; nullptr gives them back to the threads of the host. It must
    know the same faces. The iterations are then the ones of the parallel
    Jacobi, with one thread for JACOBI, and give its result when the
    evaluations are the same
    */
    /// BORROW: `linkEvaluatorRef`: kept in the state (see its owner); never deleted here.
    void setLinkEvaluator(QueuedLinkEvaluator *linkEvaluatorRef);

    /**
    Gives the light transport too to a processor that keeps the links and the
    radiance (a device), and works with the queued evaluator of setLinkEvaluator;
    nullptr gives it back to the host. It is new, as the evaluator, and set
    before the first iteration. The result is the one of the host when its
    arithmetic is
    @param readsEachIteration whether each iteration ends with the radiance in
    the elements of the host. Otherwise the host has it only after readSolution
    */
    /// BORROW: `lightTransportRef`: kept in attribute `residentTransport`; must outlive the solve;
    /// never deleted here.
    void setLightTransport(QueuedLightTransport *lightTransportRef, bool readsEachIteration);

    /**
    Whether the elements of the host do not have the radiance of the last
    iteration: the methods below that give radiance give an old one
    */
    bool isSolutionOnDevice() const;

    /** Brings the radiance to the elements of the host, when it is not there */
    void readSolution();

    /**
    Whether the configuration of the state can use a queued evaluator: Jacobi
    iterations over isotropic clusters, without shaft culling, importance nor
    multi-resolution visibility. A step of other one with an evaluator is a
    fatal error
    */
    bool canUseLinkEvaluator() const;

    /**
    Prepares the solve over the bound inputs: the initial radiance (and
    potential) of every face, the cluster hierarchy and the occluder
    candidates. Creates the top-level elements still missing, in face table
    order, and chooses the gathering strategy
    */
    void initialize();

    /**
    One iteration. directPotentialsUpdated tells that the direct potentials
    changed since the previous iteration (an importance-driven solve with a
    new camera, or its first iteration). Returns true when the solve
    converged, or was not initialized
    */
    bool doStep(bool directPotentialsUpdated, double epsilon);

    /**
    Releases what initialize built (the clusters, the occluder candidates and
    the visibility workspace); the top-level elements stay until the solver
    is destroyed or destroyTopLevelElement
    */
    void terminate();

    int getIterationNumber() const;
    double getCpuSeconds() const;

    /** True when the radiance of the faces changed since acknowledgeRadianceChange */
    bool isRadianceChanged() const;
    void acknowledgeRadianceChange();

    /** The top-level element of a face, or nullptr */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    const GalerkinElement *getTopLevelElement(int faceIndex) const;
    /** The top cluster of the solve, or nullptr without clusters */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    const GalerkinElement *getTopCluster() const;

    /** Average radiance of a face (its top-level element) */
    ColorRgb getFaceRadiance(int faceIndex) const;

    /**
    Average radiance of a face as shown: with the ambient radiance reflected
    by the face when the ambient option is on (for display only)
    */
    ColorRgb getDisplayRadiance(int faceIndex) const;

    /**
    Radiance at the point of parameters (u, v) of the face (the bi-linear
    parameters of a quadrilateral, the barycentric ones of a triangle, see
    PlanarFace), from the basis of the leaf element holding it, with the
    reflected ambient radiance when the ambient option is on
    */
    ColorRgb radianceAt(int faceIndex, double u, double v) const;
};

#endif
