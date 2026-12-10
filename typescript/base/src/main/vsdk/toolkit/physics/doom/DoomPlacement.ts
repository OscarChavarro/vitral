/**
What a body finds at a position of a map (P_CheckPosition): whether no
wall stops it there, the highest floor and the lowest ceiling of the
sectors that it touches, and the lowest floor (where it could fall down)
*/
export class DoomPlacement {
    private readonly free: boolean;
    private readonly floorZ: number;
    private readonly ceilingZ: number;
    private readonly dropOffZ: number;

    public constructor(inFree: boolean, inFloorZ: number, inCeilingZ: number, inDropOffZ: number) {
        this.free = inFree;
        this.floorZ = inFloorZ;
        this.ceilingZ = inCeilingZ;
        this.dropOffZ = inDropOffZ;
    }

    /**
    False when a one sided line or a line that blocks crosses the body
    */
    public isFree(): boolean {
        return this.free;
    }

    public getFloorZ(): number {
        return this.floorZ;
    }

    public getCeilingZ(): number {
        return this.ceilingZ;
    }

    public getDropOffZ(): number {
        return this.dropOffZ;
    }
}
