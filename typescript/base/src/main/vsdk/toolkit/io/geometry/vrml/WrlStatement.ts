import type { WrlNode } from "./WrlNode.js";
import type { WrlPrototype } from "./WrlPrototype.js";
import type { WrlRoute } from "./WrlRoute.js";

/* ENUM WrlStatementKind: move to WrlStatementKind.java */

export enum WrlStatementKind {
    WRL_NODE_STATEMENT,
    WRL_PROTO_STATEMENT,
    WRL_ROUTE_STATEMENT,
}

/**
One statement of a VRML file, of a PROTO body or of a node body, in the
order it was written: a node (a root node, or a `USE` of one), a PROTO or
EXTERNPROTO declaration, or a ROUTE. The objects belong to the
`WrlDocument`.
*/
export class WrlStatement {
    private kind!: WrlStatementKind;

    /// ARENA: node of the document tables; released with its `WrlDocument`; null for other statements
    private nodeRef!: WrlNode | null;

    /// ARENA: prototype of the document tables; released with its `WrlDocument`; null for other statements
    private prototypeRef!: WrlPrototype | null;

    /// ARENA: route of the document tables; released with its `WrlDocument`; null for other statements
    private routeRef!: WrlRoute | null;

    /// ARENA: `inNodeRef`: node of the document tables; released with its `WrlDocument`; may be null
    /// ARENA: `inPrototypeRef`: prototype of the document tables; released with its `WrlDocument`; may be null
    /// ARENA: `inRouteRef`: route of the document tables; released with its `WrlDocument`; may be null
    public constructor(
        inKind: WrlStatementKind,
        inNodeRef: WrlNode | null,
        inPrototypeRef: WrlPrototype | null,
        inRouteRef: WrlRoute | null,
    );
    public constructor();
    public constructor(...args: unknown[]) {
        if (args.length === 4) {
            this.construct0(
                args[0] as WrlStatementKind,
                args[1] as WrlNode | null,
                args[2] as WrlPrototype | null,
                args[3] as WrlRoute | null,
            );
        } else {
            this.construct1();
        }
    }

    /// ARENA: `inNodeRef`: kept in attribute `nodeRef`
    /// ARENA: `inPrototypeRef`: kept in attribute `prototypeRef`
    /// ARENA: `inRouteRef`: kept in attribute `routeRef`
    private construct0(
        inKind: WrlStatementKind,
        inNodeRef: WrlNode | null,
        inPrototypeRef: WrlPrototype | null,
        inRouteRef: WrlRoute | null,
    ): void {
        this.kind = inKind;
        this.nodeRef = inNodeRef;
        this.prototypeRef = inPrototypeRef;
        this.routeRef = inRouteRef;
    }

    private construct1(): void {
        this.kind = WrlStatementKind.WRL_NODE_STATEMENT;
        this.nodeRef = null;
        this.prototypeRef = null;
        this.routeRef = null;
    }

    /// ARENA: `nodeRef`: node of the document tables; released with its `WrlDocument`
    public static ofNode(nodeRef: WrlNode): WrlStatement {
        return new WrlStatement(WrlStatementKind.WRL_NODE_STATEMENT, nodeRef, null, null);
    }

    /// ARENA: `prototypeRef`: prototype of the document tables; released with its `WrlDocument`
    public static ofPrototype(prototypeRef: WrlPrototype): WrlStatement {
        return new WrlStatement(WrlStatementKind.WRL_PROTO_STATEMENT, null, prototypeRef, null);
    }

    /// ARENA: `routeRef`: route of the document tables; released with its `WrlDocument`
    public static ofRoute(routeRef: WrlRoute): WrlStatement {
        return new WrlStatement(WrlStatementKind.WRL_ROUTE_STATEMENT, null, null, routeRef);
    }

    public getKind(): WrlStatementKind {
        return this.kind;
    }

    /// ARENA (return): node of the document tables; released with its `WrlDocument`; may be null
    public getNode(): WrlNode | null {
        return this.nodeRef;
    }

    /// ARENA (return): prototype of the document tables; released with its `WrlDocument`; may be null
    public getPrototype(): WrlPrototype | null {
        return this.prototypeRef;
    }

    /// ARENA (return): route of the document tables; released with its `WrlDocument`; may be null
    public getRoute(): WrlRoute | null {
        return this.routeRef;
    }
}
