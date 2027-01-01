import { Double } from "../../../../../java/lang/Double.js";
import { Exception } from "../../../../../java/lang/Exception.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { RangedArray } from "../../../common/dataStructures/RangedArray.js";
import { RangedArray2D } from "../../../common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import { NurbsCurve } from "../../../environment/geometry/curve/nurbs/NurbsCurve.js";
import { NurbsSurface } from "../../../environment/geometry/surface/nurbs/NurbsSurface.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { _CScanf } from "../_CScanf.js";

const MAXIMUM_KNOTS = 4096;
const MAXIMUM_CONTROL_POINTS = 1000000;

/**
One MIT nurbs block, a curve or a surface:

    nurbs curve <degree>             nurbs surface <uDegree> <vDegree>
    knots <k1> <k2> ...              uknots <k1> <k2> ...
    control <x> <y> <z> [<weight>]   vknots <k1> <k2> ...
    ...                              control <x> <y> <z> [<weight>]
    end                              ...
                                     end

The knots do not decrease, a repeated knot is written as many times as its
multiplicity, and a long list can go on in other lines with the same name. There
are as many control points as knots less the degree and one. In a surface, all
the control points of the first index of u come first, in the order of v.
*/
export class ReaderMitNurbsBlock {
    private open = false;
    private surface = false;
    private uDegree = 0;
    private vDegree = 0;
    private readonly uKnots = new ArrayList<number>();
    private readonly vKnots = new ArrayList<number>();
    private readonly poles = new ArrayList<Vector3Dd>();
    private readonly weights = new ArrayList<number>();

    public constructor() {}

    public isOpen(): boolean {
        return this.open;
    }

    /** Starts a block with the line `nurbs ...`; false when it is malformed. */
    public begin(line: string): boolean {
        const sscanf = _CScanf.sscanf;
        const kind = [""];
        const extra = [""];
        const uDegree = [0];
        const vDegree = [0];
        this.surface = false;
        if (sscanf(line, "%*s %255s", kind) !== 1) return false;
        if (kind[0] === "surface") {
            this.surface = true;
            if (sscanf(line, "%*s %*s %d %d %1s", uDegree, vDegree, extra) !== 2) return false;
        } else if (kind[0] !== "curve" || sscanf(line, "%*s %*s %d %1s", uDegree, extra) !== 1) return false;
        this.uDegree = uDegree[0]!;
        this.vDegree = vDegree[0]!;
        const maximumDegree = NurbsCurve.getMaximumDegree();
        if (
            this.uDegree < 1 ||
            this.uDegree > maximumDegree ||
            (this.surface && (this.vDegree < 1 || this.vDegree > maximumDegree))
        )
            return false;
        this.uKnots.clear();
        this.vKnots.clear();
        this.poles.clear();
        this.weights.clear();
        this.open = true;
        return true;
    }

    /** True for the commands that a block holds, without its end. */
    public static isCommand(command: string): boolean {
        return command === "knots" || command === "uknots" || command === "vknots" || command === "control";
    }

    /** Reads a line of the block; false when it is malformed or belongs to the other kind of block. */
    public addLine(command: string, line: string): boolean {
        const numbers = line.replace(/^[ \t]+/, "").substring(command.length);
        if (command === "control") return this.addControl(numbers);
        if (command === "knots") return !this.surface && ReaderMitNurbsBlock.addKnots(numbers, this.uKnots);
        return this.surface && ReaderMitNurbsBlock.addKnots(numbers, command === "uknots" ? this.uKnots : this.vKnots);
    }

    private static addKnots(numbers: string, outKnots: ArrayList<number>): boolean {
        const knot = [0];
        let found = false;
        let position = 0;
        while (true) {
            const end = _CScanf.strtod(numbers, position, knot);
            if (end === position) break;
            if (
                !Double.isFinite(knot[0]!) ||
                outKnots.size() >= MAXIMUM_KNOTS ||
                (outKnots.size() > 0 && knot[0]! < outKnots.get(outKnots.size() - 1))
            )
                return false;
            outKnots.add(knot[0]!);
            found = true;
            position = end;
        }
        return found && /^[ \t\r\n]*$/.test(numbers.substring(position));
    }

