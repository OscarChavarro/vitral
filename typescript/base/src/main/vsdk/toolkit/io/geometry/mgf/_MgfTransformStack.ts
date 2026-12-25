import type { _MgfTransformContext } from "./_MgfTransformContext.js";

/**
The stack of open "xf" transforms: the current one is the innermost, each
context keeps its arguments and its array, and previous links the enclosing
ones.
*/
export class _MgfTransformStack {
    /// OWN: top context, linked to the ones below; each one held until `pop`
    private current: _MgfTransformContext | null;

    public constructor() {
        this.current = null;
    }

    // The innermost open transform, or null when there is none
    /// BORROW (return): top context of the stack, or null; valid until `pop`
    public getCurrent(): _MgfTransformContext | null {
        return this.current;
    }

    /// OWN: `transform`: ownership passes to this stack; held until `pop`
    public push(transform: _MgfTransformContext): void {
        transform.setPrevious(this.current);
        this.current = transform;
    }

    // Removes the innermost transform
    public pop(): void {
        /// OWN: context taken out of the stack; released at the end of this function
        const popped = this.current!;
        this.current = popped.getPrevious();
    }

    // Cumulative argument count of a context and the enclosing ones
    /// BORROW: `transformRef`: valid during the call
    public static argumentCountFor(transformRef: _MgfTransformContext | null): number {
        return transformRef === null ? 0 : transformRef.getArgumentCount();
    }
}
