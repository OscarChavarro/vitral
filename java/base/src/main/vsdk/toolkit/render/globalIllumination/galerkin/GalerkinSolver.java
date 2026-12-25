package vsdk.toolkit.render.globalIllumination.galerkin;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.render.globalIllumination.galerkin.clustering.ClusterCreationStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.clustering.ScratchVisibilityStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinClusteringStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinDirectPotentials;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRadiometry;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinCandidateList;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;

/**
Facade of the hierarchical Galerkin radiosity solver [COHE1993] [SILL1995b]:
the whole solve for an application that has planar diffuse faces, whatever
its scene model. The application gives, as plain data and one interface:
- the faces (GalerkinFaceTable): geometry, diffuse reflectance, emittance,
  light source flag and twin of every face
- the geometry hierarchies (GalerkinGeometryTable): the cluster hierarchy and
  the scene hierarchy, with their bounding boxes and face intervals
- the radiometric summary (GalerkinRadiometry, or GalerkinRadiometry.fromFaces)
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

Java adaptation: destroy() is the counterpart of the C++ destructor; the
cache line padding the C++ solver keeps around its state has no Java
counterpart.
*/
public final class GalerkinSolver {
    private final GalerkinState state;
    private GatheringStrategy gatheringStrategy; // Chosen by initialize from the clustering option
    // The top-level nodes of the cluster and scene hierarchies, as occluder candidates
    private final GalerkinCandidateList clusterWorld;
    private final GalerkinCandidateList sceneWorld;
    private GalerkinVisibilityWorkspace visibilityWorkspace; // The serial solver's
    // The direct potentials bound when the caller gives none: zero for every face
    private final GalerkinDirectPotentials noDirectPotentials;

    public GalerkinSolver() {
        state = new GalerkinState();
        gatheringStrategy = null;
        clusterWorld = new GalerkinCandidateList();
        sceneWorld = new GalerkinCandidateList();
        visibilityWorkspace = null;
        noDirectPotentials = new GalerkinDirectPotentials();
    }

    /**
    Releases the solve: the counterpart of the C++ destructor
    */
    public void destroy() {
        if ( state.getClusteringStrategy() == GalerkinClusteringStrategy.Z_VISIBILITY ) {
            ScratchVisibilityStrategy.scratchTerminate(state);
        }
        destroyClusters();
        deleteTopLevelElements();
        deleteGatheringStrategy();
        state.setFaces(null);
        state.setGeometries(null);
        state.setWorlds(null, null);
        state.setDirectPotentials(null);
        deleteVisibilityWorkspace();
    }

    /**
    The state of the solve: its configuration (to be set before initialize,
    and the basis before the first top-level element) and, read only, its
    elements and statistics
    */
    public GalerkinState getState() {
        return state;
    }

    /** Binds the faces of the solve; the table is borrowed */
    public void setFaces(GalerkinFaceTable faces) {
        state.setFaces(faces);
    }

    public GalerkinFaceTable getFaces() {
        return state.getFaces();
    }

    /**
    Creates the top-level element of a face of the table, replacing (and
    deleting) the one it had. initialize creates the missing ones itself:
    this is for a host that adds faces one by one
    */
    public void createTopLevelElement(int faceIndex) {
        destroyTopLevelElement(faceIndex);
        state.setTopLevelElement(faceIndex, GalerkinElement.createTopLevel(state, faceIndex));
    }

    /** Deletes the top-level element of a face, if it has one */
    public void destroyTopLevelElement(int faceIndex) {
        if ( faceIndex < 0 || faceIndex >= state.getNumberOfTopLevelElements() ) {
            return;
        }
        GalerkinElement element = state.topLevelElementOrNull(faceIndex);
        if ( element != null ) {
            state.setTopLevelElement(faceIndex, null);
            element.destroy();
        }
    }

    /**
    Deletes the top-level elements still kept in the state, with their regular
    sub-elements
    */
    private void deleteTopLevelElements() {
        for ( int i = 0; i < state.getNumberOfTopLevelElements(); i++ ) {
            destroyTopLevelElement(i);
        }
    }

