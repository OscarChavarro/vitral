package vsdk.toolkit.io.geometry.vrml;


/* ENUM WrlStatementKind: move to WrlStatementKind.java */

enum WrlStatementKind {
    WRL_NODE_STATEMENT,
    WRL_PROTO_STATEMENT,
    WRL_ROUTE_STATEMENT
}

/**
One statement of a VRML file, of a PROTO body or of a node body, in the
order it was written: a node (a root node, or a `USE` of one), a PROTO or
EXTERNPROTO declaration, or a ROUTE. The objects belong to the
`WrlDocument`.
*/
public class WrlStatement {
    private WrlStatementKind kind;

    /// ARENA: node of the document tables; released with its `WrlDocument`; null for other
    /// statements.
    private WrlNode nodeRef;

    /// ARENA: prototype of the document tables; released with its `WrlDocument`; null for other
    /// statements.
    private WrlPrototype prototypeRef;

    /// ARENA: route of the document tables; released with its `WrlDocument`; null for other
    /// statements.
    private WrlRoute routeRef;

    /// ARENA: `inNodeRef`: node of the document tables; released with its `WrlDocument`; may be
    /// null.
    /// ARENA: `inPrototypeRef`: prototype of the document tables; released with its `WrlDocument`;
    /// may be null.
    /// ARENA: `inRouteRef`: route of the document tables; released with its `WrlDocument`; may be
    /// null.
    private WrlStatement(WrlStatementKind inKind, WrlNode inNodeRef, WrlPrototype inPrototypeRef, WrlRoute inRouteRef)
    {
        this.kind = inKind;
        this.nodeRef = inNodeRef;
        this.prototypeRef = inPrototypeRef;
        this.routeRef = inRouteRef;
        
    }

    public WrlStatement()
    {
        this.kind = WrlStatementKind.WRL_NODE_STATEMENT;
        this.nodeRef = null;
        this.prototypeRef = null;
        this.routeRef = null;
        
    }

    /// ARENA: `nodeRef`: node of the document tables; released with its `WrlDocument`.
    public static WrlStatement ofNode(WrlNode nodeRef)
    {
        return new WrlStatement(WrlStatementKind.WRL_NODE_STATEMENT, nodeRef, null, null);
    }

    /// ARENA: `prototypeRef`: prototype of the document tables; released with its `WrlDocument`.
    public static WrlStatement ofPrototype(WrlPrototype prototypeRef)
    {
        return new WrlStatement(WrlStatementKind.WRL_PROTO_STATEMENT, null, prototypeRef, null);
    }

    /// ARENA: `routeRef`: route of the document tables; released with its `WrlDocument`.
    public static WrlStatement ofRoute(WrlRoute routeRef)
    {
        return new WrlStatement(WrlStatementKind.WRL_ROUTE_STATEMENT, null, null, routeRef);
    }

    public WrlStatementKind getKind()
    {
        return kind;
    }

    /// ARENA (return): node of the document tables; released with its `WrlDocument`; may be null.
    public WrlNode getNode()
    {
        return nodeRef;
    }

    /// ARENA (return): prototype of the document tables; released with its `WrlDocument`; may be
    /// null.
    public WrlPrototype getPrototype()
    {
        return prototypeRef;
    }

    /// ARENA (return): route of the document tables; released with its `WrlDocument`; may be null.
    public WrlRoute getRoute()
    {
        return routeRef;
    }
}
