import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
A source of discontinuities (doc/discontinuityMeshing.md, "Sources"): the
union of adjacent coplanar patches of one material and one source level,
as its boundary loops in space (counter clockwise around the normal for an
outer loop), with no collinear vertices, so that its vertices and edges are
the ones that cast discontinuities. Immutable.
*/
export class SourcePolygon {
    private readonly index: number;
    private readonly level: number;
    private readonly normal: Vector3Dd;
    private readonly constant: number;
    private readonly vertices: Vector3Dd[];
    private readonly loopStarts: number[]; // First vertex of each loop
    private readonly members: number[]; // Mesh indices of the patches
    private readonly minimum: Vector3Dd;
    private readonly maximum: Vector3Dd;

    public constructor(
        inIndex: number,
        inLevel: number,
        inNormal: Vector3Dd,
        inConstant: number,
        inVertices: readonly Vector3Dd[],
        inLoopStarts: readonly number[],
        inMembers: readonly number[],
    ) {
        this.index = inIndex;
        this.level = inLevel;
        this.normal = inNormal;
        this.constant = inConstant;
        this.vertices = inVertices.slice();
        this.loopStarts = inLoopStarts.slice();
        this.members = inMembers.slice();
        let minimum = new Vector3Dd();
        let maximum = new Vector3Dd();
        if (this.vertices.length > 0) {
            const first = this.vertices[0]!;
            const lo = [first.x(), first.y(), first.z()];
            const hi = [lo[0]!, lo[1]!, lo[2]!];
            for (let i = 1; i < this.vertices.length; i++) {
                for (let k = 0; k < 3; k++) {
                    const c = this.vertices[i]!.component(k);
                    lo[k] = c < lo[k]! ? c : lo[k]!;
                    hi[k] = c > hi[k]! ? c : hi[k]!;
                }
            }
            minimum = new Vector3Dd(lo[0]!, lo[1]!, lo[2]!);
            maximum = new Vector3Dd(hi[0]!, hi[1]!, hi[2]!);
        }
        this.minimum = minimum;
        this.maximum = maximum;
    }

    public getIndex(): number {
        return this.index;
    }

    public getLevel(): number {
        return this.level;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }

    public getConstant(): number {
        return this.constant;
    }

    public getNumberOfVertices(): number {
        return this.vertices.length;
    }

    public getVertex(i: number): Vector3Dd {
        return this.vertices[i]!;
    }

    /** The vertex after vertex i in its loop */
    public nextInLoop(i: number): number {
        for (let l = 0; l < this.loopStarts.length; l++) {
            const start = this.loopStarts[l]!;
            const end = l + 1 < this.loopStarts.length ? this.loopStarts[l + 1]! : this.vertices.length;
            if (i >= start && i < end) {
                return i + 1 < end ? i + 1 : start;
            }
        }
        return i;
    }

    public getNumberOfMembers(): number {
        return this.members.length;
    }

    public getMember(i: number): number {
        return this.members[i]!;
    }

    public getMinimum(): Vector3Dd {
        return this.minimum;
    }

    public getMaximum(): Vector3Dd {
        return this.maximum;
    }
}