    /** Binds the geometry hierarchies, read by initialize; the table is borrowed */
    public void setGeometries(GalerkinGeometryTable geometries) {
        state.setGeometries(geometries);
    }

    /** The radiometric summary of the faces; may be updated between iterations */
    public void setRadiometry(GalerkinRadiometry radiometry) {
        state.setRadiometry(radiometry);
    }

    /**
    The direct potentials of the faces of an importance-driven solve; the
    table is borrowed and may be rewritten between iterations. null (the
    default) stands for a zero potential on every face
    */
    public void setDirectPotentials(GalerkinDirectPotentials directPotentials) {
        if ( directPotentials == null ) {
            bindNoDirectPotentials();
        }
        else {
            state.setDirectPotentials(directPotentials);
        }
    }

    /**
    Binds the solver's own zero potentials, sized to the bound faces: the
    refinement reads the potentials of every solve, importance-driven or not
    */
    private void bindNoDirectPotentials() {
        final GalerkinFaceTable faces = state.getFaces();
        noDirectPotentials.setNumberOfFaces(faces != null ? faces.getNumberOfFaces() : 0);
        noDirectPotentials.setMaximums(0.0, 0.0);
        state.setDirectPotentials(noDirectPotentials);
    }

    /**
    Binds the visibility query (borrowed) and the workspace of the serial
    solver with it, which the solver owns: null asks the query for a new
    one. The parallel Jacobi workers ask the query for their own
    */
    public void setVisibility(GalerkinVisibilityQuery visibility, GalerkinVisibilityWorkspace serialWorkspace) {
        state.setVisibility(null, null);
        deleteVisibilityWorkspace();
        if ( visibility == null ) {
            return;
        }
        visibilityWorkspace = serialWorkspace != null ? serialWorkspace : visibility.newWorkspace();
        state.setVisibility(visibility, visibilityWorkspace);
    }

    private void deleteVisibilityWorkspace() {
        if ( state.getVisibilityWorkspace() == visibilityWorkspace ) {
            state.setVisibility(null, null);
        }
        visibilityWorkspace = null;
    }

    private void deleteGatheringStrategy() {
        gatheringStrategy = null;
    }

    /**
    The initial radiance of a face: its self-emitted radiance, or nothing on top
    of the constant radiance of the constant radiance initialisation (Neumann et
    al., "The Constant Radiosity Step", Eurographics Rendering Workshop 1995,
    p. 336-344); the un-shot radiance of a shooting solve; the direct potential
    of an importance-driven one
    */
    private void initializeFace(int faceIndex) {
        GalerkinElement element = state.topLevelElement(faceIndex);
        final boolean shooting = state.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL;
        if ( state.getUseConstantRadiance() != 0 ) {
            if ( shooting ) {
                element.getUnShotRadiance()[0].set(element.getRadiance()[0].subtract(state.getConstantRadiance()));
            }
        }
        else {
            element.getRadiance()[0].set(element.getEd());
            if ( shooting ) {
                element.getUnShotRadiance()[0].set(element.getRadiance()[0]);
            }
        }

        if ( state.getImportanceDriven() != 0 ) {
            final double potential = state.getDirectPotentials().get(faceIndex);
            switch ( state.getGalerkinIterationMethod() ) {
                case GAUSS_SEIDEL:
                case JACOBI:
                case PARALLEL_JACOBI:
                    element.setPotential(potential);
                    break;
                case SOUTH_WELL:
                    element.setPotential(potential);
                    element.setUnShotPotential(potential);
                    break;
                default:
                    Logger.reportMessage(this, Logger.FATAL_ERROR, "initializeFace", "Invalid iteration method");
            }
        }
    }

    /**
    The occluder candidates: the top-level nodes of the cluster hierarchy and of
    the scene hierarchy of the geometry table
    */
    private void buildWorlds() {
        clusterWorld.clear();
        sceneWorld.clear();
        final GalerkinGeometryTable geometries = state.getGeometries();
        if ( geometries != null ) {
            final ArrayList<Integer> clusterNodes = geometries.getClusterWorld();
            for ( int i = 0; i < clusterNodes.size(); i++ ) {
                clusterWorld.addNode(clusterNodes.get(i));
            }
            final ArrayList<Integer> sceneNodes = geometries.getSceneWorld();
            for ( int i = 0; i < sceneNodes.size(); i++ ) {
                sceneWorld.addNode(sceneNodes.get(i));
            }
        }
        state.setWorlds(clusterWorld, sceneWorld);
    }

