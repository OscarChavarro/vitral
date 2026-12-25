import { GalerkinBasis } from "./hierarchicalModel/GalerkinBasis.js";
import type { GalerkinDirectPotentials } from "./hierarchicalModel/GalerkinDirectPotentials.js";
import { GalerkinElementFlags } from "./hierarchicalModel/GalerkinElementFlags.js";
import { GalerkinIterationMethod } from "./configuration/GalerkinIterationMethod.js";
import { GalerkinRole } from "./hierarchicalModel/GalerkinRole.js";
import type { GalerkinState } from "./hierarchicalModel/GalerkinState.js";
import { GatheringStrategy } from "./GatheringStrategy.js";
import { HierarchicalRefinementStrategy } from "./refinement/HierarchicalRefinementStrategy.js";
import { LinkingSimpleStrategy } from "./linking/LinkingSimpleStrategy.js";

export class GatheringSimpleStrategy extends GatheringStrategy {
    private static patchUpdatePotential(
        patch: number,
        directPotentials: GalerkinDirectPotentials,
        galerkinState: GalerkinState,
    ): void {
        const topLevelElement = galerkinState.topLevelElement(patch);
        GatheringStrategy.pushPullPotential(topLevelElement, 0.0, directPotentials);
    }

    /**
    Converts the accumulated received radiance into exitant radiance, making the
    hierarchical representation consistent and marks the radiance of the solution as changed
    */
    private static patchUpdateRadiance(patch: number, galerkinState: GalerkinState, epsilon: number): void {
        const topLevelElement = galerkinState.topLevelElement(patch);
        GalerkinBasis.pushPullRadiance(topLevelElement, galerkinState, epsilon);
        galerkinState.setRadianceChanged(true);
    }

    /**
    Lazy linking: delay creating the initial links for a patch until it has
    radiance to distribute in the environment
    */
    private static patchLazyCreateInteractions(patch: number, galerkinState: GalerkinState, epsilon: number): void {
        const topLevelElement = galerkinState.topLevelElement(patch);

        if (
            !topLevelElement.getRadiance()[0]!.isBlack() &&
            (topLevelElement.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) === 0
        ) {
            LinkingSimpleStrategy.createInitialLinks(galerkinState, GalerkinRole.SOURCE, topLevelElement, epsilon);
            topLevelElement.setFlags(topLevelElement.getFlags() | GalerkinElementFlags.INTERACTIONS_CREATED_MASK);
        }
    }

    /**
    Does one step of the radiance computations, returns true if the computations
    have converged and false if not
    */
    private static patchGather(patch: number, galerkinState: GalerkinState, epsilon: number): void {
        const topLevelElement = galerkinState.topLevelElement(patch);

        // Don't gather to patches without importance. This optimisation can not
        // be combined with lazy linking based on radiance
        if (
            galerkinState.getImportanceDriven() !== 0 &&
            topLevelElement.getPotential() < galerkinState.getDirectPotentials()!.getMaximumPotential() * epsilon
        ) {
            return;
        }

        // Build the interactions lazily, if not yet done, when doing Gauss-Seidel,
        // or when the solution is importance-driven, or without lazy linking
        if (
            (galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL ||
                galerkinState.getLazyLinking() === 0 ||
                galerkinState.getImportanceDriven() !== 0) &&
            (topLevelElement.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) === 0
        ) {
            LinkingSimpleStrategy.createInitialLinks(galerkinState, GalerkinRole.RECEIVER, topLevelElement, epsilon);
            topLevelElement.setFlags(topLevelElement.getFlags() | GalerkinElementFlags.INTERACTIONS_CREATED_MASK);
        }

        // Refine the interactions and compute light transport at the leaves
        HierarchicalRefinementStrategy.refineInteractions(topLevelElement, galerkinState, epsilon);

        // Immediately convert received radiance into radiance, make the representation
        // consistent and recompute the color of the patch when doing Gauss-Seidel.
        // The new radiance values are immediately used in subsequent steps of
        // the current iteration
        if (galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL) {
            GatheringSimpleStrategy.patchUpdateRadiance(patch, galerkinState, epsilon);
        }
    }

    public constructor() {
        super();
    }

    /** Radiance computations, one iteration of gathering to all faces */
    public override doGatheringIteration(
        galerkinState: GalerkinState,
        _directPotentialsUpdated: boolean,
        epsilon: number,
    ): boolean {
        const faces = galerkinState.getFaces()!;

        // Not importance-driven Jacobi iterations with lazy linking
        if (
            galerkinState.getGalerkinIterationMethod() !== GalerkinIterationMethod.GAUSS_SEIDEL &&
            galerkinState.getLazyLinking() !== 0 &&
            galerkinState.getImportanceDriven() === 0
        ) {
            for (let i = 0; i < faces.getNumberOfOrderedFaces(); i++) {
                GatheringSimpleStrategy.patchLazyCreateInteractions(faces.getFaceInOrder(i), galerkinState, epsilon);
            }
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinState.getAmbientRadiance().clear();

        // One iteration = gather to all patches
        for (let i = 0; i < faces.getNumberOfOrderedFaces(); i++) {
            GatheringSimpleStrategy.patchGather(faces.getFaceInOrder(i), galerkinState, epsilon);
        }

        // Update the radiosity after gathering to all patches with Jacobi, immediately
        // update with Gauss-Seidel so the new radiosity are already used for the
        // still-to-be-processed patches in the same iteration
        if (galerkinState.isJacobi()) {
            for (let i = 0; i < faces.getNumberOfOrderedFaces(); i++) {
                GatheringSimpleStrategy.patchUpdateRadiance(faces.getFaceInOrder(i), galerkinState, epsilon);
            }
        }

        if (galerkinState.getImportanceDriven() !== 0) {
            for (let i = 0; i < faces.getNumberOfOrderedFaces(); i++) {
                GatheringSimpleStrategy.patchUpdatePotential(
                    faces.getFaceInOrder(i),
                    galerkinState.getDirectPotentials()!,
                    galerkinState,
                );
            }
        }

        return false;
    }
}
