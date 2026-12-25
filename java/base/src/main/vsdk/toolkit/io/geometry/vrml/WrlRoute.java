package vsdk.toolkit.io.geometry.vrml;


/**
`ROUTE from.eventOut TO to.eventIn` (VRML 97, 4.10.2). Routes are kept so
that documents can be written back; they are never executed.
*/
public class WrlRoute {
    /// ARENA: node of the document tables; released with its `WrlDocument`.
    private WrlNode fromNodeRef;

    private String fromEvent;

    /// ARENA: node of the document tables; released with its `WrlDocument`.
    private WrlNode toNodeRef;

    private String toEvent;

    private int line;

    /// ARENA: `inFromNodeRef`, `inToNodeRef`: node of the document tables; released with its
    /// `WrlDocument`.
    public WrlRoute(WrlNode inFromNodeRef, String inFromEvent, WrlNode inToNodeRef, String inToEvent, int inLine)
    {
        this.fromNodeRef = inFromNodeRef;
        this.fromEvent = inFromEvent;
        this.toNodeRef = inToNodeRef;
        this.toEvent = inToEvent;
        this.line = inLine;
        
    }

    /// ARENA (return): node of the document tables; released with its `WrlDocument`.
    public WrlNode getFromNode()
    {
        return fromNodeRef;
    }

    public String getFromEvent()
    {
        return fromEvent;
    }

    /// ARENA (return): node of the document tables; released with its `WrlDocument`.
    public WrlNode getToNode()
    {
        return toNodeRef;
    }

    public String getToEvent()
    {
        return toEvent;
    }

    public int getLine()
    {
        return line;
    }
}