    private void destroyClusters() {
        if ( state.getTopCluster() != null ) {
            // The whole cluster hierarchy, the top cluster included (not its surface elements)
            ClusterCreationStrategy.destroyClusterHierarchy(state.getTopCluster());
            state.setTopCluster(null);
        }
        state.clearClusterElements();
    }

    /**
    Prepares the solve over the bound inputs: the initial radiance (and
    potential) of every face, the cluster hierarchy and the occluder
    candidates. Creates the top-level elements still missing, in face table
    order, and chooses the gathering strategy
    */
    public void initialize() {
        final GalerkinFaceTable faces = state.getFaces();
        if ( faces == null || state.getVisibility() == null ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "initialize", "faces and visibility must be bound first");
            return;
        }

        if ( state.getDirectPotentials() == null || state.getDirectPotentials() == noDirectPotentials ) {
            bindNoDirectPotentials();
        }

        deleteGatheringStrategy();
        if ( state.getClustered() != 0 ) {
            gatheringStrategy = new GatheringClusteredStrategy();
        }
        else {
            gatheringStrategy = new GatheringSimpleStrategy();
        }

        state.setIterationNumber(0);
        state.setCpuSeconds(0.0);

        GalerkinElement.initializeBasis();
        state.prepareLinks();

        // Copies by value, as C++ (Java ColorRgb is immutable)
        final ColorRgb averageRadiance = state.getRadiometry().getEstimatedAverageRadiance();
        state.setConstantRadiance(new ColorRgb(averageRadiance.getR(), averageRadiance.getG(), averageRadiance.getB()));
        if ( state.getUseConstantRadiance() != 0 ) {
            state.setAmbientRadiance(new ColorRgb(0.0, 0.0, 0.0));
        }
        else {
            state.setAmbientRadiance(new ColorRgb(averageRadiance.getR(), averageRadiance.getG(), averageRadiance.getB()));
        }

        for ( int k = 0; k < faces.getNumberOfOrderedFaces(); k++ ) {
            final int face = faces.getFaceInOrder(k);
            if ( face >= state.getNumberOfTopLevelElements() || state.topLevelElementOrNull(face) == null ) {
                createTopLevelElement(face);
            }
            initializeFace(face);
        }

        destroyClusters();
        buildWorlds();
        final GalerkinGeometryTable geometries = state.getGeometries();
        state.setTopCluster(ClusterCreationStrategy.createClusterHierarchy(
            geometries != null ? geometries.getClusterRoot() : -1, state));

