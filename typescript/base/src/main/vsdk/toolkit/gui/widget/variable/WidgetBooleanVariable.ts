import { UnsupportedOperationException } from "../../../../../java/lang/UnsupportedOperationException.js";
import type { Image } from "../../../media/image/Image.js";
import { WidgetVariable } from "./WidgetVariable.js";

export class WidgetBooleanVariable extends WidgetVariable {
    /// BORROW: image of the caller, may be null; must outlive this variable
    private imageForTrueStateRef: Image | null;
    /// BORROW: image of the caller, may be null; must outlive this variable
    private imageForFalseStateRef: Image | null;

    public constructor() {
        super();
        this.validRange = "false, true";
        this.imageForTrueStateRef = null;
        this.imageForFalseStateRef = null;
    }

    public override getType(): string {
        return "Boolean";
    }

    public override getValidRange(): string {
        return this.validRange;
    }
    //New Oscar August 13/2014
    /// BORROW (return): attribute `imageForTrueStateRef`
    public getImageForTrueState(): Image | null {
        return this.imageForTrueStateRef;
    }

    /// BORROW (return): attribute `imageForFalseStateRef`
    public getImageForFalseState(): Image | null {
        return this.imageForFalseStateRef;
    }

    public override setValidRange(_vr: string): void {
        throw new UnsupportedOperationException("Not supported yet.");
    }

    //New Oscar August 13/2014
    /// BORROW: `imageForTrueStateRef`: kept in attribute `imageForTrueStateRef`
    public setImageForTrueState(imageForTrueStateRef: Image | null): void {
        this.imageForTrueStateRef = imageForTrueStateRef;
    }

    /// BORROW: `imageForFalseStateRef`: kept in attribute `imageForFalseStateRef`
    public setImageForFalseState(imageForFalseStateRef: Image | null): void {
        this.imageForFalseStateRef = imageForFalseStateRef;
    }
}
