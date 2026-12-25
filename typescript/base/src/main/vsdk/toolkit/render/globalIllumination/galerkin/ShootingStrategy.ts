import { ColorRgbMath } from "./hierarchicalModel/ColorRgbMath.js";
import { ColorRgbMutable } from "../../../common/color/ColorRgbMutable.js";
import { GalerkinBasis } from "./hierarchicalModel/GalerkinBasis.js";
import { GalerkinElement } from "./hierarchicalModel/GalerkinElement.js";
import { GalerkinRole } from "./hierarchicalModel/GalerkinRole.js";
import { GalerkinState } from "./hierarchicalModel/GalerkinState.js";
import type { GalerkinDirectPotentials } from "./hierarchicalModel/GalerkinDirectPotentials.js";
import { GalerkinElementFlags } from "./hierarchicalModel/GalerkinElementFlags.js";
import { System } from "../../../../../java/lang/System.js";
import { HierarchicalRefinementStrategy } from "./refinement/HierarchicalRefinementStrategy.js";
import { LinkingClusteredStrategy } from "./linking/LinkingClusteredStrategy.js";
import { LinkingSimpleStrategy } from "./linking/LinkingSimpleStrategy.js";

export class ShootingStrategy {
    /// BORROW: `galerkinStateRef`: valid during the call
    private static galerkinGetPotential(galerkinStateRef: GalerkinState, patch: number): number {
        return galerkinStateRef.topLevelElement(patch).getPotential();
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    private static galerkinGetUnShotPotential(galerkinStateRef: GalerkinState, patch: number): number {
        return galerkinStateRef.topLevelElement(patch).getUnShotPotential();
    }

    /**
    Returns the patch with highest un-shot power, weighted with indirect
    importance if importance-driven (see Bekaert & Willems, "Importance-driven
    Progressive refinement radiosity", EGRW'95, Dublin).
    */
    /// BORROW: `directPotentialsRef`, `galerkinStateRef`: valid during the call
    private static chooseRadianceShootingPatch(
        directPotentialsRef: GalerkinDirectPotentials,
        galerkinStateRef: GalerkinState,
    ): number {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this function
        const facesRef = galerkinStateRef.getFaces()!;
        let shootingPatch = -1;
        let potentialShootingPatch = -1;
        let maximumPower = 0.0;
        let maximumPowerImportance = 0.0;

        for (let i = 0; i < facesRef.getNumberOfOrderedFaces(); i++) {
            const patch = facesRef.getFaceInOrder(i);
            const power =
                globalThis.Math.PI *
                facesRef.getFace(patch).getArea() *
                galerkinStateRef.topLevelElement(patch).getUnShotRadiance()![0]!.sumAbsComponents();
            if (power > maximumPower) {
                shootingPatch = patch;
                maximumPower = power;
            }

            if (galerkinStateRef.getImportanceDriven() !== 0) {
                const powerImportance =
                    (ShootingStrategy.galerkinGetPotential(galerkinStateRef, patch) - directPotentialsRef.get(patch)) *
                    power;
                if (powerImportance > maximumPowerImportance) {
                    potentialShootingPatch = patch;
                    maximumPowerImportance = powerImportance;
                }
            }
        }

        if (galerkinStateRef.getImportanceDriven() !== 0 && potentialShootingPatch >= 0) {
            return potentialShootingPatch;
        }
        return shootingPatch;
    }

    /// BORROW: `elemRef`: valid during the call
    private static clearUnShotRadianceAndPotential(elemRef: GalerkinElement): void {
        if (elemRef === null) {
            return;
        }

        if (elemRef.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                /// BORROW: element of `elemRef.getRegularSubElements()`; valid in this function
                const childRef = elemRef.getRegularSubElements()![i]!;
                if (childRef instanceof GalerkinElement) {
                    ShootingStrategy.clearUnShotRadianceAndPotential(childRef as GalerkinElement);
                }
            }
        }

        for (
            let i = 0;
            elemRef.getIrregularSubElements() !== null && i < elemRef.getIrregularSubElements()!.length;
            i++
        ) {
            /// BORROW: element of `elemRef.getIrregularSubElements()`; valid in this function
            const childRef = elemRef.getIrregularSubElements()![i]!;
            if (childRef instanceof GalerkinElement) {
                ShootingStrategy.clearUnShotRadianceAndPotential(childRef as GalerkinElement);
            }
        }

        ColorRgbMath.arrayClear(elemRef.getUnShotRadiance() as ColorRgbMutable[], elemRef.getBasisSize());
        elemRef.setUnShotPotential(0.0);
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    private static patchPropagateUnShotRadianceAndPotential(
        patch: number,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const topLevelElementRef = galerkinStateRef.topLevelElement(patch);

        if ((topLevelElementRef.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) === 0) {
            if (galerkinStateRef.getClustered() !== 0) {
                LinkingClusteredStrategy.createInitialLinks(topLevelElementRef, GalerkinRole.SOURCE, galerkinStateRef);
            } else {
                LinkingSimpleStrategy.createInitialLinks(
                    galerkinStateRef,
                    GalerkinRole.SOURCE,
                    topLevelElementRef,
                    epsilon,
                );
            }
            topLevelElementRef.setFlags(topLevelElementRef.getFlags() | GalerkinElementFlags.INTERACTIONS_CREATED_MASK);
        }

        HierarchicalRefinementStrategy.refineInteractions(topLevelElementRef, galerkinStateRef, epsilon);

        ShootingStrategy.clearUnShotRadianceAndPotential(topLevelElementRef);
    }

    /// BORROW: `elementRef`: valid during the call
    private static shootingPushPullPotential(elementRef: GalerkinElement, down: number): number {
        if (elementRef === null) {
            return 0.0;
        }

        if (elementRef.getArea() !== 0.0) {
            down += elementRef.getReceivedPotential() / elementRef.getArea();
        }
        elementRef.setReceivedPotential(0.0);

        let up = 0.0;

        if (
            elementRef.getRegularSubElements() === null &&
            (elementRef.getIrregularSubElements() === null || elementRef.getIrregularSubElements()!.length === 0)
        ) {
            up = down;
        }

        if (elementRef.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                /// BORROW: element of `elementRef.getRegularSubElements()`; valid in this function
                const childRef = elementRef.getRegularSubElements()![i]!;
                if (childRef instanceof GalerkinElement) {
                    up += 0.25 * ShootingStrategy.shootingPushPullPotential(childRef as GalerkinElement, down);
                }
            }
        }

        if (elementRef.getIrregularSubElements() !== null) {
            for (let j = 0; j < elementRef.getIrregularSubElements()!.length; j++) {
                /// BORROW: element of `elementRef.getIrregularSubElements()`; valid in this function
                const childRef = elementRef.getIrregularSubElements()![j]!;
                if (!(childRef instanceof GalerkinElement)) {
                    continue;
                }
                /// BORROW: `childRef`; valid in this function
                const subElementRef = childRef as GalerkinElement;
                if (!elementRef.isCluster()) {
                    down = 0.0;
                }
                if (elementRef.getArea() !== 0.0) {
                    up +=
                        (subElementRef.getArea() / elementRef.getArea()) *
                        ShootingStrategy.shootingPushPullPotential(subElementRef, down);
                }
            }
        }

        elementRef.setPotential(elementRef.getPotential() + up);
        elementRef.setUnShotPotential(elementRef.getUnShotPotential() + up);
        return up;
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    private static patchUpdateRadianceAndPotential(
        patch: number,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const topLevelElementRef = galerkinStateRef.topLevelElement(patch);

        if (galerkinStateRef.getImportanceDriven() !== 0) {
            ShootingStrategy.shootingPushPullPotential(topLevelElementRef, 0.0);
        }
        GalerkinBasis.pushPullRadiance(topLevelElementRef, galerkinStateRef, epsilon);

        galerkinStateRef
            .getAmbientRadiance()
            .addScaled(
                galerkinStateRef.getAmbientRadiance(),
                galerkinStateRef.getFaces()!.getFace(patch).getArea(),
                galerkinStateRef.topLevelElement(patch).getUnShotRadiance()![0]!,
            );
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    private static doPropagate(shootingPatch: number, galerkinStateRef: GalerkinState, epsilon: number): void {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this function
        const facesRef = galerkinStateRef.getFaces()!;

        // Propagate the un-shot power of the shooting patch into the environment
        ShootingStrategy.patchPropagateUnShotRadianceAndPotential(shootingPatch, galerkinStateRef, epsilon);

        if (galerkinStateRef.getClustered() !== 0) {
            if (galerkinStateRef.getImportanceDriven() !== 0) {
                ShootingStrategy.shootingPushPullPotential(galerkinStateRef.getTopCluster() as GalerkinElement, 0.0);
            }
            GalerkinBasis.pushPullRadiance(galerkinStateRef.getTopCluster(), galerkinStateRef, epsilon);
            const ambient = galerkinStateRef.getTopCluster()!.getUnShotRadiance()![0]!;
            galerkinStateRef.getAmbientRadiance().set(ambient.getRed(), ambient.getGreen(), ambient.getBlue());
        } else {
            galerkinStateRef.getAmbientRadiance().clear();
            for (let i = 0; i < facesRef.getNumberOfOrderedFaces(); i++) {
                ShootingStrategy.patchUpdateRadianceAndPotential(facesRef.getFaceInOrder(i), galerkinStateRef, epsilon);
            }
            galerkinStateRef.getAmbientRadiance().scale(1.0 / galerkinStateRef.getRadiometry().getTotalArea());
        }

        galerkinStateRef.setRadianceChanged(true);
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    private static propagateRadiance(galerkinStateRef: GalerkinState, epsilon: number): boolean {
        // Choose a shooting patch. also accumulates the total un-shot power into
        // galerkinState.ambientRadiance
        const shootingPatch = ShootingStrategy.chooseRadianceShootingPatch(
            galerkinStateRef.getDirectPotentials()!,
            galerkinStateRef,
        );
        if (shootingPatch < 0) {
            return true;
        }

        ShootingStrategy.doPropagate(shootingPatch, galerkinStateRef, epsilon);
        return false;
    }

    /// BORROW: `clusterElementRef`: valid during the call
    private static clusterUpdatePotential(clusterElementRef: GalerkinElement): void {
        if (clusterElementRef === null || !clusterElementRef.isCluster()) {
            return;
        }

        clusterElementRef.setPotential(0.0);
        clusterElementRef.setUnShotPotential(0.0);
        for (
            let i = 0;
            clusterElementRef.getIrregularSubElements() !== null &&
            i < clusterElementRef.getIrregularSubElements()!.length;
            i++
        ) {
            /// BORROW: element of `clusterElementRef.getIrregularSubElements()`; valid in this function
            const childRef = clusterElementRef.getIrregularSubElements()![i]!;
            if (!(childRef instanceof GalerkinElement)) {
                continue;
            }
            /// BORROW: `childRef`; valid in this function
            const subClusterRef = childRef as GalerkinElement;
            ShootingStrategy.clusterUpdatePotential(subClusterRef);
            clusterElementRef.setPotential(
                clusterElementRef.getPotential() + subClusterRef.getArea() * subClusterRef.getPotential(),
            );
            clusterElementRef.setUnShotPotential(
                clusterElementRef.getUnShotPotential() + subClusterRef.getArea() * subClusterRef.getUnShotPotential(),
            );
        }
        if (clusterElementRef.getArea() !== 0.0) {
            clusterElementRef.setPotential(clusterElementRef.getPotential() / clusterElementRef.getArea());
            clusterElementRef.setUnShotPotential(clusterElementRef.getUnShotPotential() / clusterElementRef.getArea());
        }
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    private static choosePotentialShootingPatch(galerkinStateRef: GalerkinState): number {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this function
        const facesRef = galerkinStateRef.getFaces()!;
        let maximumImportance = 0.0;
        let shootingPatch = -1;

        for (let i = 0; i < facesRef.getNumberOfOrderedFaces(); i++) {
            const patch = facesRef.getFaceInOrder(i);
            const importance =
                facesRef.getFace(patch).getArea() *
                globalThis.Math.abs(ShootingStrategy.galerkinGetUnShotPotential(galerkinStateRef, patch));
            if (importance > maximumImportance) {
                shootingPatch = patch;
                maximumImportance = importance;
            }
        }

        return shootingPatch;
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    private static propagatePotential(galerkinStateRef: GalerkinState, epsilon: number): void {
        const shootingPatch = ShootingStrategy.choosePotentialShootingPatch(galerkinStateRef);
        if (shootingPatch >= 0) {
            ShootingStrategy.doPropagate(shootingPatch, galerkinStateRef, epsilon);
        } else {
            System.err.print("No patches with un-shot potential??\n");
        }
    }

    /// BORROW: `galerkinElementRef`: valid during the call
    private static shootingUpdateDirectPotential(
        galerkinElementRef: GalerkinElement,
        potentialIncrement: number,
    ): void {
        if (galerkinElementRef === null) {
            return;
        }

        if (galerkinElementRef.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                /// BORROW: element of `galerkinElementRef.getRegularSubElements()`; valid in this function
                const childRef = galerkinElementRef.getRegularSubElements()![i]!;
                if (childRef instanceof GalerkinElement) {
                    ShootingStrategy.shootingUpdateDirectPotential(childRef as GalerkinElement, potentialIncrement);
                }
            }
        }
        galerkinElementRef.setDirectPotential(galerkinElementRef.getDirectPotential() + potentialIncrement);
        galerkinElementRef.setPotential(galerkinElementRef.getPotential() + potentialIncrement);
        galerkinElementRef.setUnShotPotential(galerkinElementRef.getUnShotPotential() + potentialIncrement);
    }

    /**
    One step of progressive refinement radiosity. directPotentialsUpdated
    tells that the host rewrote the direct potentials of the faces
    (importance-driven solves) since the previous step. Sets
    galerkinState.isRadianceChanged() when the radiance of the faces changed.
    Returns true when converged
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    public static doShootingStep(
        galerkinStateRef: GalerkinState,
        directPotentialsUpdated: boolean,
        epsilon: number,
    ): boolean {
        if (galerkinStateRef.getImportanceDriven() !== 0) {
            if (directPotentialsUpdated) {
                /// BORROW: result of `GalerkinState.getFaces`; valid in this function
                const facesRef = galerkinStateRef.getFaces()!;
                for (let i = 0; i < facesRef.getNumberOfOrderedFaces(); i++) {
                    const patch = facesRef.getFaceInOrder(i);
                    /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
                    const topLevelElementRef = galerkinStateRef.topLevelElement(patch);
                    const potentialIncrement =
                        galerkinStateRef.getDirectPotentials()!.get(patch) - topLevelElementRef.getDirectPotential();
                    ShootingStrategy.shootingUpdateDirectPotential(topLevelElementRef, potentialIncrement);
                }
                if (galerkinStateRef.getClustered() !== 0) {
                    ShootingStrategy.clusterUpdatePotential(galerkinStateRef.getTopCluster() as GalerkinElement);
                }
            }
            ShootingStrategy.propagatePotential(galerkinStateRef, epsilon);
        }
        return ShootingStrategy.propagateRadiance(galerkinStateRef, epsilon);
    }
}
