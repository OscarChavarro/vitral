import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfMaterial } from "./MgfMaterial.js";
import { MgfMaterialDefinition } from "./MgfMaterialDefinition.js";

/**
The materials given to the scene builder, and the one the faces being read
use. The definitions are kept in definition order: the index of one is
the builder's material handle.
*/
export class _MgfMaterialSelection {
    /// OWN: part of this object; released with it
    private readonly initialMaterial: MgfMaterialDefinition;
    /// ARENA: definition of the `definitions` list, or `initialMaterial`; released with this object
    private currentMaterialRef: MgfMaterialDefinition;
    private currentMaterialName: string;
    /// OWN: elements are part of this object; released with it
    private readonly definitions: ArrayList<MgfMaterialDefinition>;

    // The material of the faces read before any material is used: the scene
    // builder's material with handle -1
    public constructor(initialName: string, initialSided: boolean) {
        this.initialMaterial = new MgfMaterialDefinition(initialName, new MgfMaterial(), initialSided);
        this.currentMaterialRef = this.initialMaterial;
        this.currentMaterialName = "";
        this.definitions = new ArrayList<MgfMaterialDefinition>();
    }

    // Material of the faces being read: the initial material or one of the definitions
    /// ARENA (return): definition of the `definitions` list or the initial one; valid while this object lives
    public getCurrentMaterial(): MgfMaterialDefinition {
        return this.currentMaterialRef;
    }

    /// ARENA: `materialRef`: definition of this object
    public setCurrentMaterial(materialRef: MgfMaterialDefinition): void {
        this.currentMaterialRef = materialRef;
    }

    // Name of the current material context; empty when it is unnamed
    public getCurrentMaterialName(): string {
        return this.currentMaterialName;
    }

    public setCurrentMaterialName(name: string): void {
        this.currentMaterialName = name;
    }

    // Keeps a definition; returns its index
    /// OWN: `definition`: ownership passes to the `definitions` list; released with it
    public addDefinition(definition: MgfMaterialDefinition): number {
        this.definitions.add(definition);
        return this.definitions.size() - 1;
    }

    public getNumberOfDefinitions(): number {
        return this.definitions.size();
    }

    /// ARENA (return): definition of the `definitions` list; valid while this object lives
    public getDefinition(index: number): MgfMaterialDefinition {
        return this.definitions.get(index);
    }
}
