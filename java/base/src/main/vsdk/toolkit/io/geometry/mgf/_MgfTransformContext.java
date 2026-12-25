package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;

/**
An open "xf" entity: its arguments, its arrays and the cumulative
transform of it and the enclosing ones
*/
public class _MgfTransformContext {
    // The arguments of this "xf" entity (without the entity name), as written;
    // an array "-a n" is applied as the iteration "-i counter"
    private final ArrayList<String> arguments;
    /// OWN: part of this object; released with it.
    private final _MgfTransformArray array;
    private final short argumentCount; // Arguments of this context and the enclosing ones
    private _MgfTransform transform; // Cumulative transformation
    private boolean reversed; // The transform mirrors: faces are reversed
    private long id; // Unique transform id
    /// ARENA: context below in the `_MgfTransformStack`; released by the stack when popped.
    private _MgfTransformContext previousRef; // Enclosing transformation context

    // @param inArray null when the entity has no arrays
    /// OWN: `inArray`: ownership passes to this context, which holds it; null without array.
    public _MgfTransformContext(ArrayList<String> inArguments, _MgfTransformArray inArray, short inArgumentCount)
    {
        arguments = new ArrayList<String>(inArguments);
        array = inArray;
        argumentCount = inArgumentCount;
        transform = new _MgfTransform();
        reversed = false;
        id = 0;
        previousRef = null;
    }

    public ArrayList<String> getArguments()
    {
        return arguments;
    }

    /// BORROW (return): attribute of this context, or null; valid while it lives.
    public _MgfTransformArray getArray()
    {
        return array;
    }

    public short getArgumentCount()
    {
        return argumentCount;
    }

    public _MgfTransform getTransform()
    {
        return transform;
    }

    public boolean isReversed()
    {
        return reversed;
    }

    public long getId()
    {
        return id;
    }

    public void setTransform(_MgfTransform inTransform, boolean inReversed, long inId)
    {
        transform = new _MgfTransform(inTransform);
        reversed = inReversed;
        id = inId;
    }

    /// ARENA (return): context below in the `_MgfTransformStack`, or null; released by the stack
    /// when popped.
    public _MgfTransformContext getPrevious()
    {
        return previousRef;
    }

    /// ARENA: `contextRef`: context below in the `_MgfTransformStack`, or null; released by the
    /// stack when popped.
    public void setPrevious(_MgfTransformContext contextRef)
    {
        previousRef = contextRef;
    }
}
