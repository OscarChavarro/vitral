import { HashMap } from "../../../../../java/util/HashMap.js";
import { MgfMaterial } from "./MgfMaterial.js";
import { _MgfMaterialContext } from "./_MgfMaterialContext.js";

/**
Named MGF material contexts. The registry keeps every named context (created
by create(), dropped by reset()); the default and unnamed contexts are
the registry's own, and currentMaterialContext is one of them or a named
context.
*/
export class _MgfMaterialRegistry {
    /// ARENA: material of this registry; released with it
    private readonly namedMaterials: HashMap<string, _MgfMaterialContext>;
    private readonly defaultMaterialContext: _MgfMaterialContext;
    private readonly unNamedMaterialContext: _MgfMaterialContext;
    /// ARENA: material of this registry, or the unnamed one of this object; valid until `reset`; may be null
    private currentMaterialContextRef: _MgfMaterialContext | null; // null after selecting an undefined name

    public constructor() {
        this.namedMaterials = new HashMap<string, _MgfMaterialContext>();
        this.defaultMaterialContext = new _MgfMaterialContext(new MgfMaterial(), 1);
        this.unNamedMaterialContext = new _MgfMaterialContext();
        this.unNamedMaterialContext.assign(this.defaultMaterialContext);
        this.currentMaterialContextRef = this.unNamedMaterialContext;
    }

    // The named context, or null when none has that name
    /// ARENA (return): material of this registry, or null; valid until `reset`
    public find(name: string): _MgfMaterialContext | null {
        return this.namedMaterials.get(name) ?? null;
    }

    // Creates and registers a new context for a name that find() does not know
    /// ARENA (return): new material of this registry; released with it
    public create(name: string): _MgfMaterialContext {
        /// OWN: handed to list `namedMaterials`, returned to the caller
        const material = new _MgfMaterialContext();
        this.namedMaterials.put(name, material);
        return material;
    }

    // The context the material entities change
    /// ARENA (return): material of the registry, or null; valid until `reset`
    public getCurrentMaterialContext(): _MgfMaterialContext | null {
        return this.currentMaterialContextRef;
    }

    /// ARENA: `materialRef`: material of this registry, or null
    public setCurrent(materialRef: _MgfMaterialContext | null): void {
        this.currentMaterialContextRef = materialRef;
    }

    // The default material: a perfect two-sided black absorber
    public getDefaultMaterialContext(): _MgfMaterialContext {
        return this.defaultMaterialContext;
    }

    // The unnamed context, cleared to the default material, becomes the current one
    /// ARENA (return): the unnamed material, an attribute of the registry; valid while it lives
    public selectUnnamed(): _MgfMaterialContext {
        this.unNamedMaterialContext.assign(this.defaultMaterialContext);
        this.currentMaterialContextRef = this.unNamedMaterialContext;
        return this.unNamedMaterialContext;
    }

    public reset(): void {
        this.unNamedMaterialContext.assign(this.defaultMaterialContext);
        this.currentMaterialContextRef = this.unNamedMaterialContext;
        this.namedMaterials.clear();
    }
}
