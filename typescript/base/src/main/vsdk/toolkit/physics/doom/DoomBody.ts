/**
A body that moves on a map of the Doom engine, as the object of the player:
its position, its momentum, the angle it faces, its size and the floor and
the ceiling that it found at its position.  All of it is in the fixed point
of the engine, in map units; the angle is an unsigned binary angle
*/
export class DoomBody {
    private x: number;
    private y: number;
    private z: number;
    private momentumX: number;
    private momentumY: number;
    private momentumZ: number;
    private angle: number;
    private readonly radius: number;
    private readonly height: number;
    private floorZ: number;
    private ceilingZ: number;

    /**
    A body at rest standing on the floor
    */
    public constructor(
        inX: number,
        inY: number,
        inAngle: number,
        inRadius: number,
        inHeight: number,
        inFloorZ: number,
        inCeilingZ: number,
    ) {
        this.x = inX;
        this.y = inY;
        this.z = inFloorZ;
        this.momentumX = 0;
        this.momentumY = 0;
        this.momentumZ = 0;
        this.angle = inAngle >>> 0;
        this.radius = inRadius;
        this.height = inHeight;
        this.floorZ = inFloorZ;
        this.ceilingZ = inCeilingZ;
    }

    public getX(): number {
        return this.x;
    }

    public getY(): number {
        return this.y;
    }

    public getZ(): number {
        return this.z;
    }

    public getMomentumX(): number {
        return this.momentumX;
    }

    public getMomentumY(): number {
        return this.momentumY;
    }

    public getMomentumZ(): number {
        return this.momentumZ;
    }

    public getAngle(): number {
        return this.angle;
    }

    public getRadius(): number {
        return this.radius;
    }

    public getHeight(): number {
        return this.height;
    }

    public getFloorZ(): number {
        return this.floorZ;
    }

    public getCeilingZ(): number {
        return this.ceilingZ;
    }

    /**
    Puts the body at a new position of the plane, with the floor and the
    ceiling found there
    */
    public moveTo(inX: number, inY: number, inFloorZ: number, inCeilingZ: number): void {
        this.x = inX;
        this.y = inY;
        this.floorZ = inFloorZ;
        this.ceilingZ = inCeilingZ;
    }

    public setZ(inZ: number): void {
        this.z = inZ;
    }

    public setMomentum(inX: number, inY: number): void {
        this.momentumX = inX;
        this.momentumY = inY;
    }

    public setMomentumZ(inZ: number): void {
        this.momentumZ = inZ;
    }

    public setAngle(inAngle: number): void {
        this.angle = inAngle >>> 0;
    }
}
