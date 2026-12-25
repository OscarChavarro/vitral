package vsdk.toolkit.io.geometry.mgf;

/**
The stack of open "xf" transforms: the current one is the innermost, each
context keeps its arguments and its array, and previous links the enclosing
ones.
*/
public class _MgfTransformStack {
    /// OWN: top context, linked to the ones below; each one released in `pop`.
    private _MgfTransformContext current;

    public _MgfTransformStack()
    {
        current = null;
    }

    // The innermost open transform, or null when there is none
    /// BORROW (return): top context of the stack, or null; valid until `pop`.
    public _MgfTransformContext getCurrent()
    {
        return current;
    }

    /// OWN: `transform`: ownership passes to this stack; released with it.
    public void push(_MgfTransformContext transform)
    {
        transform.setPrevious(current);
        current = transform;
    }

    // Removes the innermost transform
    public void pop()
    {
        /// OWN: context taken out of the stack; used only in this method.
        _MgfTransformContext popped = current;
        current = popped.getPrevious();
    }

    // Cumulative argument count of a context and the enclosing ones
    /// BORROW: `transformRef`: valid during the call.
    public static int argumentCountFor(_MgfTransformContext transformRef)
    {
        return transformRef == null ? 0 : transformRef.getArgumentCount();
    }
}
