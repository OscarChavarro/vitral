import { System } from "../../../../../java/lang/System.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Logger } from "../../../common/logging/Logger.js";
import { ClusterCreationStrategy } from "./clustering/ClusterCreationStrategy.js";
import { ScratchVisibilityStrategy } from "./clustering/ScratchVisibilityStrategy.js";
import { GalerkinClusteringStrategy } from "./configuration/GalerkinClusteringStrategy.js";
import { GalerkinIterationMethod } from "./configuration/GalerkinIterationMethod.js";
import { GatheringClusteredStrategy } from "./GatheringClusteredStrategy.js";
import { GatheringSimpleStrategy } from "./GatheringSimpleStrategy.js";
import type { GatheringStrategy } from "./GatheringStrategy.js";
import { GalerkinBasis } from "./hierarchicalModel/GalerkinBasis.js";
import { GalerkinDirectPotentials } from "./hierarchicalModel/GalerkinDirectPotentials.js";
import { GalerkinElement } from "./hierarchicalModel/GalerkinElement.js";
import type { GalerkinFaceTable } from "./hierarchicalModel/GalerkinFaceTable.js";
import type { GalerkinGeometryTable } from "./hierarchicalModel/GalerkinGeometryTable.js";
import type { GalerkinRadiometry } from "./hierarchicalModel/GalerkinRadiometry.js";
import { GalerkinState } from "./hierarchicalModel/GalerkinState.js";
import { RefinementWorkers } from "./refinement/RefinementWorkers.js";
import { GalerkinCandidateList } from "./shaftCulling/GalerkinCandidateList.js";
import type { GalerkinVisibilityQuery } from "./shaftCulling/GalerkinVisibilityQuery.js";
import type { GalerkinVisibilityWorkspace } from "./shaftCulling/GalerkinVisibilityWorkspace.js";
import { ShootingStrategy } from "./ShootingStrategy.js";

/**
The Galerkin radiosity solver, independent of any host: it solves the
radiance of the faces of a GalerkinFaceTable, with the cluster hierarchy of a
GalerkinGeometryTable, the radiometric summary and direct potentials of the
faces and a GalerkinVisibilityQuery, all given by the host (see
GalerkinRadianceMethod of RenderPark). It owns the Galerkin state and its
elements; the host owns the tables and the query it binds.

Usage: setFaces (and createTopLevelElement for each face, or let initialize
create them), setGeometries, setRadiometry, setDirectPotentials,
setVisibility, then initialize and doStep for each iteration; after a step
isRadianceChanged tells that the radiance of the faces changed
(getFaceRadiance, getDisplayRadiance, radianceAt), and the host acknowledges
it with acknowledgeRadianceChange. terminate ends the solve.

Mutable, owned by its host; one thread drives it (parallel Jacobi uses
threads of its own inside doStep).

TypeScript: the C++ padding that isolates the state from its neighbours in
memory has no counterpart.
*/
export class GalerkinSolver {
    private readonly state: GalerkinState;
    /// OWN: part of this object until `GalerkinSolver.deleteGatheringStrategy`
    private gatheringStrategy: GatheringStrategy | null;
    private readonly clusterWorld: GalerkinCandidateList;
    private readonly sceneWorld: GalerkinCandidateList;
    /// OWN: part of this object until `GalerkinSolver.deleteVisibilityWorkspace`
    private visibilityWorkspace: GalerkinVisibilityWorkspace | null;
    // Zero potentials of the faces, for the solves the host binds none to
    private readonly noDirectPotentials: GalerkinDirectPotentials;

    public constructor() {
        this.state = new GalerkinState();
        this.gatheringStrategy = null;
        this.clusterWorld = new GalerkinCandidateList();
        this.sceneWorld = new GalerkinCandidateList();
        this.visibilityWorkspace = null;
        this.noDirectPotentials = new GalerkinDirectPotentials();
    }

    /// BORROW (return): attribute `state`
    public getState(): GalerkinState {
        return this.state;
    }

