package vsdk.toolkit.io.geometry.mgf;

import vsdk.toolkit.io.PersistenceElement;

/**
The inputs being read: the scene and the files it includes, innermost
current. Each input gets an id of its own.
*/
public class _MgfInputStack {
    /// OWN: top input, linked to the ones below; each one released in `pop`.
    private _MgfInput current;
    private int lastInputId;
    /// BORROW: resolver of the caller of `MgfReader.read`, or null; must outlive the read.
    private final MgfIncludeResolver includeResolverRef;

    // @param inIncludeResolverRef opens the files of "i" entities (not owned); null when there is none
    /// BORROW: `inIncludeResolverRef`: resolver of the caller of `MgfReader.read`, or null; must
    /// outlive the read.
    public _MgfInputStack(MgfIncludeResolver inIncludeResolverRef)
    {
        current = null;
        lastInputId = 0;
        includeResolverRef = inIncludeResolverRef;
    }

    // The input being read, or null when there is none
    /// BORROW (return): top input of the stack, or null; valid until `pop`.
    public _MgfInput getCurrent()
    {
        return current;
    }

    /// BORROW (return): resolver of the caller of `MgfReader.read`, or null.
    public MgfIncludeResolver getIncludeResolver()
    {
        return includeResolverRef;
    }

    // Reads the given input next, until it is popped, which closes it
    /// OWN: `source`: ownership passes to the new input, which closes it in `pop`.
    public void push(String fileName, PersistenceElement source)
    {
        current = new _MgfInput(fileName, source, source, ++lastInputId, current);
    }

    // Reads the given input of the caller next, until it is popped; it is not closed
    /// BORROW: `sourceRef`: source of the caller; must outlive the input that reads it.
    public void pushReference(String fileName, PersistenceElement sourceRef)
    {
        current = new _MgfInput(fileName, null, sourceRef, ++lastInputId, current);
    }

    // Closes the current input; the one that included it is read again
    public void pop()
    {
        if ( current == null ) {
            return;
        }
        /// OWN: input taken out of the stack; used only in this method.
        _MgfInput closed = current;
        current = closed.getPrevious();
        closed.close();
    }
}
