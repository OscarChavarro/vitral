import { Matrix4x4d, SimpleBody, Vector3Dd, type Ray } from "@vitral/base";
import type { DeviceModelPart } from "./DeviceModels";

/** Where something is and where it looks to */
export interface PlacedPose {
    readonly position: Vector3Dd;
    readonly rotation: Matrix4x4d;
}

/** Something of a world with a place, an orientation and a model: what a gizmo moves and turns */
export abstract class PlacedModel {
    private bodies: SimpleBody[] = [];
    private rotation: Matrix4x4d;

    /**
    It is put looking to the center of the world, horizontally.
    @param id the one that it has in the environment that keeps it, or nothing when only the page has it
    */
    protected constructor(
        private name: string,
        private position: Vector3Dd,
        private readonly id = "",
    ) {
        const isAtTheCenter = Math.hypot(position.x(), position.y()) < 1.0e-6;
        // At the center it looks to where the world is first seen from
        const heading = isAtTheCenter ? -Math.PI / 2.0 : Math.atan2(-position.y(), -position.x());
        this.rotation = new Matrix4x4d().axisRotation(heading, 0.0, 0.0, 1.0);
    }

    /** Radius of the circle that marks it on the floor, in meters */
    public abstract getRadius(): number;

    /** The point over it where its name is written */
    public abstract getTop(): Vector3Dd;

    public getId(): string {
        return this.id;
    }

    public getName(): string {
        return this.name;
    }

    public setName(newName: string): void {
        this.name = newName;
    }

    public getPosition(): Vector3Dd {
        return this.position;
    }

    public setPosition(newPosition: Vector3Dd): void {
        this.position = newPosition;
        this.placeBodies();
    }

    /** Its orientation, without translation: its front looks to its own X axis */
    public getRotation(): Matrix4x4d {
        return this.rotation;
    }

    public setRotation(newRotation: Matrix4x4d): void {
        this.rotation = newRotation;
        this.placeBodies();
    }

    public getPose(): PlacedPose {
        return { position: this.getPosition(), rotation: this.getRotation() };
    }

    public getBodies(): readonly SimpleBody[] {
        return this.bodies;
    }

    /** Gives it the pieces of its model, which are shared by the ones of its kind */
    public setModel(parts: readonly DeviceModelPart[]): void {
        this.bodies = parts.map((part) => {
            const body = new SimpleBody();
            body.setGeometryReference(part.mesh);
            body.setMaterialReference(part.material);
            return body;
        });
        this.placeBodies();
    }

    /** The distance from the start of a ray to its model, or null when the ray does not touch it */
    public intersect(ray: Ray): number | null {
        let nearest: number | null = null;
        for (const body of this.bodies) {
            const hit = body.doIntersectionFirstHit(ray);
            if (hit !== null && (nearest === null || hit.getT() < nearest)) {
                nearest = hit.getT();
            }
        }
        return nearest;
    }

    private placeBodies(): void {
        for (const body of this.bodies) {
            body.setPosition(this.position);
            body.setRotation(this.rotation);
            body.setRotationInverse(this.rotation.invert());
        }
    }
}
