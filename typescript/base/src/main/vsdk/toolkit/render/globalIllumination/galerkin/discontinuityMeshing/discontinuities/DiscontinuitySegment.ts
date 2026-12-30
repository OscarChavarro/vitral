import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";

/**
A discontinuity segment on a patch, in the frame of the patch
(doc/discontinuityMeshing.md, "Discontinuity location"): a contact line
(D0, [BAUM1991]) or the trace of a VE or EV event of a source
([LISC1992]). It records its source polygon and level (none for D0) and
what generated it: the source vertex of a VE event, the occluder patch of an
EV event, the touching patch of a D0 line. Immutable.
TypeScript: the ends are Vector2Dd objects that nobody modifies.
*/
export class DiscontinuitySegment {
    private readonly start: Vector2Dd;
    private readonly end: Vector2Dd;
    private readonly type: DiscontinuitySegment.Type;
    private readonly level: number;
    private readonly source: number;
    private readonly generator: number;

    public constructor();
    public constructor(
        inStart: Vector2Dd,
        inEnd: Vector2Dd,
        inType: DiscontinuitySegment.Type,
        inLevel: number,
        inSource: number,
        inGenerator: number,
    );
    public constructor(
        inStart?: Vector2Dd,
        inEnd?: Vector2Dd,
        inType?: DiscontinuitySegment.Type,
        inLevel?: number,
        inSource?: number,
        inGenerator?: number,
    ) {
        if (inStart === undefined) {
            this.start = new Vector2Dd();
            this.end = new Vector2Dd();
            this.type = DiscontinuitySegment.Type.D0;
            this.level = 0;
            this.source = -1;
            this.generator = -1;
            return;
        }
        this.start = inStart;
        this.end = inEnd!;
        this.type = inType!;
        this.level = inLevel!;
        this.source = inSource!;
        this.generator = inGenerator!;
    }

    public getStart(): Vector2Dd {
        return this.start;
    }

    public getEnd(): Vector2Dd {
        return this.end;
    }

    public getType(): DiscontinuitySegment.Type {
        return this.type;
    }

    public getLevel(): number {
        return this.level;
    }

    public getSource(): number {
        return this.source;
    }

    public getGenerator(): number {
        return this.generator;
    }

    /** The same segment with other end points */
    public withEnds(newStart: Vector2Dd, newEnd: Vector2Dd): DiscontinuitySegment {
        return new DiscontinuitySegment(
            new Vector2Dd(newStart),
            new Vector2Dd(newEnd),
            this.type,
            this.level,
            this.source,
            this.generator,
        );
    }

    /** Canonical order: type, level, source, generator, then the coordinates of the ends */
    public compareTo(other: DiscontinuitySegment): number {
        const keys = [
            this.type - other.type,
            this.level - other.level,
            this.source - other.source,
            this.generator - other.generator,
        ];
        for (let i = 0; i < 4; i++) {
            if (keys[i] !== 0) {
                return keys[i]! < 0 ? -1 : 1;
            }
        }
        const coordinates = [
            this.start.x() - other.start.x(),
            this.start.y() - other.start.y(),
            this.end.x() - other.end.x(),
            this.end.y() - other.end.y(),
        ];
        for (let i = 0; i < 4; i++) {
            if (coordinates[i] !== 0.0) {
                return coordinates[i]! < 0.0 ? -1 : 1;
            }
        }
        return 0;
    }
}

export namespace DiscontinuitySegment {
    export enum Type {
        D0 = 0,
        VE = 1,
        EV = 2,
    }
}