        // A scratch software renderer for the operations on clusters
        if ( state.getClusteringStrategy() == GalerkinClusteringStrategy.Z_VISIBILITY ) {
            ScratchVisibilityStrategy.scratchInit(state);
        }
    }

    private void updateCpuSeconds() {
        final long t = System.nanoTime();
        state.setCpuSeconds(state.getCpuSeconds() + ((double)(t - state.getLastClock()) / 1000000000.0));
        state.setLastClock(t);
    }

    /**
    One iteration. directPotentialsUpdated tells that the direct potentials
    changed since the previous iteration (an importance-driven solve with a
    new camera, or its first iteration). Returns true when the solve
    converged, or was not initialized
    */
    public boolean doStep(boolean directPotentialsUpdated, double epsilon) {
        if ( state.getIterationNumber() < 0 || gatheringStrategy == null ) {
            Logger.reportMessage(this, Logger.ERROR, "doStep", "solver not initialized");
            return true; // Done, don't continue!
        }

        state.setIterationNumber(state.getIterationNumber() + 1);
        state.setLastClock(System.nanoTime());

        boolean done = true;
        switch ( state.getGalerkinIterationMethod() ) {
            case JACOBI:
            case PARALLEL_JACOBI:
            case GAUSS_SEIDEL:
                done = gatheringStrategy.doGatheringIteration(state, directPotentialsUpdated, epsilon);
                break;
            case SOUTH_WELL:
                done = ShootingStrategy.doShootingStep(state, directPotentialsUpdated, epsilon);
                break;
            default:
                Logger.reportMessage(this, Logger.FATAL_ERROR, "doStep", "Invalid iteration method");
        }

        updateCpuSeconds();
        return done;
    }

    /**
    Releases what initialize built (the clusters, the occluder candidates and
    the visibility workspace); the top-level elements stay until the solver
    is destroyed or destroyTopLevelElement
    */
    public void terminate() {
        if ( state.getClusteringStrategy() == GalerkinClusteringStrategy.Z_VISIBILITY ) {
            ScratchVisibilityStrategy.scratchTerminate(state);
        }
        destroyClusters();
        clusterWorld.clear();
        sceneWorld.clear();
        state.setGeometries(null);
        state.setWorlds(null, null);
        deleteVisibilityWorkspace();
    }

    public int getIterationNumber() {
        return state.getIterationNumber();
    }

    public double getCpuSeconds() {
        return state.getCpuSeconds();
    }

    /** True when the radiance of the faces changed since acknowledgeRadianceChange */
    public boolean isRadianceChanged() {
        return state.isRadianceChanged();
    }

    public void acknowledgeRadianceChange() {
        state.setRadianceChanged(false);
    }

    /** The top-level element of a face, or null */
    public GalerkinElement getTopLevelElement(int faceIndex) {
        if ( faceIndex < 0 || faceIndex >= state.getNumberOfTopLevelElements() ) {
            return null;
        }
        return state.topLevelElementOrNull(faceIndex);
    }

    /** The top cluster of the solve, or null without clusters */
    public GalerkinElement getTopCluster() {
        return state.getTopCluster();
    }

    /** Average radiance of a face (its top-level element) */
    public ColorRgb getFaceRadiance(int faceIndex) {
        return state.topLevelElement(faceIndex).getRadiance()[0].toColorRgb();
    }

    /**
    Average radiance of a face as shown: with the ambient radiance reflected
    by the face when the ambient option is on (for display only)
    */
    public ColorRgb getDisplayRadiance(int faceIndex) {
        final GalerkinElement element = state.topLevelElement(faceIndex);
        if ( state.getUseAmbientRadiance() != 0 ) {
            return element.getRd().multiply(state.getAmbientRadiance()).add(element.getRadiance()[0].toColorRgb());
        }
        return element.getRadiance()[0].toColorRgb();
    }

    /**
    Radiance at the point of parameters (u, v) of the face (the bi-linear
    parameters of a quadrilateral, the barycentric ones of a triangle, see
    PlanarFace), from the basis of the leaf element holding it, with the
    reflected ambient radiance when the ambient option is on
    */
    public ColorRgb radianceAt(int faceIndex, double u, double v) {
        final PlanarFace face = state.getFaces().getFace(faceIndex);
        double[] uu = {u};
        double[] vv = {v};
        if ( face.hasJacobian() ) {
            Vector2Dd uv = new Vector2Dd(u, v);
            face.biLinearToUniform(uv);
            uu[0] = uv.x();
            vv[0] = uv.y();
        }

        final GalerkinElement topLevelElement = GalerkinElement.fromFaceIndex(state, faceIndex);
        final GalerkinElement leaf = topLevelElement.regularLeafAtPoint(uu, vv);
        final ColorRgb radiance = GalerkinBasis.radianceAtPoint(leaf, leaf.getRadiance(), uu[0], vv[0]);

        if ( state.getUseAmbientRadiance() != 0 ) {
            final ColorRgbCell reflectivity = topLevelElement.getRd();
            final ColorRgb ambient = state.getAmbientRadiance();
            return new ColorRgb(radiance.getR() + reflectivity.getR() * ambient.getR(),
                                radiance.getG() + reflectivity.getG() * ambient.getG(),
                                radiance.getB() + reflectivity.getB() * ambient.getB());
        }
        return radiance;
    }
}