    /** The faces of the solve; bound before any top-level element is created */
    /// BORROW: `facesRef`: kept in attribute `facesRef`
    public setFaces(facesRef: GalerkinFaceTable | null): void {
        this.state.setFaces(facesRef);
    }

    /// BORROW (return): result of `GalerkinState.getFaces`
    public getFaces(): GalerkinFaceTable | null {
        return this.state.getFaces();
    }

    /** Creates (or re-creates) the top-level element of a face of the bound face table */
    public createTopLevelElement(faceIndex: number): void {
        this.destroyTopLevelElement(faceIndex);
        // TypeScript: parallel Jacobi over several threads keeps the tables of
        // the state in shared memory, from the first element on
        RefinementWorkers.prepareAllocator(this.state);
        this.state.setTopLevelElement(faceIndex, GalerkinElement.createTopLevel(this.state, faceIndex));
    }

    /** Destroys the top-level element of a face, with its sub-elements, if any */
    public destroyTopLevelElement(faceIndex: number): void {
        if (faceIndex < 0 || faceIndex >= this.state.getNumberOfTopLevelElements()) {
            return;
        }
        /// BORROW: result of `GalerkinState.topLevelElementOrNull`; valid in this function
        const elementRef = this.state.topLevelElementOrNull(faceIndex);
        if (elementRef !== null) {
            this.state.setTopLevelElement(faceIndex, null);
            elementRef.destroy();
        }
    }

    /**
    Deletes the top-level elements still kept in the state, with their regular
    sub-elements
    */
    private deleteTopLevelElements(): void {
        for (let i = 0; i < this.state.getNumberOfTopLevelElements(); i++) {
            this.destroyTopLevelElement(i);
        }
    }

    /** The geometry hierarchies of the solve; bound before initialize */
    /// BORROW: `geometriesRef`: kept in attribute `geometriesRef`
    public setGeometries(geometriesRef: GalerkinGeometryTable | null): void {
        this.state.setGeometries(geometriesRef);
    }

    /** The radiometric summary of the faces; bound before initialize and kept up to date by the host */
    public setRadiometry(radiometry: GalerkinRadiometry): void {
        this.state.setRadiometry(radiometry);
    }

    /** The direct potentials of the faces (null: zero potentials of the solver's own) */
    /// BORROW: `directPotentialsRef`: kept in attribute `directPotentialsRef`
    public setDirectPotentials(directPotentialsRef: GalerkinDirectPotentials | null): void {
        if (directPotentialsRef === null) {
            this.bindNoDirectPotentials();
        } else {
            this.state.setDirectPotentials(directPotentialsRef);
        }
    }

    /**
    Binds the solver's own zero potentials, sized to the bound faces: the
    refinement reads the potentials of every solve, importance-driven or not
    */
    private bindNoDirectPotentials(): void {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this function
        const facesRef = this.state.getFaces();
        this.noDirectPotentials.setNumberOfFaces(facesRef !== null ? facesRef.getNumberOfFaces() : 0);
        this.noDirectPotentials.setMaximums(0.0, 0.0);
        this.state.setDirectPotentials(this.noDirectPotentials);
    }

    /**
    The host's visibility query, with the workspace of the serial solver (null:
    a new one of the query); null unbinds it
    */
    /// OWN: `serialWorkspace`: ownership passes to this solver; released with this object, or at once when there is no
    /// visibility query
    /// BORROW: `visibilityRef`: kept in attribute `visibilityRef`
    public setVisibility(
        visibilityRef: GalerkinVisibilityQuery | null,
        serialWorkspace: GalerkinVisibilityWorkspace | null,
    ): void {
        this.state.setVisibility(null, null);
        this.deleteVisibilityWorkspace();
        if (visibilityRef === null) {
            return;
        }
        this.visibilityWorkspace = serialWorkspace !== null ? serialWorkspace : visibilityRef.newWorkspace();
        this.state.setVisibility(visibilityRef, this.visibilityWorkspace);
    }

    private deleteVisibilityWorkspace(): void {
        if (this.state.getVisibilityWorkspace() === this.visibilityWorkspace) {
            this.state.setVisibility(null, null);
        }
        this.visibilityWorkspace = null;
    }

