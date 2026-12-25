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
    /// BORROW: `directPotentialsRef`, `galerkinStateRef`: valid during the call
    private static patchUpdatePotential(
        patch: number,
        directPotentialsRef: GalerkinDirectPotentials,
        galerkinStateRef: GalerkinState,
    ): void {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const topLevelElementRef = galerkinStateRef.topLevelElement(patch);
        GatheringStrategy.pushPullPotential(topLevelElementRef, 0.0, directPotentialsRef);
    }

    /**
    Converts the accumulated received radiance into exitant radiance, making the
    hierarchical representation consistent and marks the radiance of the solution as changed
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    private static patchUpdateRadiance(patch: number, galerkinStateRef: GalerkinState, epsilon: number): void {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const topLevelElementRef = galerkinStateRef.topLevelElement(patch);
        GalerkinBasis.pushPullRadiance(topLevelElementRef, galerkinStateRef, epsilon);
        galerkinStateRef.setRadianceChanged(true);
    }

    /**
    Lazy linking: delay creating the initial links for a patch until it has
    radiance to distribute in the environment
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    private static patchLazyCreateInteractions(patch: number, galerkinStateRef: GalerkinState, epsilon: number): void {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const topLevelElementRef = galerkinStateRef.topLevelElement(patch);

        if (
            !topLevelElementRef.getRadiance()[0]!.isBlack() &&
            (topLevelElementRef.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) === 0
        ) {
            LinkingSimpleStrategy.createInitialLinks(
                galerkinStateRef,
                GalerkinRole.SOURCE,
                topLevelElementRef,
                epsilon,
            );
            topLevelElementRef.setFlags(topLevelElementRef.getFlags() | GalerkinElementFlags.INTERACTIONS_CREATED_MASK);
        }
    }

    /**
    Does one step of the radiance computations, returns true if the computations
    have converged and false if not
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    private static patchGather(patch: number, galerkinStateRef: GalerkinState, epsilon: number): void {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const topLevelElementRef = galerkinStateRef.topLevelElement(patch);

        // Don't gather to patches without importance. This optimisation can not
        // be combined with lazy linking based on radiance
        if (
            galerkinStateRef.getImportanceDriven() !== 0 &&
            topLevelElementRef.getPotential() < galerkinStateRef.getDirectPotentials()!.getMaximumPotential() * epsilon
        ) {
            return;
        }

        // Build the interactions lazily, if not yet done, when doing Gauss-Seidel,
        // or when the solution is importance-driven, or without lazy linking
        if (
            (galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL ||
                galerkinStateRef.getLazyLinking() === 0 ||
                galerkinStateRef.getImportanceDriven() !== 0) &&
            (topLevelElementRef.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) === 0
        ) {
            LinkingSimpleStrategy.createInitialLinks(
                galerkinStateRef,
                GalerkinRole.RECEIVER,
                topLevelElementRef,
                epsilon,
            );
            topLevelElementRef.setFlags(topLevelElementRef.getFlags() | GalerkinElementFlags.INTERACTIONS_CREATED_MASK);
        }

        // Refine the interactions and compute light transport at the leaves
        HierarchicalRefinementStrategy.refineInteractions(topLevelElementRef, galerkinStateRef, epsilon);

        // Immediately convert received radiance into radiance, make the representation
        // consistent and recompute the color of the patch when doing Gauss-Seidel.
        // The new radiance values are immediately used in subsequent steps of
        // the current iteration
        if (galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL) {
            GatheringSimpleStrategy.patchUpdateRadiance(patch, galerkinStateRef, epsilon);
        }
    }

    public constructor() {
        super();
    }

    /** Radiance computations, one iteration of gathering to all faces */
    /// BORROW: `galerkinStateRef`: valid during the call
    public override doGatheringIteration(
        galerkinStateRef: GalerkinState,
        _directPotentialsUpdated: boolean,
        epsilon: number,
    ): boolean {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this function
        const facesRef = galerkinStateRef.getFaces()!;

        // Not importance-driven Jacobi iterations with lazy linking
        if (
            galerkinStateRef.getGalerkinIterationMethod() !== GalerkinIterationMethod.GAUSS_SEIDEL &&
            galerkinStateRef.getLazyLinking() !== 0 &&
            galerkinStateRef.getImportanceDriven() === 0
        ) {
            for (let i = 0; i < facesRef.getNumberOfOrderedFaces(); i++) {
                GatheringSimpleStrategy.patchLazyCreateInteractions(
                    facesRef.getFaceInOrder(i),
                    galerkinStateRef,
                    epsilon,
                );
            }
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinStateRef.getAmbientRadiance().clear();

        // One iteration = gather to all patches
        for (let i = 0; i < facesRef.getNumberOfOrderedFaces(); i++) {
            GatheringSimpleStrategy.patchGather(facesRef.getFaceInOrder(i), galerkinStateRef, epsilon);
        }

        // Update the radiosity after gathering to all patches with Jacobi, immediately
        // update with Gauss-Seidel so the new radiosity are already used for the
        // still-to-be-processed patches in the same iteration
        if (galerkinStateRef.isJacobi()) {
            for (let i = 0; i < facesRef.getNumberOfOrderedFaces(); i++) {
                GatheringSimpleStrategy.patchUpdateRadiance(facesRef.getFaceInOrder(i), galerkinStateRef, epsilon);
            }
        }

        if (galerkinStateRef.getImportanceDriven() !== 0) {
            for (let i = 0; i < facesRef.getNumberOfOrderedFaces(); i++) {
                GatheringSimpleStrategy.patchUpdatePotential(
                    facesRef.getFaceInOrder(i),
                    galerkinStateRef.getDirectPotentials()!,
                    galerkinStateRef,
                );
            }
        }

        return false;
    }
}
