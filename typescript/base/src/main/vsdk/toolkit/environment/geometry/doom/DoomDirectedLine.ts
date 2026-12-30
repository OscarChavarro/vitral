import { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";

/**
A line of the map plane in fixed point, given by one of its points and its
direction: a trace, a partition or the line of a wall
*/
export class DoomDirectedLine {
    private readonly origin: Vector2Di;
    private readonly direction: Vector2Di;

    public constructor(inX: number, inY: number, inDirectionX: number, inDirectionY: number) {
        this.origin = new Vector2Di(inX, inY);
        this.direction = new Vector2Di(inDirectionX, inDirectionY);
    }

    public getX(): number {
        return this.origin.x();
    }

    public getY(): number {
        return this.origin.y();
    }

    public getDirectionX(): number {
        return this.direction.x();
    }

    public getDirectionY(): number {
        return this.direction.y();
    }
}