    private deleteGatheringStrategy(): void {
        this.gatheringStrategy = null;
    }

    /**
    The initial radiance of a face: its self-emitted radiance, or nothing on top
    of the constant radiance of the constant radiance initialisation (Neumann et
    al., "The Constant Radiosity Step", Eurographics Rendering Workshop 1995,
    p. 336-344); the un-shot radiance of a shooting solve; the direct potential
    of an importance-driven one
    */
    private initializeFace(faceIndex: number): void {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const elementRef = this.state.topLevelElement(faceIndex);
        const shooting = this.state.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL;
        if (this.state.getUseConstantRadiance() !== 0) {
            if (shooting) {
                elementRef
                    .getUnShotRadiance()![0]!
                    .subtract(elementRef.getRadiance()[0]!, this.state.getConstantRadiance());
            }
        } else {
            const ed = elementRef.getEd();
            elementRef.getRadiance()[0]!.set(ed.getRed(), ed.getGreen(), ed.getBlue());
            if (shooting) {
                const radiance = elementRef.getRadiance()[0]!;
                elementRef.getUnShotRadiance()![0]!.set(radiance.getRed(), radiance.getGreen(), radiance.getBlue());
            }
        }

        if (this.state.getImportanceDriven() !== 0) {
            const potential = this.state.getDirectPotentials()!.get(faceIndex);
            switch (this.state.getGalerkinIterationMethod()) {
                case GalerkinIterationMethod.GAUSS_SEIDEL:
                case GalerkinIterationMethod.JACOBI:
                case GalerkinIterationMethod.PARALLEL_JACOBI:
                    elementRef.setPotential(potential);
                    break;
                case GalerkinIterationMethod.SOUTH_WELL:
                    elementRef.setPotential(potential);
                    elementRef.setUnShotPotential(potential);
                    break;
                default:
                    Logger.reportMessage(
                        "GalerkinSolver",
                        Logger.FATAL_ERROR,
                        "initializeFace",
                        "Invalid iteration method",
                    );
            }
        }
    }

    /**
    The occluder candidates: the top-level nodes of the cluster hierarchy and of
    the scene hierarchy of the geometry table
    */
    private buildWorlds(): void {
        this.clusterWorld.clear();
        this.sceneWorld.clear();
        /// BORROW: result of `GalerkinState.getGeometries`; valid in this function
        const geometriesRef = this.state.getGeometries();
        if (geometriesRef !== null) {
            for (let i = 0; i < geometriesRef.getClusterWorld().length; i++) {
                this.clusterWorld.addNode(geometriesRef.getClusterWorld()[i]!);
            }
            for (let i = 0; i < geometriesRef.getSceneWorld().length; i++) {
                this.sceneWorld.addNode(geometriesRef.getSceneWorld()[i]!);
            }
        }
        this.state.setWorlds(this.clusterWorld, this.sceneWorld);
    }

    private destroyClusters(): void {
        if (this.state.getTopCluster() !== null) {
            // The whole cluster hierarchy, the top cluster included (not its surface elements)
            ClusterCreationStrategy.destroyClusterHierarchy(this.state.getTopCluster()!);
            this.state.setTopCluster(null);
        }
        this.state.clearClusterElements();
    }

