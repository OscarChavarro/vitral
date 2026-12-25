import { HashMap } from "../../../../../java/util/HashMap.js";
import { MgfColor } from "./MgfColor.js";

/**
Named MGF colors (the color contexts of "c"). The registry keeps every named
context (created by create(), dropped by reset()) and the unnamed one;
the current context is one of them.
*/
export class _MgfColorRegistry {
    /// ARENA: color of this registry; released with it
    private readonly namedColors: HashMap<string, MgfColor>;
    /// OWN: part of this object; released with it
    private readonly unNamedColor: MgfColor;
    /// ARENA: color of this registry, or `unNamedColor`; valid until `reset`; null after a failed lookup
    private currentColorRef: MgfColor | null; // null after selecting an undefined name

    public constructor() {
        this.namedColors = new HashMap<string, MgfColor>();
        this.unNamedColor = new MgfColor(MgfColor.getDefault());
        this.currentColorRef = this.unNamedColor;
    }

    // The named context, or null when none has that name
    /// ARENA (return): color of this registry, or null; valid until `reset`
    public find(name: string): MgfColor | null {
        return this.namedColors.get(name) ?? null;
    }

    // Creates and registers a new context for a name that find() does not know
    /// ARENA (return): new color of this registry; released with it
    public create(name: string): MgfColor {
        /// OWN: handed to list `namedColors`, returned to the caller
        const color = new MgfColor();
        this.namedColors.put(name, color);
        return color;
    }

    // The context the color entities change
    /// ARENA (return): color of the registry, or null; valid until `reset`
    public getCurrentColor(): MgfColor | null {
        return this.currentColorRef;
    }

    /// ARENA: `colorRef`: color of this registry, or null
    public setCurrent(colorRef: MgfColor | null): void {
        this.currentColorRef = colorRef;
    }

    // The unnamed context, cleared to the default color, becomes the current one
    public selectUnnamed(): void {
        this.unNamedColor.assign(MgfColor.getDefault());
        this.currentColorRef = this.unNamedColor;
    }

    public reset(): void {
        this.unNamedColor.assign(MgfColor.getDefault());
        this.currentColorRef = this.unNamedColor;
        this.namedColors.clear();
    }
}
