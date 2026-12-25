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
    private static galerkinGetPotential(galerkinState: GalerkinState, patch: number): number {
        return galerkinState.topLevelElement(patch).getPotential();
    }

    private static galerkinGetUnShotPotential(galerkinState: GalerkinState, patch: number): number {
        return galerkinState.topLevelElement(patch).getUnShotPotential();
    }

    /**
    Returns the patch with highest un-shot power, weighted with indirect
    importance if importance-driven (see Bekaert & Willems, "Importance-driven
    Progressive refinement radiosity", EGRW'95, Dublin).
    */
    private static chooseRadianceShootingPatch(
        directPotentials: GalerkinDirectPotentials,
        galerkinState: GalerkinState,
    ): number {
        const faces = galerkinState.getFaces()!;
        let shootingPatch = -1;
        let potentialShootingPatch = -1;
        let maximumPower = 0.0;
        let maximumPowerImportance = 0.0;

        for (let i = 0; i < faces.getNumberOfOrderedFaces(); i++) {
            const patch = faces.getFaceInOrder(i);
            const power =
                globalThis.Math.PI *
                faces.getFace(patch).getArea() *
                galerkinState.topLevelElement(patch).getUnShotRadiance()![0]!.sumAbsComponents();
            if (power > maximumPower) {
                shootingPatch = patch;
                maximumPower = power;
            }

            if (galerkinState.getImportanceDriven() !== 0) {
                const powerImportance =
                    (ShootingStrategy.galerkinGetPotential(galerkinState, patch) - directPotentials.get(patch)) * power;
                if (powerImportance > maximumPowerImportance) {
                    potentialShootingPatch = patch;
                    maximumPowerImportance = powerImportance;
                }
            }
        }

        if (galerkinState.getImportanceDriven() !== 0 && potentialShootingPatch >= 0) {
            return potentialShootingPatch;
        }
        return shootingPatch;
    }

    private static clearUnShotRadianceAndPotential(elem: GalerkinElement): void {
        if (elem === null) {
            return;
        }

        if (elem.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                const child = elem.getRegularSubElements()![i]!;
                if (child instanceof GalerkinElement) {
                    ShootingStrategy.clearUnShotRadianceAndPotential(child as GalerkinElement);
                }
            }
        }

        for (let i = 0; elem.getIrregularSubElements() !== null && i < elem.getIrregularSubElements()!.length; i++) {
            const child = elem.getIrregularSubElements()![i]!;
            if (child instanceof GalerkinElement) {
                ShootingStrategy.clearUnShotRadianceAndPotential(child as GalerkinElement);
            }
        }

        ColorRgbMath.arrayClear(elem.getUnShotRadiance() as ColorRgbMutable[], elem.getBasisSize());
        elem.setUnShotPotential(0.0);
    }

    private static patchPropagateUnShotRadianceAndPotential(
        patch: number,
        galerkinState: GalerkinState,
        epsilon: number,
    ): void {
        const topLevelElement = galerkinState.topLevelElement(patch);

        if ((topLevelElement.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) === 0) {
            if (galerkinState.getClustered() !== 0) {
                LinkingClusteredStrategy.createInitialLinks(topLevelElement, GalerkinRole.SOURCE, galerkinState);
            } else {
                LinkingSimpleStrategy.createInitialLinks(galerkinState, GalerkinRole.SOURCE, topLevelElement, epsilon);
            }
            topLevelElement.setFlags(topLevelElement.getFlags() | GalerkinElementFlags.INTERACTIONS_CREATED_MASK);
        }

        HierarchicalRefinementStrategy.refineInteractions(topLevelElement, galerkinState, epsilon);

        ShootingStrategy.clearUnShotRadianceAndPotential(topLevelElement);
    }

    private static shootingPushPullPotential(element: GalerkinElement, down: number): number {
        if (element === null) {
            return 0.0;
        }

        if (element.getArea() !== 0.0) {
            down += element.getReceivedPotential() / element.getArea();
        }
        element.setReceivedPotential(0.0);

        let up = 0.0;

        if (
            element.getRegularSubElements() === null &&
            (element.getIrregularSubElements() === null || element.getIrregularSubElements()!.length === 0)
        ) {
            up = down;
        }

        if (element.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                const child = element.getRegularSubElements()![i]!;
                if (child instanceof GalerkinElement) {
                    up += 0.25 * ShootingStrategy.shootingPushPullPotential(child as GalerkinElement, down);
                }
            }
        }

        if (element.getIrregularSubElements() !== null) {
            for (let j = 0; j < element.getIrregularSubElements()!.length; j++) {
                const child = element.getIrregularSubElements()![j]!;
                if (!(child instanceof GalerkinElement)) {
                    continue;
                }
                const subElement = child as GalerkinElement;
                if (!element.isCluster()) {
                    down = 0.0;
                }
                if (element.getArea() !== 0.0) {
                    up +=
                        (subElement.getArea() / element.getArea()) *
                        ShootingStrategy.shootingPushPullPotential(subElement, down);
                }
            }
        }

        element.setPotential(element.getPotential() + up);
        element.setUnShotPotential(element.getUnShotPotential() + up);
        return up;
    }

    private static patchUpdateRadianceAndPotential(patch: number, galerkinState: GalerkinState, epsilon: number): void {
        const topLevelElement = galerkinState.topLevelElement(patch);

        if (galerkinState.getImportanceDriven() !== 0) {
            ShootingStrategy.shootingPushPullPotential(topLevelElement, 0.0);
        }
        GalerkinBasis.pushPullRadiance(topLevelElement, galerkinState, epsilon);

        galerkinState
            .getAmbientRadiance()
            .addScaled(
                galerkinState.getAmbientRadiance(),
                galerkinState.getFaces()!.getFace(patch).getArea(),
                galerkinState.topLevelElement(patch).getUnShotRadiance()![0]!,
            );
    }

    private static doPropagate(shootingPatch: number, galerkinState: GalerkinState, epsilon: number): void {
        const faces = galerkinState.getFaces()!;

        // Propagate the un-shot power of the shooting patch into the environment
        ShootingStrategy.patchPropagateUnShotRadianceAndPotential(shootingPatch, galerkinState, epsilon);

        if (galerkinState.getClustered() !== 0) {
            if (galerkinState.getImportanceDriven() !== 0) {
                ShootingStrategy.shootingPushPullPotential(galerkinState.getTopCluster() as GalerkinElement, 0.0);
            }
            GalerkinBasis.pushPullRadiance(galerkinState.getTopCluster(), galerkinState, epsilon);
            const ambient = galerkinState.getTopCluster()!.getUnShotRadiance()![0]!;
            galerkinState.getAmbientRadiance().set(ambient.getRed(), ambient.getGreen(), ambient.getBlue());
        } else {
            galerkinState.getAmbientRadiance().clear();
            for (let i = 0; i < faces.getNumberOfOrderedFaces(); i++) {
                ShootingStrategy.patchUpdateRadianceAndPotential(faces.getFaceInOrder(i), galerkinState, epsilon);
            }
            galerkinState.getAmbientRadiance().scale(1.0 / galerkinState.getRadiometry().getTotalArea());
        }

        galerkinState.setRadianceChanged(true);
    }

    private static propagateRadiance(galerkinState: GalerkinState, epsilon: number): boolean {
        // Choose a shooting patch. also accumulates the total un-shot power into
        // galerkinState.ambientRadiance
        const shootingPatch = ShootingStrategy.chooseRadianceShootingPatch(
            galerkinState.getDirectPotentials()!,
            galerkinState,
        );
        if (shootingPatch < 0) {
            return true;
        }

        ShootingStrategy.doPropagate(shootingPatch, galerkinState, epsilon);
        return false;
    }

    private static clusterUpdatePotential(clusterElement: GalerkinElement): void {
        if (clusterElement === null || !clusterElement.isCluster()) {
            return;
        }

        clusterElement.setPotential(0.0);
        clusterElement.setUnShotPotential(0.0);
        for (
            let i = 0;
            clusterElement.getIrregularSubElements() !== null && i < clusterElement.getIrregularSubElements()!.length;
            i++
        ) {
            const child = clusterElement.getIrregularSubElements()![i]!;
            if (!(child instanceof GalerkinElement)) {
                continue;
            }
            const subCluster = child as GalerkinElement;
            ShootingStrategy.clusterUpdatePotential(subCluster);
            clusterElement.setPotential(
                clusterElement.getPotential() + subCluster.getArea() * subCluster.getPotential(),
            );
            clusterElement.setUnShotPotential(
                clusterElement.getUnShotPotential() + subCluster.getArea() * subCluster.getUnShotPotential(),
            );
        }
        if (clusterElement.getArea() !== 0.0) {
            clusterElement.setPotential(clusterElement.getPotential() / clusterElement.getArea());
            clusterElement.setUnShotPotential(clusterElement.getUnShotPotential() / clusterElement.getArea());
        }
    }

    private static choosePotentialShootingPatch(galerkinState: GalerkinState): number {
        const faces = galerkinState.getFaces()!;
        let maximumImportance = 0.0;
        let shootingPatch = -1;

        for (let i = 0; i < faces.getNumberOfOrderedFaces(); i++) {
            const patch = faces.getFaceInOrder(i);
            const importance =
                faces.getFace(patch).getArea() *
                globalThis.Math.abs(ShootingStrategy.galerkinGetUnShotPotential(galerkinState, patch));
            if (importance > maximumImportance) {
                shootingPatch = patch;
                maximumImportance = importance;
            }
        }

        return shootingPatch;
    }

    private static propagatePotential(galerkinState: GalerkinState, epsilon: number): void {
        const shootingPatch = ShootingStrategy.choosePotentialShootingPatch(galerkinState);
        if (shootingPatch >= 0) {
            ShootingStrategy.doPropagate(shootingPatch, galerkinState, epsilon);
        } else {
            System.err.print("No patches with un-shot potential??\n");
        }
    }

    private static shootingUpdateDirectPotential(galerkinElement: GalerkinElement, potentialIncrement: number): void {
        if (galerkinElement === null) {
            return;
        }

        if (galerkinElement.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                const child = galerkinElement.getRegularSubElements()![i]!;
                if (child instanceof GalerkinElement) {
                    ShootingStrategy.shootingUpdateDirectPotential(child as GalerkinElement, potentialIncrement);
                }
            }
        }
        galerkinElement.setDirectPotential(galerkinElement.getDirectPotential() + potentialIncrement);
        galerkinElement.setPotential(galerkinElement.getPotential() + potentialIncrement);
        galerkinElement.setUnShotPotential(galerkinElement.getUnShotPotential() + potentialIncrement);
    }

    /**
    One step of progressive refinement radiosity. directPotentialsUpdated
    tells that the host rewrote the direct potentials of the faces
    (importance-driven solves) since the previous step. Sets
    galerkinState.isRadianceChanged() when the radiance of the faces changed.
    Returns true when converged
    */
    public static doShootingStep(
        galerkinState: GalerkinState,
        directPotentialsUpdated: boolean,
        epsilon: number,
    ): boolean {
        if (galerkinState.getImportanceDriven() !== 0) {
            if (directPotentialsUpdated) {
                const faces = galerkinState.getFaces()!;
                for (let i = 0; i < faces.getNumberOfOrderedFaces(); i++) {
                    const patch = faces.getFaceInOrder(i);
                    const topLevelElement = galerkinState.topLevelElement(patch);
                    const potentialIncrement =
                        galerkinState.getDirectPotentials()!.get(patch) - topLevelElement.getDirectPotential();
                    ShootingStrategy.shootingUpdateDirectPotential(topLevelElement, potentialIncrement);
                }
                if (galerkinState.getClustered() !== 0) {
                    ShootingStrategy.clusterUpdatePotential(galerkinState.getTopCluster() as GalerkinElement);
                }
            }
            ShootingStrategy.propagatePotential(galerkinState, epsilon);
        }
        return ShootingStrategy.propagateRadiance(galerkinState, epsilon);
    }
}
