import { Vector3D } from "./Vector3D.js";

export class Ray {
    private position: Vector3D;
    private direction: Vector3D;

    public constructor(position?: Vector3D, direction?: Vector3D) {
        this.position = position ?? new Vector3D();
        this.direction = direction ?? new Vector3D();
    }

    public getPosition(): Vector3D {
        return this.position;
    }

    public getDirection(): Vector3D {
        return this.direction;
    }
}
