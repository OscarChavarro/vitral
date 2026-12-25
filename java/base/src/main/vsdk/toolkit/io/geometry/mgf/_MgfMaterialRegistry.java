package vsdk.toolkit.io.geometry.mgf;

import java.util.HashMap;

/**
Named MGF material contexts. The registry keeps every named context (created
by create(), dropped by reset()); the default and unnamed contexts are
the registry's own, and currentMaterialContext is one of them or a named
context.
*/
public class _MgfMaterialRegistry {
    /// OWN: the values belong to this registry; released with it, or in `reset`.
    private final HashMap<String, _MgfMaterialContext> namedMaterials;
    private final _MgfMaterialContext defaultMaterialContext;
    private final _MgfMaterialContext unNamedMaterialContext;
    /// ARENA: material of `namedMaterials`, or the unnamed one of this object; valid until `reset`;
    /// may be null.
    private _MgfMaterialContext currentMaterialContextRef;

    public _MgfMaterialRegistry()
    {
        namedMaterials = new HashMap<String, _MgfMaterialContext>();
        defaultMaterialContext = new _MgfMaterialContext(new MgfMaterial(), 1);
        unNamedMaterialContext = new _MgfMaterialContext();
        unNamedMaterialContext.assign(defaultMaterialContext);
        currentMaterialContextRef = unNamedMaterialContext;
    }

    // The named context, or null when none has that name
    /// ARENA (return): material of `namedMaterials`, or null; valid until `reset`.
    public _MgfMaterialContext find(String name)
    {
        return namedMaterials.get(name);
    }

    // Creates and registers a new context for a name that find() does not know
    /// ARENA (return): new material; the registry holds it in `namedMaterials` until `reset`.
    public _MgfMaterialContext create(String name)
    {
        /// OWN: handed to `namedMaterials`, returned to the caller.
        _MgfMaterialContext material = new _MgfMaterialContext();
        namedMaterials.put(name, material);
        return material;
    }

    // The context the material entities change
    /// ARENA (return): material of the registry, or null; valid until `reset`.
    public _MgfMaterialContext getCurrentMaterialContext()
    {
        return currentMaterialContextRef;
    }

    /// ARENA: `materialRef`: material of this registry, or null.
    public void setCurrent(_MgfMaterialContext materialRef)
    {
        currentMaterialContextRef = materialRef;
    }

    // The default material: a perfect two-sided black absorber
    public _MgfMaterialContext getDefaultMaterialContext()
    {
        return defaultMaterialContext;
    }

    // The unnamed context, cleared to the default material, becomes the current one
    /// ARENA (return): the unnamed material, an attribute of the registry; valid while it lives.
    public _MgfMaterialContext selectUnnamed()
    {
        unNamedMaterialContext.assign(defaultMaterialContext);
        currentMaterialContextRef = unNamedMaterialContext;
        return currentMaterialContextRef;
    }

    public void reset()
    {
        unNamedMaterialContext.assign(defaultMaterialContext);
        currentMaterialContextRef = unNamedMaterialContext;
        namedMaterials.clear();
    }
}