    /**
    Starts a solve over the bound inputs: creates the missing top-level
    elements, sets the initial radiance of the faces and creates the cluster
    hierarchy. The faces and the visibility query must be bound
    */
    public initialize(): void {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this function
        const facesRef = this.state.getFaces();
        if (facesRef === null || this.state.getVisibility() === null) {
            Logger.reportMessage(
                "GalerkinSolver",
                Logger.FATAL_ERROR,
                "initialize",
                "faces and visibility must be bound first",
            );
            return;
        }

        if (this.state.getDirectPotentials() === null || this.state.getDirectPotentials() === this.noDirectPotentials) {
            this.bindNoDirectPotentials();
        }

        this.deleteGatheringStrategy();
        if (this.state.getClustered() !== 0) {
            this.gatheringStrategy = new GatheringClusteredStrategy();
        } else {
            this.gatheringStrategy = new GatheringSimpleStrategy();
        }

        this.state.setIterationNumber(0);
        this.state.setCpuSeconds(0.0);

        GalerkinElement.initializeBasis();
        this.state.prepareLinks();

        // C++ copies the values (ColorRgb assignment): the state's colours are its
        // own, the shooting iterations change the ambient radiance in place
        const averageRadiance = this.state.getRadiometry().getEstimatedAverageRadiance();
        this.state.getConstantRadiance().set(averageRadiance.getR(), averageRadiance.getG(), averageRadiance.getB());
        if (this.state.getUseConstantRadiance() !== 0) {
            this.state.getAmbientRadiance().clear();
        } else {
            this.state.getAmbientRadiance().set(averageRadiance.getR(), averageRadiance.getG(), averageRadiance.getB());
        }

        for (let k = 0; k < facesRef.getNumberOfOrderedFaces(); k++) {
            const face = facesRef.getFaceInOrder(k);
            if (face >= this.state.getNumberOfTopLevelElements() || this.state.topLevelElementOrNull(face) === null) {
                this.createTopLevelElement(face);
            }
            this.initializeFace(face);
        }

        this.destroyClusters();
        this.buildWorlds();
        /// BORROW: result of `GalerkinState.getGeometries`; valid in this function
        const geometriesRef = this.state.getGeometries();
        this.state.setTopCluster(
            ClusterCreationStrategy.createClusterHierarchy(
                geometriesRef !== null ? geometriesRef.getClusterRoot() : -1,
                this.state,
            ),
        );

        // A scratch software renderer for the operations on clusters
        if (this.state.getClusteringStrategy() === GalerkinClusteringStrategy.Z_VISIBILITY) {
            ScratchVisibilityStrategy.scratchInit(this.state);
        }
    }

    private updateCpuSeconds(): void {
        const t = System.nanoTime();
        this.state.setCpuSeconds(this.state.getCpuSeconds() + (t - this.state.getLastClock()) / 1000000000.0);
        this.state.setLastClock(t);
    }

    /**
    One iteration of the solve. directPotentialsUpdated tells that the host
    rewrote the direct potentials of the faces (importance-driven solves) since
    the previous iteration. Returns true when converged (or not initialized)
    */
    public doStep(directPotentialsUpdated: boolean, epsilon: number): boolean {
        if (this.state.getIterationNumber() < 0 || this.gatheringStrategy === null) {
            Logger.reportMessage("GalerkinSolver", Logger.ERROR, "doStep", "solver not initialized");
            return true; // Done, don't continue!
        }

        this.state.setIterationNumber(this.state.getIterationNumber() + 1);
        this.state.setLastClock(System.nanoTime());

        let done = true;
        switch (this.state.getGalerkinIterationMethod()) {
            case GalerkinIterationMethod.JACOBI:
            case GalerkinIterationMethod.PARALLEL_JACOBI:
            case GalerkinIterationMethod.GAUSS_SEIDEL:
                done = this.gatheringStrategy.doGatheringIteration(this.state, directPotentialsUpdated, epsilon);
                break;
            case GalerkinIterationMethod.SOUTH_WELL:
                done = ShootingStrategy.doShootingStep(this.state, directPotentialsUpdated, epsilon);
                break;
            default:
                Logger.reportMessage("GalerkinSolver", Logger.FATAL_ERROR, "doStep", "Invalid iteration method");
        }

        this.updateCpuSeconds();
        return done;
    }

    /** Ends the solve: the clusters go, the top-level elements stay */
    public terminate(): void {
        if (this.state.getClusteringStrategy() === GalerkinClusteringStrategy.Z_VISIBILITY) {
            ScratchVisibilityStrategy.scratchTerminate(this.state);
        }
        this.destroyClusters();
        this.clusterWorld.clear();
        this.sceneWorld.clear();
        this.state.setGeometries(null);
        this.state.setWorlds(null, null);
        this.deleteVisibilityWorkspace();
    }

