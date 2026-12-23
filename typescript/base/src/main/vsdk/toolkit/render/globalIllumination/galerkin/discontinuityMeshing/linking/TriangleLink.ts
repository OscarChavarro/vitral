import type { ShadowRegions } from "../discontinuities/ShadowRegions.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";

/**
A link of the global pass: the receiver element gathers radiance from the
source element through the form factor
F = 1 / A_r integral over the receiver of the point-to-source form factor
(visibility included), the coefficient of the constant basis. The minimum
and maximum of the point-to-source form factor over the cubature nodes of the
receiver estimate its variation for refinement; sampling does not provide a
guaranteed mathematical bound on the variation over the whole receiver
([LISC1993] equation 2). Its visibility class says whether the form
factor was computed with shadow rays (PARTIAL) or without (VISIBLE). Stored with the receiver, which owns it. Immutable.
*/
export class TriangleLink {
    private readonly receiver: TriangleElement;
    private readonly source: TriangleElement;
    private readonly formFactor: number;
    private readonly minimumPointFormFactor: number;
    private readonly maximumPointFormFactor: number;
    private readonly unoccludedFormFactor: number;
    private readonly visibility: ShadowRegions.Visibility;

    public constructor(
        inReceiver: TriangleElement,
        inSource: TriangleElement,
        inFormFactor: number,
        inMinimumPointFormFactor: number,
        inMaximumPointFormFactor: number,
        inUnoccludedFormFactor: number,
        inVisibility: ShadowRegions.Visibility,
    ) {
        this.receiver = inReceiver;
        this.source = inSource;
        this.formFactor = inFormFactor;
        this.minimumPointFormFactor = inMinimumPointFormFactor;
        this.maximumPointFormFactor = inMaximumPointFormFactor;
        this.unoccludedFormFactor = inUnoccludedFormFactor;
        this.visibility = inVisibility;
    }

    public getReceiver(): TriangleElement {
        return this.receiver;
    }

    public getSource(): TriangleElement {
        return this.source;
    }

    public getFormFactor(): number {
        return this.formFactor;
    }

    public getMinimumPointFormFactor(): number {
        return this.minimumPointFormFactor;
    }

    public getMaximumPointFormFactor(): number {
        return this.maximumPointFormFactor;
    }

    public getVisibility(): ShadowRegions.Visibility {
        return this.visibility;
    }

    /** The form factor without the shadow rays (equal to the form factor for a VISIBLE link) */
    public getUnoccludedFormFactor(): number {
        return this.unoccludedFormFactor;
    }

    /** The visible fraction of the link: form factor over unoccluded form factor */
    public getVisibleFraction(): number {
        if (this.unoccludedFormFactor <= 0.0) {
            return 0.0;
        }
        const fraction = this.formFactor / this.unoccludedFormFactor;
        return fraction > 1.0 ? 1.0 : fraction;
    }
}
