import type { GalerkinElement } from "./GalerkinElement.js";

/** Immutable count of the scratch buffer samples a top-level element covers */
export class ElementSamples {
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    private readonly elementRef: GalerkinElement | null;
    private readonly samples: number;

    public constructor();
    /// ARENA: `inElementRef`: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public constructor(inElementRef: GalerkinElement, inSamples: number);
    public constructor(inElementRef: GalerkinElement | null = null, inSamples = 0) {
        this.elementRef = inElementRef;
        this.samples = inSamples;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getElement(): GalerkinElement {
        return this.elementRef as GalerkinElement;
    }

    public getSamples(): number {
        return this.samples;
    }
}
