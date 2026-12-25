import { ColorRgbMath } from "./ColorRgbMath.js";
import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import { Matrix2x2 } from "../../../../common/linealAlgebra/Matrix2x2.js";
import { Vector2Dd } from "../../../../common/linealAlgebra/Vector2Dd.js";
import type { CubatureRule } from "../../../../numericalAnalysis/cubatureRules/CubatureRule.js";
import { BasisQuadGalerkin } from "./BasisQuadGalerkin.js";
import { BasisTriGalerkin } from "./BasisTriGalerkin.js";
import { GalerkinElement } from "./GalerkinElement.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinState } from "./GalerkinState.js";

export class GalerkinBasis {
    public static readonly MAX_BASIS_SIZE = 10;

    private description: string;
    private size: number;
    private readonly function: Array<(u: number, v: number) => number>;
    private readonly regularFilter: number[][][];

    /** The push-pull filter coefficients start at zero, they are computed later */
    public constructor(description: string, size: number, inFunction: Array<(u: number, v: number) => number>) {
        this.description = description;
        this.size = size;
        this.function = new Array<(u: number, v: number) => number>(GalerkinBasis.MAX_BASIS_SIZE);
        for (let alpha = 0; alpha < GalerkinBasis.MAX_BASIS_SIZE; alpha++) {
            this.function[alpha] = inFunction[alpha]!;
        }
        this.regularFilter = new Array<number[][]>(4);
        for (let sigma = 0; sigma < 4; sigma++) {
            this.regularFilter[sigma] = new Array<number[]>(GalerkinBasis.MAX_BASIS_SIZE);
            for (let alpha = 0; alpha < GalerkinBasis.MAX_BASIS_SIZE; alpha++) {
                this.regularFilter[sigma]![alpha] = new Array<number>(GalerkinBasis.MAX_BASIS_SIZE).fill(0.0);
            }
        }
    }

    public static radianceAtPoint(
        element: GalerkinElement | null,
        coefficients: ColorRgbMutable[] | null,
        u: number,
        v: number,
    ): ColorRgbMutable {
        const c = new ColorRgbMutable();
        if (element === null || coefficients === null) {
            return c;
        }

        const basis = GalerkinBasis.basisForVertexCount(element.getFace().getNumberOfVertices());
        for (let i = 0; i < element.getBasisSize(); i++) {
            const f = basis.function[i]!(u, v);
            c.addScaled(c, f, coefficients[i]!);
        }
        return c;
    }

