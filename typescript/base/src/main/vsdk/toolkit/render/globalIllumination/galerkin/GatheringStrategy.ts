import { GalerkinElement } from "./hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "./hierarchicalModel/GalerkinState.js";
import type { GalerkinDirectPotentials } from "./hierarchicalModel/GalerkinDirectPotentials.js";

export abstract class GatheringStrategy {
    protected static pushPullPotential(
        element: GalerkinElement | null,
        down: number,
        directPotentials: GalerkinDirectPotentials,
    ): number {
        if (element === null) {
            return 0.0;
        }

        down += element.getArea() > 0.0 ? element.getReceivedPotential() / element.getArea() : 0.0;
        element.setReceivedPotential(0.0);
        let up = 0.0;

        if (element.getRegularSubElements() === null && element.getIrregularSubElements() === null) {
            up = down + directPotentials.get(element.getFaceIndex());
        }

        if (element.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                if (element.getRegularSubElements()![i] instanceof GalerkinElement) {
                    up +=
                        0.25 *
                        GatheringStrategy.pushPullPotential(
                            element.getRegularSubElements()![i] as GalerkinElement,
                            down,
                            directPotentials,
                        );
                }
            }
        }

        if (element.getIrregularSubElements() !== null) {
            for (let j = 0; j < element.getIrregularSubElements()!.length; j++) {
                if (!(element.getIrregularSubElements()![j] instanceof GalerkinElement)) {
                    continue;
                }
                const subElement = element.getIrregularSubElements()![j] as GalerkinElement;
                const localDown = element.isCluster() ? down : 0.0;
                up +=
                    element.getArea() > 0.0
                        ? (subElement.getArea() / element.getArea()) *
                          GatheringStrategy.pushPullPotential(subElement, localDown, directPotentials)
                        : 0.0;
            }
        }

        element.setPotential(up);
        return up;
    }

    public constructor() {}

    /**
    One iteration over the faces. directPotentialsUpdated tells that the host
    rewrote the direct potentials of the faces (importance-driven solves) since
    the previous iteration. Sets galerkinState.isRadianceChanged() when the
    radiance of the faces changed. Returns true when converged
    */
    public abstract doGatheringIteration(
        galerkinState: GalerkinState,
        directPotentialsUpdated: boolean,
        epsilon: number,
    ): boolean;
}
