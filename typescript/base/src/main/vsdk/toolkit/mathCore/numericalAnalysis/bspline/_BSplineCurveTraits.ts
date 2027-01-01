import { IllegalArgumentException } from "../../../../../java/lang/IllegalArgumentException.js";
import { RangedArray } from "../../../common/dataStructures/RangedArray.js";
import { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import { Vector2Dd } from "../../linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";

/**
 * Operations of the points and vectors of 1 (double), 2 (Vector2Dd) and 3 (Vector3Dd) dimensions with their coordinates,
 * and the access to the arrays that have them.
 */
export abstract class _BSplineCurveTraits<Point, PointArray> {
    /** The points are the elements of an array of doubles. */
    public static get ONE_DIMENSION(): _BSplineCurveTraits<number, RangedArrayOfDoubles> {
        return ONE_DIMENSION;
    }

    /** Operations for the type of the points of an array, which is the one of its first element. */
    public static of<Point>(points: RangedArray<Point>): _BSplineCurveTraits<Point, RangedArray<Point>> {
        return _BSplineCurveTraits.ofPoint(points.getFirst());
    }

    /** Operations for the type of a point. */
    public static ofPoint<Point>(point: Point): _BSplineCurveTraits<Point, RangedArray<Point>> {
        if (point instanceof Vector3Dd) {
            return THREE_DIMENSIONS as unknown as _BSplineCurveTraits<Point, RangedArray<Point>>;
        }
        if (point instanceof Vector2Dd) {
            return TWO_DIMENSIONS as unknown as _BSplineCurveTraits<Point, RangedArray<Point>>;
        }
        throw new IllegalArgumentException("_BSplineCurveTraits: unsupported type of point");
    }

    public abstract getDimension(): number;

    /** Number of points of the array. */
    public abstract getSize(points: PointArray): number;
    public abstract getLower(points: PointArray): number;
    public abstract getUpper(points: PointArray): number;

    /** The point of an index between the lower and the upper one. */
    public abstract getValue(points: PointArray, index: number): Point;
    public abstract setValue(points: PointArray, index: number, point: Point): void;

    /** The point of an index that starts in zero. */
    public abstract at(points: PointArray, index: number): Point;
    public abstract createArray(lower: number, upper: number): PointArray;
    public abstract createPoints(size: number): Point[];
    public abstract convertPointToCoordinates(coordinates: Float64Array, coordinatesOffset: number, point: Point): void;
    public abstract convertPointToCoordinatesScaled(
        coordinates: Float64Array,
        coordinatesOffset: number,
        point: Point,
        scale: number,
    ): void;
    public abstract convertCoordinatesToPointMultiplied(
        coordinates: Float64Array,
        coordinatesOffset: number,
        factor: number,
    ): Point;

    /** The coordinates are divided by the scale. */
    public abstract convertCoordinatesToPointScaled(
        coordinates: Float64Array,
        coordinatesOffset: number,
        scale: number,
    ): Point;
    public abstract convertCoordinatesToPoint(coordinates: Float64Array, coordinatesOffset: number): Point;
    public convertCoordinatesToVector(coordinates: Float64Array, coordinatesOffset: number): Point {
        return this.convertCoordinatesToPoint(coordinates, coordinatesOffset);
    }

    public abstract getNullVector(): Point;

    /** The point plus the vector multiplied by the factor. */
    public abstract addMultiplied(point: Point, vector: Point, factor: number): Point;
    public copyCoordinates(
        coordinates: Float64Array,
        coordinatesOffset: number,
        sourceCoordinates: Float64Array,
        sourceCoordinatesOffset: number,
    ): void {
        for (let coordinate = 0; coordinate < this.getDimension(); coordinate++) {
            coordinates[coordinatesOffset + coordinate] = sourceCoordinates[sourceCoordinatesOffset + coordinate]!;
        }
    }

    public divideCoordinates(coordinates: Float64Array, coordinatesOffset: number, divisor: number): void {
        for (let coordinate = 0; coordinate < this.getDimension(); coordinate++) {
            coordinates[coordinatesOffset + coordinate]! /= divisor;
        }
    }
}

/** Operations of the points of 1 dimension. */
class _BSplineCurveTraitsOneDimension extends _BSplineCurveTraits<number, RangedArrayOfDoubles> {
    public override getDimension(): number {
        return 1;
    }

    public override getSize(points: RangedArrayOfDoubles): number {
        return points.size();
    }

    public override getLower(points: RangedArrayOfDoubles): number {
        return points.getLower();
    }

    public override getUpper(points: RangedArrayOfDoubles): number {
        return points.getUpper();
    }

    public override getValue(points: RangedArrayOfDoubles, index: number): number {
        return points.getValue(index);
    }

    public override setValue(points: RangedArrayOfDoubles, index: number, point: number): void {
        points.setValue(index, point);
    }

    public override at(points: RangedArrayOfDoubles, index: number): number {
        return points.at(index);
    }

    public override createArray(lower: number, upper: number): RangedArrayOfDoubles {
        return new RangedArrayOfDoubles(lower, upper);
    }

    public override createPoints(size: number): number[] {
        return new Array<number>(size);
    }

    public override convertPointToCoordinates(
        coordinates: Float64Array,
        coordinatesOffset: number,
        point: number,
    ): void {
        coordinates[coordinatesOffset] = point;
    }

    public override convertPointToCoordinatesScaled(
        coordinates: Float64Array,
        coordinatesOffset: number,
        point: number,
        scale: number,
    ): void {
        coordinates[coordinatesOffset] = point * scale;
    }

    public override convertCoordinatesToPointMultiplied(
        coordinates: Float64Array,
        coordinatesOffset: number,
        factor: number,
    ): number {
        return coordinates[coordinatesOffset]! * factor;
    }

    public override convertCoordinatesToPointScaled(
        coordinates: Float64Array,
        coordinatesOffset: number,
        scale: number,
    ): number {
        return coordinates[coordinatesOffset]! / scale;
    }

    public override convertCoordinatesToPoint(coordinates: Float64Array, coordinatesOffset: number): number {
        return coordinates[coordinatesOffset]!;
    }

    public override getNullVector(): number {
        return 0.0;
    }

    public override addMultiplied(point: number, vector: number, factor: number): number {
        return point + vector * factor;
    }
}

/** Operations of the points and vectors of 2 dimensions. */
class _BSplineCurveTraitsTwoDimensions extends _BSplineCurveTraits<Vector2Dd, RangedArray<Vector2Dd>> {
    public override getDimension(): number {
        return 2;
    }

    public override getSize(points: RangedArray<Vector2Dd>): number {
        return points.size();
    }

    public override getLower(points: RangedArray<Vector2Dd>): number {
        return points.getLower();
    }

    public override getUpper(points: RangedArray<Vector2Dd>): number {
        return points.getUpper();
    }

    public override getValue(points: RangedArray<Vector2Dd>, index: number): Vector2Dd {
        return points.getValue(index);
    }

    public override setValue(points: RangedArray<Vector2Dd>, index: number, point: Vector2Dd): void {
        points.setValue(index, point);
    }

    public override at(points: RangedArray<Vector2Dd>, index: number): Vector2Dd {
        return points.at(index);
    }

    public override createArray(lower: number, upper: number): RangedArray<Vector2Dd> {
        return RangedArray.filled(lower, upper, this.getNullVector());
    }

    public override createPoints(size: number): Vector2Dd[] {
        return new Array<Vector2Dd>(size);
    }

    public override convertPointToCoordinates(
        coordinates: Float64Array,
        coordinatesOffset: number,
        point: Vector2Dd,
    ): void {
        coordinates[coordinatesOffset] = point.x();
        coordinates[coordinatesOffset + 1] = point.y();
    }

    public override convertPointToCoordinatesScaled(
        coordinates: Float64Array,
        coordinatesOffset: number,
        point: Vector2Dd,
        scale: number,
    ): void {
        coordinates[coordinatesOffset] = point.x() * scale;
        coordinates[coordinatesOffset + 1] = point.y() * scale;
    }

    public override convertCoordinatesToPointMultiplied(
        coordinates: Float64Array,
        coordinatesOffset: number,
        factor: number,
    ): Vector2Dd {
        return new Vector2Dd(coordinates[coordinatesOffset]! * factor, coordinates[coordinatesOffset + 1]! * factor);
    }

    public override convertCoordinatesToPointScaled(
        coordinates: Float64Array,
        coordinatesOffset: number,
        scale: number,
    ): Vector2Dd {
        return new Vector2Dd(coordinates[coordinatesOffset]! / scale, coordinates[coordinatesOffset + 1]! / scale);
    }

    public override convertCoordinatesToPoint(coordinates: Float64Array, coordinatesOffset: number): Vector2Dd {
        return new Vector2Dd(coordinates[coordinatesOffset]!, coordinates[coordinatesOffset + 1]!);
    }

    public override getNullVector(): Vector2Dd {
        return new Vector2Dd();
    }

    public override addMultiplied(point: Vector2Dd, vector: Vector2Dd, factor: number): Vector2Dd {
        return point.add(vector.multiply(factor));
    }
}

/** Operations of the points and vectors of 3 dimensions. */
class _BSplineCurveTraitsThreeDimensions extends _BSplineCurveTraits<Vector3Dd, RangedArray<Vector3Dd>> {
    public override getDimension(): number {
        return 3;
    }

    public override getSize(points: RangedArray<Vector3Dd>): number {
        return points.size();
    }

    public override getLower(points: RangedArray<Vector3Dd>): number {
        return points.getLower();
    }

    public override getUpper(points: RangedArray<Vector3Dd>): number {
        return points.getUpper();
    }

    public override getValue(points: RangedArray<Vector3Dd>, index: number): Vector3Dd {
        return points.getValue(index);
    }

    public override setValue(points: RangedArray<Vector3Dd>, index: number, point: Vector3Dd): void {
        points.setValue(index, point);
    }

    public override at(points: RangedArray<Vector3Dd>, index: number): Vector3Dd {
        return points.at(index);
    }

    public override createArray(lower: number, upper: number): RangedArray<Vector3Dd> {
        return RangedArray.filled(lower, upper, this.getNullVector());
    }

    public override createPoints(size: number): Vector3Dd[] {
        return new Array<Vector3Dd>(size);
    }

    public override convertPointToCoordinates(
        coordinates: Float64Array,
        coordinatesOffset: number,
        point: Vector3Dd,
    ): void {
        coordinates[coordinatesOffset] = point.x();
        coordinates[coordinatesOffset + 1] = point.y();
        coordinates[coordinatesOffset + 2] = point.z();
    }

    public override convertPointToCoordinatesScaled(
        coordinates: Float64Array,
        coordinatesOffset: number,
        point: Vector3Dd,
        scale: number,
    ): void {
        coordinates[coordinatesOffset] = point.x() * scale;
        coordinates[coordinatesOffset + 1] = point.y() * scale;
        coordinates[coordinatesOffset + 2] = point.z() * scale;
    }

    public override convertCoordinatesToPointMultiplied(
        coordinates: Float64Array,
        coordinatesOffset: number,
        factor: number,
    ): Vector3Dd {
        return new Vector3Dd(
            coordinates[coordinatesOffset]! * factor,
            coordinates[coordinatesOffset + 1]! * factor,
            coordinates[coordinatesOffset + 2]! * factor,
        );
    }

    public override convertCoordinatesToPointScaled(
        coordinates: Float64Array,
        coordinatesOffset: number,
        scale: number,
    ): Vector3Dd {
        return new Vector3Dd(
            coordinates[coordinatesOffset]! / scale,
            coordinates[coordinatesOffset + 1]! / scale,
            coordinates[coordinatesOffset + 2]! / scale,
        );
    }

    public override convertCoordinatesToPoint(coordinates: Float64Array, coordinatesOffset: number): Vector3Dd {
        return new Vector3Dd(
            coordinates[coordinatesOffset]!,
            coordinates[coordinatesOffset + 1]!,
            coordinates[coordinatesOffset + 2]!,
        );
    }

    public override getNullVector(): Vector3Dd {
        return new Vector3Dd();
    }

    public override addMultiplied(point: Vector3Dd, vector: Vector3Dd, factor: number): Vector3Dd {
        return point.add(vector.multiply(factor));
    }
}

// After the classes, which have to exist before their objects
const ONE_DIMENSION = new _BSplineCurveTraitsOneDimension();
const TWO_DIMENSIONS = new _BSplineCurveTraitsTwoDimensions();
const THREE_DIMENSIONS = new _BSplineCurveTraitsThreeDimensions();
