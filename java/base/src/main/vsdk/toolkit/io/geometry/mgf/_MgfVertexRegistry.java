package vsdk.toolkit.io.geometry.mgf;

import java.util.HashMap;

/**
Named MGF vertex contexts. The registry keeps every named context (created by
create(), dropped by reset()); find() returns them by name. The default and
unnamed contexts are the registry's own, and currentVertex is one of them or
a named context.
*/
public class _MgfVertexRegistry {
    /// OWN: the values belong to this registry; released with it, or in `reset`.
    private final HashMap<String, _MgfVertexContext> namedVertices;
    private final _MgfVertexContext defaultVertexContext;
    private final _MgfVertexContext unNamedVertexContext;
    /// ARENA: vertex of `namedVertices`, or the unnamed one of this object; valid until `reset`;
    /// may be null.
    private _MgfVertexContext currentVertexRef;

    public _MgfVertexRegistry()
    {
        namedVertices = new HashMap<String, _MgfVertexContext>();
        defaultVertexContext = _MgfVertexContext.defaultVertex();
        unNamedVertexContext = new _MgfVertexContext();
        unNamedVertexContext.assign(defaultVertexContext);
        currentVertexRef = unNamedVertexContext;
    }

    // The named context, or null when none has that name
    /// ARENA (return): vertex of `namedVertices`, or null; valid until `reset`.
    public _MgfVertexContext find(String name)
    {
        return namedVertices.get(name);
    }

    // Creates and registers a new context for a name that find() does not know
    /// ARENA (return): new vertex; the registry holds it in `namedVertices` until `reset`.
    public _MgfVertexContext create(String name)
    {
        /// OWN: handed to `namedVertices`, returned to the caller.
        _MgfVertexContext vertex = new _MgfVertexContext();
        namedVertices.put(name, vertex);
        return vertex;
    }

    // The context the vertex entities change
    /// ARENA (return): vertex of the registry, or null; valid until `reset`.
    public _MgfVertexContext getCurrentVertex()
    {
        return currentVertexRef;
    }

    /// ARENA: `vertexRef`: vertex of this registry, or null.
    public void setCurrent(_MgfVertexContext vertexRef)
    {
        currentVertexRef = vertexRef;
    }

    // The default vertex: the origin, with no normal
    public _MgfVertexContext getDefaultVertexContext()
    {
        return defaultVertexContext;
    }

    // The unnamed context, cleared to the default vertex, becomes the current one
    /// ARENA (return): the unnamed vertex, an attribute of the registry; valid while it lives.
    public _MgfVertexContext selectUnnamed()
    {
        unNamedVertexContext.assign(defaultVertexContext);
        currentVertexRef = unNamedVertexContext;
        return currentVertexRef;
    }

    public void reset()
    {
        unNamedVertexContext.assign(defaultVertexContext);
        currentVertexRef = unNamedVertexContext;
        namedVertices.clear();
    }
}
