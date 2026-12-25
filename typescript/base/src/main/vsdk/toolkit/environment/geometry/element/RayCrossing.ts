import type { Geometry } from "../Geometry.js";
import type { Material } from "../../material/Material.js";
import type { RayCrossingBody } from "./RayCrossingBody.js";
import type { RayCrossingKind } from "./RayCrossingKind.js";
import { RayBoundary } from "./RayBoundary.js";

// Leaf identity and optional instance/material attribution; pointers are borrowed.
export class RayCrossing extends RayBoundary {
    private kind: RayCrossingKind;
    /// BORROW: body of the scene that was hit; valid while the scene lives
    private bodyRef: RayCrossingBody | null = null;
    /// BORROW: material of the body that was hit; valid while the scene lives
    private materialRef: Material | null = null;
    /// BORROW: `geometryRef`: kept in attribute `geometryRef`
    public constructor(t: number, geometryRef: Geometry | null, kind: RayCrossingKind);
    /** C++ copy constructor. */
    public constructor(other: RayCrossing);
    public constructor(t: number | RayCrossing, geometryRef: Geometry | null = null, kind?: RayCrossingKind) {
        if (t instanceof RayCrossing) {
            super(t);
            this.kind = t.kind;
            this.bodyRef = t.bodyRef;
            this.materialRef = t.materialRef;
            return;
        }
        super(t, geometryRef);
        this.kind = kind!;
    }
    /** C++ copy assignment. */
    public override assign(other: RayBoundary): RayCrossing {
        super.assign(other);
        if (other instanceof RayCrossing) {
            this.kind = other.kind;
            this.bodyRef = other.bodyRef;
            this.materialRef = other.materialRef;
        }
        return this;
    }

    public getKind(): RayCrossingKind {
        return this.kind;
    }

    /// BORROW (return): attribute `bodyRef`
    public getBody(): RayCrossingBody | null {
        return this.bodyRef;
    }

    /// BORROW: `valueRef`: kept in attribute `bodyRef`
    public setBody(valueRef: RayCrossingBody | null): void {
        this.bodyRef = valueRef;
    }

    /// BORROW (return): attribute `materialRef`
    public getMaterial(): Material | null {
        return this.materialRef;
    }

    /// BORROW: `valueRef`: kept in attribute `materialRef`
    public setMaterial(valueRef: Material | null): void {
        this.materialRef = valueRef;
    }
}