    /**
    Releases everything the solver owns (C++ destructor): the clusters, the
    top-level elements, and the bindings
    */
    public destroy(): void {
        if (this.state.getClusteringStrategy() === GalerkinClusteringStrategy.Z_VISIBILITY) {
            ScratchVisibilityStrategy.scratchTerminate(this.state);
        }
        this.destroyClusters();
        this.deleteTopLevelElements();
        this.deleteGatheringStrategy();
        this.state.setFaces(null);
        this.state.setGeometries(null);
        this.state.setWorlds(null, null);
        this.state.setDirectPotentials(null);
        this.deleteVisibilityWorkspace();
    }

    public getIterationNumber(): number {
        return this.state.getIterationNumber();
    }

    public getCpuSeconds(): number {
        return this.state.getCpuSeconds();
    }

    /** Whether the last steps changed the radiance of the faces since the last acknowledgeRadianceChange */
    public isRadianceChanged(): boolean {
        return this.state.isRadianceChanged();
    }

    public acknowledgeRadianceChange(): void {
        this.state.setRadianceChanged(false);
    }

    /** The top-level element of a face, or null */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getTopLevelElement(faceIndex: number): GalerkinElement | null {
        if (faceIndex < 0 || faceIndex >= this.state.getNumberOfTopLevelElements()) {
            return null;
        }
        return this.state.topLevelElementOrNull(faceIndex);
    }

    /** The top cluster of the cluster hierarchy, or null */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getTopCluster(): GalerkinElement | null {
        return this.state.getTopCluster();
    }

    /** The average radiance of a face */
    public getFaceRadiance(faceIndex: number): ColorRgb {
        const radiance = this.state.topLevelElement(faceIndex).getRadiance()[0]!;
        return new ColorRgb(radiance.getRed(), radiance.getGreen(), radiance.getBlue());
    }

    /** The radiance of a face to display: with the ambient radiance when the option is on */
    public getDisplayRadiance(faceIndex: number): ColorRgb {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const elementRef = this.state.topLevelElement(faceIndex);
        const radiance = elementRef.getRadiance()[0]!;
        if (this.state.getUseAmbientRadiance() !== 0) {
            const rd = elementRef.getRd();
            const ambient = this.state.getAmbientRadiance();
            return new ColorRgb(
                rd.getRed() * ambient.getRed() + radiance.getRed(),
                rd.getGreen() * ambient.getGreen() + radiance.getGreen(),
                rd.getBlue() * ambient.getBlue() + radiance.getBlue(),
            );
        }
        return new ColorRgb(radiance.getRed(), radiance.getGreen(), radiance.getBlue());
    }

    /** The radiance at the point of parameters (u, v) of a face */
    public radianceAt(faceIndex: number, u: number, v: number): ColorRgb {
        /// BORROW: result of `GalerkinFaceTable.getFace`; valid in this function
        const faceRef = this.state.getFaces()!.getFace(faceIndex);
        const uv = new Vector2Dd(u, v);
        if (faceRef.hasJacobian()) {
            faceRef.biLinearToUniform(uv);
        }

        /// BORROW: result of `GalerkinElement.fromFaceIndex`; valid in this function
        const topLevelElementRef = GalerkinElement.fromFaceIndex(this.state, faceIndex);
        const uu = [uv.x()];
        const vv = [uv.y()];
        /// BORROW: result of `GalerkinElement.regularLeafAtPoint`; valid in this function
        const leafRef = topLevelElementRef.regularLeafAtPoint(uu, vv);
        const radiance = GalerkinBasis.radianceAtPoint(leafRef, leafRef.getRadiance(), uu[0]!, vv[0]!);

        if (this.state.getUseAmbientRadiance() !== 0) {
            const reflectivity = topLevelElementRef.getRd();
            const ambient = this.state.getAmbientRadiance();
            return new ColorRgb(
                radiance.getRed() + reflectivity.getRed() * ambient.getRed(),
                radiance.getGreen() + reflectivity.getGreen() * ambient.getGreen(),
                radiance.getBlue() + reflectivity.getBlue() * ambient.getBlue(),
            );
        }
        return new ColorRgb(radiance.getRed(), radiance.getGreen(), radiance.getBlue());
    }
}