    private addControl(numbers: string): boolean {
        const x = [0];
        const y = [0];
        const z = [0];
        const weight = [1];
        const extra = [""];
        const fields = _CScanf.sscanf(numbers, "%lf %lf %lf %lf %1s", x, y, z, weight, extra);
        if (
            (fields !== 3 && fields !== 4) ||
            !Double.isFinite(x[0]!) ||
            !Double.isFinite(y[0]!) ||
            !Double.isFinite(z[0]!) ||
            !Double.isFinite(weight[0]!) ||
            !(weight[0]! > 0.0) ||
            this.poles.size() >= MAXIMUM_CONTROL_POINTS
        )
            return false;
        this.poles.add(new Vector3Dd(x[0]!, y[0]!, z[0]!));
        this.weights.add(weight[0]!);
        return true;
    }

    /** The different knots and their multiplicities; two knots at least. */
    private static separateKnots(
        sequence: ArrayList<number>,
        outKnots: ArrayList<number>,
        outMultiplicities: ArrayList<number>,
    ): boolean {
        for (const knot of sequence) {
            const last = outKnots.size() - 1;
            if (last >= 0 && outKnots.get(last) === knot) {
                outMultiplicities.set(last, outMultiplicities.get(last) + 1);
            } else {
                outKnots.add(knot);
                outMultiplicities.add(1);
            }
        }
        return outKnots.size() >= 2;
    }

    private static toArrayOfDoubles(values: ArrayList<number>): RangedArrayOfDoubles {
        return new RangedArrayOfDoubles(Float64Array.from(values), 0, 1, values.size());
    }

    private static toArrayOfInts(values: ArrayList<number>): RangedArrayOfInts {
        return new RangedArrayOfInts(Int32Array.from(values), 0, 1, values.size());
    }

    /** Ends the block and builds its curve or surface; null when its numbers do not make one. */
    /// OWN (return): new geometry; the caller owns it
    public end(): Geometry | null {
        this.open = false;
        const uCount = this.uKnots.size() - this.uDegree - 1;
        const vCount = this.surface ? this.vKnots.size() - this.vDegree - 1 : 1;
        const uDistinct = new ArrayList<number>();
        const vDistinct = new ArrayList<number>();
        const uMultiplicities = new ArrayList<number>();
        const vMultiplicities = new ArrayList<number>();
        if (
            uCount < 2 ||
            (this.surface && vCount < 2) ||
            this.poles.size() !== uCount * vCount ||
            !ReaderMitNurbsBlock.separateKnots(this.uKnots, uDistinct, uMultiplicities) ||
            (this.surface && !ReaderMitNurbsBlock.separateKnots(this.vKnots, vDistinct, vMultiplicities))
        )
            return null;
        try {
            if (!this.surface) {
                return new NurbsCurve(
                    new RangedArray<Vector3Dd>(this.poles.toArray(), 0, 1, this.poles.size()),
                    ReaderMitNurbsBlock.toArrayOfDoubles(this.weights),
                    ReaderMitNurbsBlock.toArrayOfDoubles(uDistinct),
                    ReaderMitNurbsBlock.toArrayOfInts(uMultiplicities),
                    this.uDegree,
                );
            }
            const surfacePoles = new RangedArray2D<Vector3Dd>(1, uCount, 1, vCount);
            const surfaceWeights = new RangedArray2DOfDoubles(1, uCount, 1, vCount);
            for (let i = 0; i < this.poles.size(); i++) {
                const row = Math.trunc(i / vCount) + 1;
                const column = (i % vCount) + 1;
                surfacePoles.setValue(row, column, this.poles.get(i));
                surfaceWeights.setValue(row, column, this.weights.get(i));
            }
            return new NurbsSurface(
                surfacePoles,
                surfaceWeights,
                ReaderMitNurbsBlock.toArrayOfDoubles(uDistinct),
                ReaderMitNurbsBlock.toArrayOfDoubles(vDistinct),
                ReaderMitNurbsBlock.toArrayOfInts(uMultiplicities),
                ReaderMitNurbsBlock.toArrayOfInts(vMultiplicities),
                this.uDegree,
                this.vDegree,
            );
        } catch (e) {
            if (!(e instanceof Exception)) throw e;
            // The multiplicities of the knots are not the ones of a B-spline
            return null;
        }
    }
}
