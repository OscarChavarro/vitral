import { GalerkinElement } from "./hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "./hierarchicalModel/GalerkinState.js";
import type { GalerkinDirectPotentials } from "./hierarchicalModel/GalerkinDirectPotentials.js";

export abstract class GatheringStrategy {
    /// BORROW: `elementRef`, `directPotentialsRef`: valid during the call
    protected static pushPullPotential(
        elementRef: GalerkinElement | null,
        down: number,
        directPotentialsRef: GalerkinDirectPotentials,
    ): number {
        if (elementRef === null) {
            return 0.0;
        }

        down += elementRef.getArea() > 0.0 ? elementRef.getReceivedPotential() / elementRef.getArea() : 0.0;
        elementRef.setReceivedPotential(0.0);
        let up = 0.0;

        if (elementRef.getRegularSubElements() === null && elementRef.getIrregularSubElements() === null) {
            up = down + directPotentialsRef.get(elementRef.getFaceIndex());
        }

        if (elementRef.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                if (elementRef.getRegularSubElements()![i] instanceof GalerkinElement) {
                    up +=
                        0.25 *
                        GatheringStrategy.pushPullPotential(
                            elementRef.getRegularSubElements()![i] as GalerkinElement,
                            down,
                            directPotentialsRef,
                        );
                }
            }
        }

        if (elementRef.getIrregularSubElements() !== null) {
            for (let j = 0; j < elementRef.getIrregularSubElements()!.length; j++) {
                if (!(elementRef.getIrregularSubElements()![j] instanceof GalerkinElement)) {
                    continue;
                }
                /// BORROW: element of `elementRef.getIrregularSubElements()`; valid in this function
                const subElementRef = elementRef.getIrregularSubElements()![j] as GalerkinElement;
                const localDown = elementRef.isCluster() ? down : 0.0;
                up +=
                    elementRef.getArea() > 0.0
                        ? (subElementRef.getArea() / elementRef.getArea()) *
                          GatheringStrategy.pushPullPotential(subElementRef, localDown, directPotentialsRef)
                        : 0.0;
            }
        }

        elementRef.setPotential(up);
        return up;
    }

    public constructor() {}

    /**
    One iteration over the faces. directPotentialsUpdated tells that the host
    rewrote the direct potentials of the faces (importance-driven solves) since
    the previous iteration. Sets galerkinState.isRadianceChanged() when the
    radiance of the faces changed. Returns true when converged
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    public abstract doGatheringIteration(
        galerkinStateRef: GalerkinState,
        directPotentialsUpdated: boolean,
        epsilon: number,
    ): boolean;
}
