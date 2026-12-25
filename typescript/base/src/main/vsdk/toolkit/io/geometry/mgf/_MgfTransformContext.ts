import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { _MgfTransform } from "./_MgfTransform.js";
import type { _MgfTransformArray } from "./_MgfTransformArray.js";

/**
An open "xf" entity: its arguments, its arrays and the cumulative
transform of it and the enclosing ones
*/
export class _MgfTransformContext {
    // The arguments of this "xf" entity (without the entity name), as written;
    // an array "-a n" is applied as the iteration "-i counter"
    private readonly arguments: ArrayList<string>;
    /// OWN: part of this object; released with it
    private readonly array: _MgfTransformArray | null;
    private readonly argumentCount: number; // Arguments of this context and the enclosing ones
    private transform: _MgfTransform; // Cumulative transformation
    private reversed: boolean; // The transform mirrors: faces are reversed
    private id: number; // Unique transform id
    /// ARENA: context below in the `_MgfTransformStack`; released by the stack when popped
    private previousRef: _MgfTransformContext | null; // Enclosing transformation context

    // @param inArray null when the entity has no arrays
    /// OWN: `inArray`: ownership passes to this context, which owns it; null without array
    public constructor(inArguments: ArrayList<string>, inArray: _MgfTransformArray | null, inArgumentCount: number) {
        this.arguments = new ArrayList<string>(inArguments);
        this.array = inArray;
        this.argumentCount = inArgumentCount;
        this.transform = new _MgfTransform();
        this.reversed = false;
        this.id = 0;
        this.previousRef = null;
    }

    public getArguments(): ArrayList<string> {
        return this.arguments;
    }

    /// BORROW (return): attribute of this context, or null; valid while it lives
    public getArray(): _MgfTransformArray | null {
        return this.array;
    }

    public getArgumentCount(): number {
        return this.argumentCount;
    }

    public getTransform(): _MgfTransform {
        return this.transform;
    }

    public isReversed(): boolean {
        return this.reversed;
    }

    public getId(): number {
        return this.id;
    }

    public setTransform(inTransform: _MgfTransform, inReversed: boolean, inId: number): void {
        this.transform = new _MgfTransform(inTransform);
        this.reversed = inReversed;
        this.id = inId;
    }

    /// ARENA (return): context below in the `_MgfTransformStack`, or null; released by the stack when popped
    public getPrevious(): _MgfTransformContext | null {
        return this.previousRef;
    }

    /// ARENA: `contextRef`: context below in the `_MgfTransformStack`, or null; released by the stack when popped
    public setPrevious(contextRef: _MgfTransformContext | null): void {
        this.previousRef = contextRef;
    }
}