    public static push(
        element: GalerkinElement | null,
        parentCoefficients: ColorRgbMutable[] | null,
        child: GalerkinElement | null,
        childCoefficients: ColorRgbMutable[] | null,
        epsilon: number,
    ): void {
        if (element === null || child === null || parentCoefficients === null || childCoefficients === null) {
            return;
        }

        const sigma = child.getChildNumber() & 0xff; // C++: static_cast<unsigned char>
        if (element.isCluster()) {
            ColorRgbMath.arrayClear(childCoefficients, child.getBasisSize());
            childCoefficients[0]!.set(
                parentCoefficients[0]!.getRed(),
                parentCoefficients[0]!.getGreen(),
                parentCoefficients[0]!.getBlue(),
            );
            return;
        }

        if (sigma < 0 || sigma > 3) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.ERROR,
                "GalerkinBasis::push",
                "Not yet implemented for non-regular subdivision",
            );
            ColorRgbMath.arrayClear(childCoefficients, child.getBasisSize());
            childCoefficients[0]!.set(
                parentCoefficients[0]!.getRed(),
                parentCoefficients[0]!.getGreen(),
                parentCoefficients[0]!.getBlue(),
            );
            return;
        }

        // Parent and child basis should be the same
        const basis = GalerkinBasis.basisForVertexCount(child.getFace().getNumberOfVertices());
        for (let beta = 0; beta < child.getBasisSize(); beta++) {
            childCoefficients[beta]!.clear();
            for (let alpha = 0; alpha < element.getBasisSize(); alpha++) {
                const f = basis.regularFilter[sigma]![alpha]![beta]!;
                if (f < -epsilon || f > epsilon) {
                    childCoefficients[beta]!.addScaled(childCoefficients[beta]!, f, parentCoefficients[alpha]!);
                }
            }
        }
    }

    public static pushPullRadiance(
        top: GalerkinElement | null,
        galerkinState: GalerkinState | null,
        epsilon: number,
    ): void {
        if (top === null || galerkinState === null) {
            return;
        }
        const bdown = new Array<ColorRgbMutable>(GalerkinBasis.MAX_BASIS_SIZE);
        const bup = new Array<ColorRgbMutable>(GalerkinBasis.MAX_BASIS_SIZE);
        for (let i = 0; i < GalerkinBasis.MAX_BASIS_SIZE; i++) {
            bdown[i] = new ColorRgbMutable();
            bup[i] = new ColorRgbMutable();
        }
        GalerkinBasis.pushPullRadianceRecursive(top, bdown, bup, galerkinState, epsilon);
    }

    public static computeRegularFilterCoefficients(
        basis: GalerkinBasis | null,
        upTransform: Matrix2x2[] | null,
        cubaRule: CubatureRule | null,
    ): void {
        if (basis === null || upTransform === null || cubaRule === null) {
            return;
        }
        for (let sigma = 0; sigma < 4; sigma++) {
            GalerkinBasis.computeFilterCoefficients(
                basis,
                basis.size,
                basis,
                basis.size,
                upTransform[sigma]!,
                cubaRule,
                basis.regularFilter[sigma]!,
            );
        }
    }

    public static basisForVertexCount(numberOfVertices: number): GalerkinBasis {
        if (numberOfVertices === 3) {
            return BasisTriGalerkin.instance();
        }
        return BasisQuadGalerkin.instance();
    }

    public static mutableBasisForVertexCount(numberOfVertices: number): GalerkinBasis {
        return GalerkinBasis.basisForVertexCount(numberOfVertices);
    }

    private static pull(
        parent: GalerkinElement | null,
        parentCoefficients: ColorRgbMutable[] | null,
        child: GalerkinElement | null,
        childCoefficients: ColorRgbMutable[] | null,
        epsilon: number,
    ): void {
        if (parent === null || parentCoefficients === null || child === null || childCoefficients === null) {
            return;
        }

        const sigma = child.getChildNumber() & 0xff; // C++: static_cast<unsigned char>
        if (parent.isCluster()) {
            ColorRgbMath.arrayClear(parentCoefficients, parent.getBasisSize());
            parentCoefficients[0]!.scaledCopy(child.getArea() / parent.getArea(), childCoefficients[0]!);
            return;
        }

        if (sigma < 0 || sigma > 3) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.ERROR,
                "stochasticJacobiPull",
                "Not yet implemented for non-regular subdivision",
            );
            ColorRgbMath.arrayClear(parentCoefficients, parent.getBasisSize());
            // C++ assigns the value: a copy into the cells
            const childCoefficient = childCoefficients[0]!;
            parentCoefficients[0]!.set(
                childCoefficient.getRed(),
                childCoefficient.getGreen(),
                childCoefficient.getBlue(),
            );
            return;
        }

        // Parent and child basis should be the same
        const basis = GalerkinBasis.basisForVertexCount(child.getFace().getNumberOfVertices());
        for (let alpha = 0; alpha < parent.getBasisSize(); alpha++) {
            parentCoefficients[alpha]!.clear();
            for (let beta = 0; beta < child.getBasisSize(); beta++) {
                const f = basis.regularFilter[sigma]![alpha]![beta]!;
                if (f < -epsilon || f > epsilon) {
                    parentCoefficients[alpha]!.addScaled(parentCoefficients[alpha]!, f, childCoefficients[beta]!);
                }
            }
            parentCoefficients[alpha]!.scale(0.25);
        }
    }

    private static pushPullRadianceRecursive(
        element: GalerkinElement,
        bdown: ColorRgbMutable[],
        bup: ColorRgbMutable[],
        galerkinState: GalerkinState,
        epsilon: number,
    ): void {
        const receivedRadiance = element.getReceivedRadiance() as ColorRgbMutable[];
        const radiance = element.getRadiance() as ColorRgbMutable[];
        const unShotRadiance = element.getUnShotRadiance() as ColorRgbMutable[];
        // Re-normalize the received radiance at this level and add to Bdown
        const n = element.getBasisSize();
        for (let i = 0; i < n; i++) {
            bdown[i]!.addScaled(bdown[i]!, 1.0 / element.getArea(), receivedRadiance[i]!);
            receivedRadiance[i]!.clear();
        }

        ColorRgbMath.arrayClear(bup, n);

        if (element.getRegularSubElements() === null && element.getIrregularSubElements() === null) {
            const rho = element.getGalerkinState().topLevelElement(element.getFaceIndex()).getRd();
            for (let i = 0; i < n; i++) {
                bup[i]!.scalarProduct(rho, bdown[i]!);
            }

            if (
                galerkinState.isJacobi() ||
                galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL
            ) {
                const Ed = element.getGalerkinState().topLevelElement(element.getFaceIndex()).getEd();
                bup[0]!.add(bup[0]!, Ed);
            }
        }

        if (element.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                if (!(element.getRegularSubElements()![i] instanceof GalerkinElement)) {
                    continue;
                }
                const child = element.getRegularSubElements()![i] as GalerkinElement;
                const btmp = GalerkinBasis.freshColorArray();
                const bdown2 = GalerkinBasis.freshColorArray();
                const bup2 = GalerkinBasis.freshColorArray();
                GalerkinBasis.push(element, bdown, child, bdown2, epsilon);
                GalerkinBasis.pushPullRadianceRecursive(child, bdown2, btmp, galerkinState, epsilon);
                GalerkinBasis.pull(element, bup2, child, btmp, epsilon);
                ColorRgbMath.arrayAdd(bup, bup2, n);
            }
        }

        if (element.getIrregularSubElements() !== null) {
            for (let i = 0; i < element.getIrregularSubElements()!.length; i++) {
                if (!(element.getIrregularSubElements()![i] instanceof GalerkinElement)) {
                    continue;
                }
                const subElement = element.getIrregularSubElements()![i] as GalerkinElement;
                const btmp = GalerkinBasis.freshColorArray();
                const bdown2 = GalerkinBasis.freshColorArray();
                const bup2 = GalerkinBasis.freshColorArray();
                if (element.isCluster()) {
                    GalerkinBasis.push(element, bdown, subElement, bdown2, epsilon);
                } else {
                    ColorRgbMath.arrayClear(bdown2, n);
                }
                GalerkinBasis.pushPullRadianceRecursive(subElement, bdown2, btmp, galerkinState, epsilon);
                GalerkinBasis.pull(element, bup2, subElement, btmp, epsilon);
                ColorRgbMath.arrayAdd(bup, bup2, n);
            }
        }

        if (
            galerkinState.isJacobi() ||
            galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL
        ) {
            ColorRgbMath.arrayCopy(radiance, bup, n);
        } else {
            ColorRgbMath.arrayAdd(radiance, bup, n);
            ColorRgbMath.arrayAdd(unShotRadiance, bup, n);
        }
    }

    private static computeFilterCoefficients(
        parentBasis: GalerkinBasis,
        parentSize: number,
        childBasis: GalerkinBasis,
        childSize: number,
        upTransform: Matrix2x2,
        cubatureRule: CubatureRule,
        filter: number[][],
    ): void {
        for (let alpha = 0; alpha < parentSize; alpha++) {
            for (let beta = 0; beta < childSize; beta++) {
                let x = 0.0;
                for (let k = 0; k < cubatureRule.getNumberOfNodes(); k++) {
                    let up = new Vector2Dd(cubatureRule.getU(k), cubatureRule.getV(k));
                    up = upTransform.transformPoint(up);
                    x +=
                        cubatureRule.getWeight(k) *
                        parentBasis.function[alpha]!(up.x(), up.y()) *
                        childBasis.function[beta]!(cubatureRule.getU(k), cubatureRule.getV(k));
                }
                filter[alpha]![beta] = x;
            }
        }
    }

    private static freshColorArray(): ColorRgbMutable[] {
        const c = new Array<ColorRgbMutable>(GalerkinBasis.MAX_BASIS_SIZE);
        for (let i = 0; i < GalerkinBasis.MAX_BASIS_SIZE; i++) {
            c[i] = new ColorRgbMutable();
        }
        return c;
    }

    public getDescription(): string {
        return this.description;
    }

    public getSize(): number {
        return this.size;
    }

    public getFunction(alpha: number): (u: number, v: number) => number {
        return this.function[alpha]!;
    }

    public getRegularFilter(sigma: number, alpha: number, beta: number): number {
        return this.regularFilter[sigma]![alpha]![beta]!;
    }
}
