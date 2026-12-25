package vsdk.toolkit.io.geometry.mgf;

import java.util.HashMap;

/**
Named MGF colors (the color contexts of "c"). The registry keeps every named
context (created by create(), dropped by reset()) and the unnamed one;
the current context is one of them.
*/
public class _MgfColorRegistry {
    /// OWN: the values belong to this registry; released with it, or in `reset`.
    private final HashMap<String, MgfColor> namedColors;
    /// OWN: part of this object; released with it.
    private final MgfColor unNamedColor;
    /// ARENA: color of `namedColors`, or `unNamedColor`; valid until `reset`; null after a failed
    /// lookup.
    private MgfColor currentColorRef;

    public _MgfColorRegistry()
    {
        namedColors = new HashMap<String, MgfColor>();
        unNamedColor = new MgfColor(MgfColor.getDefault());
        currentColorRef = unNamedColor;
    }

    // The named context, or null when none has that name
    /// ARENA (return): color of `namedColors`, or null; valid until `reset`.
    public MgfColor find(String name)
    {
        return namedColors.get(name);
    }

    // Creates and registers a new context for a name that find() does not know
    /// ARENA (return): new color; the registry holds it in `namedColors` until `reset`.
    public MgfColor create(String name)
    {
        /// OWN: handed to `namedColors`, returned to the caller.
        MgfColor color = new MgfColor();
        namedColors.put(name, color);
        return color;
    }

    // The context the color entities change
    /// ARENA (return): color of the registry, or null; valid until `reset`.
    public MgfColor getCurrentColor()
    {
        return currentColorRef;
    }

    /// ARENA: `colorRef`: color of this registry, or null.
    public void setCurrent(MgfColor colorRef)
    {
        currentColorRef = colorRef;
    }

    // The unnamed context, cleared to the default color, becomes the current one
    public void selectUnnamed()
    {
        unNamedColor.assign(MgfColor.getDefault());
        currentColorRef = unNamedColor;
    }

    public void reset()
    {
        unNamedColor.assign(MgfColor.getDefault());
        currentColorRef = unNamedColor;
        namedColors.clear();
    }
}
