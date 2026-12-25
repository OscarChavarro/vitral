import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { Material } from "../material/Material.js";
import { RayBoundary } from "../geometry/element/RayBoundary.js";
import { RayCrossing } from "../geometry/element/RayCrossing.js";
import type { RayCrossingBody } from "../geometry/element/RayCrossingBody.js";
import type { RayCrossingKind } from "../geometry/element/RayCrossingKind.js";
import type { RayCrossingSink } from "../geometry/element/RayCrossingSink.js";
import { RayInstanceStep } from "../geometry/element/RayInstanceStep.js";
import type { SceneSolid } from "./SceneSolid.js";

// Buffers events so a failed source query never emits a partial result.
export class InstanceRayCrossingBuffer implements RayCrossingSink {
    private readonly boundaries = new ArrayList<RayBoundary>();
    private readonly kinds = new ArrayList<RayCrossingKind>();
    /// BORROW: bodies of the events received or the body of this buffer, owned by the scene; valid during the ray query
    private readonly bodies = new ArrayList<RayCrossingBody | null>();
    /// BORROW: materials of the events received or the one of this buffer, owned by their bodies; valid during the ray
    /// query
    private readonly materials = new ArrayList<Material | null>();
    private readonly instance: RayInstanceStep;
    /// BORROW: body that emits the crossings; valid during the ray query
    private readonly bodyRef: SceneSolid | null;
    /// BORROW: material of the body that emits the crossings, may be null; valid during the ray query
    private readonly materialRef: Material | null;
    private failed: boolean;

    /// BORROW: `appearanceRef`: kept in attribute `materialRef`
    public constructor(value: RayInstanceStep, owner: SceneSolid | null, appearanceRef: Material | null) {
        this.instance = new RayInstanceStep(value);
        this.bodyRef = owner;
        this.materialRef = appearanceRef;
        this.failed = false;
    }

    public crossing(event: RayCrossing): void {
        if (this.failed) return;
        const boundary = new RayBoundary(event);
        if (
            !boundary.appendInstance(this.instance) ||
            !this.boundaries.add(boundary) ||
            !this.kinds.add(event.getKind()) ||
            !this.bodies.add(event.getBody() ? event.getBody()! : this.bodyRef) ||
            !this.materials.add(event.getMaterial() ? event.getMaterial()! : this.materialRef)
        )
            this.failed = true;
    }

    public isValid(): boolean {
        return !this.failed;
    }

    public deliver(sink: RayCrossingSink): void {
        if (this.failed) return;
        for (let i = 0; i < this.boundaries.size(); ++i) {
            const event = new RayCrossing(
                this.boundaries.get(i).getT(),
                this.boundaries.get(i).getGeometry(),
                this.kinds.get(i),
            );
            // static_cast<RayBoundary&>(event) = boundaries[i]
            RayBoundary.prototype.assign.call(event, this.boundaries.get(i));
            event.setBody(this.bodies.get(i));
            event.setMaterial(this.materials.get(i));
            sink.crossing(event);
        }
    }
}
