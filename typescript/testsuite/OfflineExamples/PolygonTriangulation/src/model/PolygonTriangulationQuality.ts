// VSDK classes
import { JavaMath, type PolygonTriangulation, type Vector2Dd } from "@vitral/base";

/**
Immutable measurements of the shape of the triangles. All of them are zero when
there are no triangles.
*/
export class PolygonTriangulationQuality {
    private readonly areaVariation: number;
    private readonly minimumAngle: number;
    private readonly maximumAngle: number;
    private readonly minimumRegularity: number;
    private readonly meanRegularity: number;

    public constructor(
        areaVariation: number,
        minimumAngle: number,
        maximumAngle: number,
        minimumRegularity: number,
        meanRegularity: number,
    ) {
        this.areaVariation = areaVariation;
        this.minimumAngle = minimumAngle;
        this.maximumAngle = maximumAngle;
        this.minimumRegularity = minimumRegularity;
        this.meanRegularity = meanRegularity;
    }

    private static angleAt(apex: Vector2Dd, a: Vector2Dd, b: Vector2Dd): number {
        const u: Vector2Dd = a.subtract(apex);
        const v: Vector2Dd = b.subtract(apex);
        return JavaMath.toDegrees(
            Math.atan2(JavaMath.abs(u.x() * v.y() - u.y() * v.x()), u.x() * v.x() + u.y() * v.y()),
        );
    }

    public static measure(triangulation: PolygonTriangulation): PolygonTriangulationQuality {
        const triangleCount: number = triangulation.getTriangleCount();
        if (triangleCount === 0) {
            return new PolygonTriangulationQuality(0.0, 0.0, 0.0, 0.0, 0.0);
        }

        let areaSum = 0.0;
        let squaredAreaSum = 0.0;
        let minimumAngle = 180.0;
        let maximumAngle = 0.0;
        let minimumRegularity = 1.0;
        let regularitySum = 0.0;

        for (let triangleIndex = 0; triangleIndex < triangleCount; ++triangleIndex) {
            const area: number = triangulation.computeSignedArea(triangleIndex);
            areaSum += area;
            squaredAreaSum += area * area;

            let squaredEdgeSum = 0.0;
            for (let corner = 0; corner < 3; ++corner) {
                const apex: Vector2Dd = triangulation.getTriangleVertex(triangleIndex, corner);
                const a: Vector2Dd = triangulation.getTriangleVertex(triangleIndex, (corner + 1) % 3);
                const b: Vector2Dd = triangulation.getTriangleVertex(triangleIndex, (corner + 2) % 3);
                const angle: number = PolygonTriangulationQuality.angleAt(apex, a, b);
                minimumAngle = JavaMath.min(minimumAngle, angle);
                maximumAngle = JavaMath.max(maximumAngle, angle);
                squaredEdgeSum += a.subtract(b).lengthSquared();
            }
            const regularity: number = (4.0 * JavaMath.sqrt(3.0) * area) / squaredEdgeSum;
            minimumRegularity = JavaMath.min(minimumRegularity, regularity);
            regularitySum += regularity;
        }

        const meanArea: number = areaSum / triangleCount;
        const variance: number = JavaMath.max(0.0, squaredAreaSum / triangleCount - meanArea * meanArea);
        return new PolygonTriangulationQuality(
            JavaMath.sqrt(variance) / meanArea,
            minimumAngle,
            maximumAngle,
            minimumRegularity,
            regularitySum / triangleCount,
        );
    }

    /** Standard deviation of the areas over their mean: zero if all of them are equal. */
    public getAreaVariation(): number {
        return this.areaVariation;
    }

    /** Degrees. */
    public getMinimumAngle(): number {
        return this.minimumAngle;
    }

    public getMaximumAngle(): number {
        return this.maximumAngle;
    }

    /**
    Regularity of a triangle: 4 sqrt(3) area / (sum of squared edges). It is 1 for
    an equilateral triangle and 0 for a degenerate one.
    */
    public getMinimumRegularity(): number {
        return this.minimumRegularity;
    }

    public getMeanRegularity(): number {
        return this.meanRegularity;
    }
}
