// VSDK classes
import type { PolygonTriangulation } from "@vitral/base";

// Application classes
import { PolygonTriangulationQuality } from "../model/PolygonTriangulationQuality.js";

export class TriangulationPrinter {
    /** More digits than the ones of the exact values that can be halfway between two results. */
    private static readonly EXACT_DIGITS: number = 100;

    public static printConstraintVertices(triangulation: PolygonTriangulation): void {
        const first: number = triangulation.getInputVertexCount();
        for (let i: number = first; i < first + triangulation.getConstraintVertexCount(); ++i) {
            const vertex = triangulation.getVertex(i);
            console.log(
                "constraint vertex #" +
                    i +
                    ": " +
                    TriangulationPrinter.formatGeneral(vertex.x(), 17) +
                    " " +
                    TriangulationPrinter.formatGeneral(vertex.y(), 17),
            );
        }
    }

    public static printAddedVertices(triangulation: PolygonTriangulation): void {
        const first: number = triangulation.getInputVertexCount() + triangulation.getConstraintVertexCount();
        for (let i: number = first; i < triangulation.getVertexCount(); ++i) {
            const vertex = triangulation.getVertex(i);
            console.log(
                "added vertex #" +
                    i +
                    ": " +
                    TriangulationPrinter.formatGeneral(vertex.x(), 17) +
                    " " +
                    TriangulationPrinter.formatGeneral(vertex.y(), 17),
            );
        }
    }

    public static printTriangles(triangulation: PolygonTriangulation): void {
        for (let triangleIndex = 0; triangleIndex < triangulation.getTriangleCount(); ++triangleIndex) {
            console.log(
                "triangle #" +
                    triangleIndex +
                    ": " +
                    triangulation.getTriangleVertexIndex(triangleIndex, 0) +
                    " " +
                    triangulation.getTriangleVertexIndex(triangleIndex, 1) +
                    " " +
                    triangulation.getTriangleVertexIndex(triangleIndex, 2),
            );
        }
    }

    public static printConstrainedEdges(triangulation: PolygonTriangulation): void {
        for (let triangleIndex = 0; triangleIndex < triangulation.getTriangleCount(); ++triangleIndex) {
            for (let corner = 0; corner < 3; ++corner) {
                const segment: number = triangulation.getTriangleEdgeSegment(triangleIndex, corner);
                if (segment >= 0) {
                    console.log("constrained edge #" + triangleIndex + "." + corner + ": " + segment);
                }
            }
        }
    }

    public static printQuality(triangulation: PolygonTriangulation, algorithmName: string): void {
        const quality: PolygonTriangulationQuality = PolygonTriangulationQuality.measure(triangulation);
        console.log(
            algorithmName +
                ": " +
                triangulation.getTriangleCount() +
                " triangles, angles " +
                TriangulationPrinter.formatFixed(quality.getMinimumAngle(), 1) +
                " to " +
                TriangulationPrinter.formatFixed(quality.getMaximumAngle(), 1) +
                " degrees, regularity " +
                TriangulationPrinter.formatFixed(quality.getMeanRegularity(), 3) +
                " (worst " +
                TriangulationPrinter.formatFixed(quality.getMinimumRegularity(), 3) +
                "), area variation " +
                TriangulationPrinter.formatFixed(quality.getAreaVariation(), 3),
        );
    }

    /** As `%.<decimals>f` of C. */
    private static formatFixed(value: number, decimals: number): string {
        if (!Number.isFinite(value)) {
            return TriangulationPrinter.formatNotFinite(value);
        }
        const magnitude: number = Math.abs(value);
        const exact: string = magnitude.toFixed(TriangulationPrinter.EXACT_DIGITS);
        const cut: number = exact.indexOf(".") + 1 + decimals;
        return (
            TriangulationPrinter.signOf(value) +
            TriangulationPrinter.roundHalfEven(exact.substring(0, cut), exact.substring(cut), () =>
                magnitude.toFixed(decimals),
            )
        );
    }

    /** As `%.<significantDigits>g` of C. */
    private static formatGeneral(value: number, significantDigits: number): string {
        if (!Number.isFinite(value)) {
            return TriangulationPrinter.formatNotFinite(value);
        }
        const sign: string = TriangulationPrinter.signOf(value);
        if (value === 0) {
            return sign + "0";
        }

        const magnitude: number = Math.abs(value);
        const exact: string = magnitude.toExponential(TriangulationPrinter.EXACT_DIGITS);
        const exactMantissa: string = exact.substring(0, exact.indexOf("e"));
        const rounded: string = TriangulationPrinter.roundHalfEven(
            exactMantissa.substring(0, significantDigits + 1),
            exactMantissa.substring(significantDigits + 1),
            () => magnitude.toExponential(significantDigits - 1),
        );
        const roundedParts: string[] = (
            rounded.includes("e") ? rounded : rounded + exact.substring(exact.indexOf("e"))
        ).split("e");
        const digits: string = roundedParts[0]!.replace(".", "").replace(/0+$/u, "");
        const exponent: number = Number(roundedParts[1]!);

        if (exponent < -4 || exponent >= significantDigits) {
            const fraction: string = digits.substring(1);
            return (
                sign +
                digits.substring(0, 1) +
                (fraction.length > 0 ? "." + fraction : "") +
                (exponent < 0 ? "e-" : "e+") +
                String(Math.abs(exponent)).padStart(2, "0")
            );
        }
        if (exponent < 0) {
            return sign + "0." + "0".repeat(-exponent - 1) + digits;
        }
        const integerPart: string = digits.substring(0, exponent + 1).padEnd(exponent + 1, "0");
        const fractionPart: string = digits.substring(exponent + 1);
        return sign + integerPart + (fractionPart.length > 0 ? "." + fractionPart : "");
    }

    /**
    The numbers of JavaScript round up the values that are halfway between two results, and C
    chooses the even one.
    */
    private static roundHalfEven(kept: string, removed: string, roundHalfUp: () => string): string {
        const isHalfway: boolean = /^50*$/u.test(removed);
        const isEven: boolean = /[02468]\.?$/u.test(kept);
        return isHalfway && isEven ? kept : roundHalfUp();
    }

    private static signOf(value: number): string {
        return value < 0 || Object.is(value, -0) ? "-" : "";
    }

    private static formatNotFinite(value: number): string {
        return Number.isNaN(value) ? "nan" : TriangulationPrinter.signOf(value) + "inf";
    }
}
