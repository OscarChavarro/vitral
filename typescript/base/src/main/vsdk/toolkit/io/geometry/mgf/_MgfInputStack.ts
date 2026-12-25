import type { PersistenceElement } from "../../PersistenceElement.js";
import type { MgfIncludeResolver } from "./MgfIncludeResolver.js";
import { _MgfInput } from "./_MgfInput.js";

/**
The inputs being read: the scene and the files it includes, innermost
current. Each input gets an id of its own.
*/
export class _MgfInputStack {
    /// OWN: top input, linked to the ones below; each one held until `pop`
    private current: _MgfInput | null;
    private lastInputId: number;
    /// BORROW: resolver of the caller of `MgfReader.read`, or null; must outlive the read
    private readonly includeResolverRef: MgfIncludeResolver | null;

    // @param inIncludeResolverRef opens the files of "i" entities (not owned); null when there is none
    /// BORROW: `inIncludeResolverRef`: resolver of the caller of `MgfReader.read`, or null; must outlive the read
    public constructor(inIncludeResolverRef: MgfIncludeResolver | null) {
        this.current = null;
        this.lastInputId = 0;
        this.includeResolverRef = inIncludeResolverRef;
    }

    // The input being read, or null when there is none
    /// BORROW (return): top input of the stack, or null; valid until `pop`
    public getCurrent(): _MgfInput | null {
        return this.current;
    }

    /// BORROW (return): resolver of the caller of `MgfReader.read`, or null
    public getIncludeResolver(): MgfIncludeResolver | null {
        return this.includeResolverRef;
    }

    // Reads the given input next, until it is popped, and then closes it
    /// OWN: `source`: ownership passes to the new input, which closes it when it is popped
    public push(fileName: string, source: PersistenceElement): void {
        this.current = new _MgfInput(fileName, source, source, ++this.lastInputId, this.current);
    }

    // Reads the given input next, until it is popped
    /// BORROW: `sourceRef`: source of the caller; must stay valid until it is popped
    public pushReference(fileName: string, sourceRef: PersistenceElement): void {
        this.current = new _MgfInput(fileName, null, sourceRef, ++this.lastInputId, this.current);
    }

    // Closes the current input; the one that included it is read again
    public pop(): void {
        if (this.current === null) {
            return;
        }
        /// OWN: input taken out of the stack; released at the end of this function
        const closed = this.current;
        this.current = closed.getPrevious();
        closed.close();
    }
}
