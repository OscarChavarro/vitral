package vsdk.toolkit.io;

/**
The place in the code of a persistence class that asked for the operation
of a `PersistenceEvent`: the innermost stack frame outside the persistence
elements.
@param file the source file name, or null when it is not known
@param line the line number, or -1 when it is not known
*/
public record PersistenceCallSite(String className, String method,
    String file, int line)
{
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
