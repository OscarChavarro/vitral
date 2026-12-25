import { HashMap } from "../../../../../java/util/HashMap.js";
import { _MgfVertexContext } from "./_MgfVertexContext.js";

/**
Named MGF vertex contexts. The registry keeps every named context (created by
create(), dropped by reset()); find() returns them by name. The default and
unnamed contexts are the registry's own, and currentVertex is one of them or
a named context.
*/
export class _MgfVertexRegistry {
    /// ARENA: vertex of this registry; released with it
    private readonly namedVertices: HashMap<string, _MgfVertexContext>;
    private readonly defaultVertexContext: _MgfVertexContext;
    private readonly unNamedVertexContext: _MgfVertexContext;
    /// ARENA: vertex of this registry, or the unnamed one of this object; valid until `reset`; may be null
    private currentVertexRef: _MgfVertexContext | null; // null after selecting an undefined name

    public constructor() {
        this.namedVertices = new HashMap<string, _MgfVertexContext>();
        this.defaultVertexContext = _MgfVertexContext.defaultVertex();
        this.unNamedVertexContext = new _MgfVertexContext();
        this.unNamedVertexContext.assign(this.defaultVertexContext);
        this.currentVertexRef = this.unNamedVertexContext;
    }

    // The named context, or null when none has that name
    /// ARENA (return): vertex of this registry, or null; valid until `reset`
    public find(name: string): _MgfVertexContext | null {
        return this.namedVertices.get(name) ?? null;
    }

    // Creates and registers a new context for a name that find() does not know
    /// ARENA (return): new vertex of this registry; released with it
    public create(name: string): _MgfVertexContext {
        /// OWN: handed to list `namedVertices`, returned to the caller
        const vertex = new _MgfVertexContext();
        this.namedVertices.put(name, vertex);
        return vertex;
    }

    // The context the vertex entities change
    /// ARENA (return): vertex of the registry, or null; valid until `reset`
    public getCurrentVertex(): _MgfVertexContext | null {
        return this.currentVertexRef;
    }

    /// ARENA: `vertexRef`: vertex of this registry, or null
    public setCurrent(vertexRef: _MgfVertexContext | null): void {
        this.currentVertexRef = vertexRef;
    }

    // The default vertex: the origin, with no normal
    public getDefaultVertexContext(): _MgfVertexContext {
        return this.defaultVertexContext;
    }

    // The unnamed context, cleared to the default vertex, becomes the current one
    /// ARENA (return): the unnamed vertex, an attribute of the registry; valid while it lives
    public selectUnnamed(): _MgfVertexContext {
        this.unNamedVertexContext.assign(this.defaultVertexContext);
        this.currentVertexRef = this.unNamedVertexContext;
        return this.unNamedVertexContext;
    }

    public reset(): void {
        this.unNamedVertexContext.assign(this.defaultVertexContext);
        this.currentVertexRef = this.unNamedVertexContext;
        this.namedVertices.clear();
    }
}
