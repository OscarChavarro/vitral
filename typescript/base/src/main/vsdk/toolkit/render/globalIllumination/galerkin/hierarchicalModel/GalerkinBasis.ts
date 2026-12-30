import { ColorRgbMath } from "./ColorRgbMath.js";
import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import { Matrix2x2 } from "../../../../mathCore/linealAlgebra/Matrix2x2.js";
import { Vector2Dd } from "../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { CubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";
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

    /// BORROW: `elementRef`, `coefficientsRef`: valid during the call
    public static radianceAtPoint(
        elementRef: GalerkinElement | null,
        coefficientsRef: ColorRgbMutable[] | null,
        u: number,
        v: number,
    ): ColorRgbMutable {
        const c = new ColorRgbMutable();
        if (elementRef === null || coefficientsRef === null) {
            return c;
        }

        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this function
        const basisRef = GalerkinBasis.basisForVertexCount(elementRef.getFace().getNumberOfVertices());
        for (let i = 0; i < elementRef.getBasisSize(); i++) {
            const f = basisRef.function[i]!(u, v);
            c.addScaled(c, f, coefficientsRef[i]!);
        }
        return c;
    }

    /// BORROW: `elementRef`, `parentCoefficientsRef`, `childRef`, `childCoefficientsRef`: valid during the call
    public static push(
        elementRef: GalerkinElement | null,
        parentCoefficientsRef: ColorRgbMutable[] | null,
        childRef: GalerkinElement | null,
        childCoefficientsRef: ColorRgbMutable[] | null,
        epsilon: number,
    ): void {
        if (
            elementRef === null ||
            childRef === null ||
            parentCoefficientsRef === null ||
            childCoefficientsRef === null
        ) {
            return;
        }

        const sigma = childRef.getChildNumber() & 0xff; // C++: static_cast<unsigned char>
        if (elementRef.isCluster()) {
            ColorRgbMath.arrayClear(childCoefficientsRef, childRef.getBasisSize());
            childCoefficientsRef[0]!.set(
                parentCoefficientsRef[0]!.getRed(),
                parentCoefficientsRef[0]!.getGreen(),
                parentCoefficientsRef[0]!.getBlue(),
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
            ColorRgbMath.arrayClear(childCoefficientsRef, childRef.getBasisSize());
            childCoefficientsRef[0]!.set(
                parentCoefficientsRef[0]!.getRed(),
                parentCoefficientsRef[0]!.getGreen(),
                parentCoefficientsRef[0]!.getBlue(),
            );
            return;
        }

        // Parent and child basis should be the same
        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this function
        const basisRef = GalerkinBasis.basisForVertexCount(childRef.getFace().getNumberOfVertices());
        for (let beta = 0; beta < childRef.getBasisSize(); beta++) {
            childCoefficientsRef[beta]!.clear();
            for (let alpha = 0; alpha < elementRef.getBasisSize(); alpha++) {
                const f = basisRef.regularFilter[sigma]![alpha]![beta]!;
                if (f < -epsilon || f > epsilon) {
                    childCoefficientsRef[beta]!.addScaled(
                        childCoefficientsRef[beta]!,
                        f,
                        parentCoefficientsRef[alpha]!,
                    );
                }
            }
        }
    }

    /// BORROW: `topRef`, `galerkinStateRef`: valid during the call
    public static pushPullRadiance(
        topRef: GalerkinElement | null,
        galerkinStateRef: GalerkinState | null,
        epsilon: number,
    ): void {
        if (topRef === null || galerkinStateRef === null) {
            return;
        }
        const bdown = new Array<ColorRgbMutable>(GalerkinBasis.MAX_BASIS_SIZE);
        const bup = new Array<ColorRgbMutable>(GalerkinBasis.MAX_BASIS_SIZE);
        for (let i = 0; i < GalerkinBasis.MAX_BASIS_SIZE; i++) {
            bdown[i] = new ColorRgbMutable();
            bup[i] = new ColorRgbMutable();
        }
        GalerkinBasis.pushPullRadianceRecursive(topRef, bdown, bup, galerkinStateRef, epsilon);
    }

    /// BORROW: `basisRef`, `upTransformRef`, `cubaRuleRef`: valid during the call
    public static computeRegularFilterCoefficients(
        basisRef: GalerkinBasis | null,
        upTransformRef: Matrix2x2[] | null,
        cubaRuleRef: CubatureRule | null,
    ): void {
        if (basisRef === null || upTransformRef === null || cubaRuleRef === null) {
            return;
        }
        for (let sigma = 0; sigma < 4; sigma++) {
            GalerkinBasis.computeFilterCoefficients(
                basisRef,
                basisRef.size,
                basisRef,
                basisRef.size,
                upTransformRef[sigma]!,
                cubaRuleRef,
                basisRef.regularFilter[sigma]!,
            );
        }
    }

    /// BORROW (return): result of `BasisTriGalerkin.instance`, result of `BasisQuadGalerkin.instance`
    public static basisForVertexCount(numberOfVertices: number): GalerkinBasis {
        if (numberOfVertices === 3) {
            return BasisTriGalerkin.instance();
        }
        return BasisQuadGalerkin.instance();
    }

    /// BORROW (return): result of `GalerkinBasis.basisForVertexCount`
    public static mutableBasisForVertexCount(numberOfVertices: number): GalerkinBasis {
        return GalerkinBasis.basisForVertexCount(numberOfVertices);
    }

    /// BORROW: `parentRef`, `parentCoefficientsRef`, `childRef`, `childCoefficientsRef`: valid during the call
    private static pull(
        parentRef: GalerkinElement | null,
        parentCoefficientsRef: ColorRgbMutable[] | null,
        childRef: GalerkinElement | null,
        childCoefficientsRef: ColorRgbMutable[] | null,
        epsilon: number,
    ): void {
        if (
            parentRef === null ||
            parentCoefficientsRef === null ||
            childRef === null ||
            childCoefficientsRef === null
        ) {
            return;
        }

        const sigma = childRef.getChildNumber() & 0xff; // C++: static_cast<unsigned char>
        if (parentRef.isCluster()) {
            ColorRgbMath.arrayClear(parentCoefficientsRef, parentRef.getBasisSize());
            parentCoefficientsRef[0]!.scaledCopy(childRef.getArea() / parentRef.getArea(), childCoefficientsRef[0]!);
            return;
        }

        if (sigma < 0 || sigma > 3) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.ERROR,
                "stochasticJacobiPull",
                "Not yet implemented for non-regular subdivision",
            );
            ColorRgbMath.arrayClear(parentCoefficientsRef, parentRef.getBasisSize());
            // C++ assigns the value: a copy into the cells
            const childCoefficient = childCoefficientsRef[0]!;
            parentCoefficientsRef[0]!.set(
                childCoefficient.getRed(),
                childCoefficient.getGreen(),
                childCoefficient.getBlue(),
            );
            return;
        }

        // Parent and child basis should be the same
        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this function
        const basisRef = GalerkinBasis.basisForVertexCount(childRef.getFace().getNumberOfVertices());
        for (let alpha = 0; alpha < parentRef.getBasisSize(); alpha++) {
            parentCoefficientsRef[alpha]!.clear();
            for (let beta = 0; beta < childRef.getBasisSize(); beta++) {
                const f = basisRef.regularFilter[sigma]![alpha]![beta]!;
                if (f < -epsilon || f > epsilon) {
                    parentCoefficientsRef[alpha]!.addScaled(
                        parentCoefficientsRef[alpha]!,
                        f,
                        childCoefficientsRef[beta]!,
                    );
                }
            }
            parentCoefficientsRef[alpha]!.scale(0.25);
        }
    }

    /// BORROW: `elementRef`, `bdownRef`, `bupRef`, `galerkinStateRef`: valid during the call
    private static pushPullRadianceRecursive(
        elementRef: GalerkinElement,
        bdownRef: ColorRgbMutable[],
        bupRef: ColorRgbMutable[],
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        const receivedRadiance = elementRef.getReceivedRadiance() as ColorRgbMutable[];
        const radiance = elementRef.getRadiance() as ColorRgbMutable[];
        const unShotRadiance = elementRef.getUnShotRadiance() as ColorRgbMutable[];
        // Re-normalize the received radiance at this level and add to Bdown
        const n = elementRef.getBasisSize();
        for (let i = 0; i < n; i++) {
            bdownRef[i]!.addScaled(bdownRef[i]!, 1.0 / elementRef.getArea(), receivedRadiance[i]!);
            receivedRadiance[i]!.clear();
        }

        ColorRgbMath.arrayClear(bupRef, n);

        if (elementRef.getRegularSubElements() === null && elementRef.getIrregularSubElements() === null) {
            const rho = elementRef.getGalerkinState().topLevelElement(elementRef.getFaceIndex()).getRd();
            for (let i = 0; i < n; i++) {
                bupRef[i]!.scalarProduct(rho, bdownRef[i]!);
            }

            if (
                galerkinStateRef.isJacobi() ||
                galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL
            ) {
                const Ed = elementRef.getGalerkinState().topLevelElement(elementRef.getFaceIndex()).getEd();
                bupRef[0]!.add(bupRef[0]!, Ed);
            }
        }

        if (elementRef.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                if (!(elementRef.getRegularSubElements()![i] instanceof GalerkinElement)) {
                    continue;
                }
                /// BORROW: element of `elementRef.getRegularSubElements()`; valid in this function
                const childRef = elementRef.getRegularSubElements()![i] as GalerkinElement;
                const btmp = GalerkinBasis.freshColorArray();
                const bdown2 = GalerkinBasis.freshColorArray();
                const bup2 = GalerkinBasis.freshColorArray();
                GalerkinBasis.push(elementRef, bdownRef, childRef, bdown2, epsilon);
                GalerkinBasis.pushPullRadianceRecursive(childRef, bdown2, btmp, galerkinStateRef, epsilon);
                GalerkinBasis.pull(elementRef, bup2, childRef, btmp, epsilon);
                ColorRgbMath.arrayAdd(bupRef, bup2, n);
            }
        }

        if (elementRef.getIrregularSubElements() !== null) {
            for (let i = 0; i < elementRef.getIrregularSubElements()!.length; i++) {
                if (!(elementRef.getIrregularSubElements()![i] instanceof GalerkinElement)) {
                    continue;
                }
                /// BORROW: element of `elementRef.getIrregularSubElements()`; valid in this function
                const subElementRef = elementRef.getIrregularSubElements()![i] as GalerkinElement;
                const btmp = GalerkinBasis.freshColorArray();
                const bdown2 = GalerkinBasis.freshColorArray();
                const bup2 = GalerkinBasis.freshColorArray();
                if (elementRef.isCluster()) {
                    GalerkinBasis.push(elementRef, bdownRef, subElementRef, bdown2, epsilon);
                } else {
                    ColorRgbMath.arrayClear(bdown2, n);
                }
                GalerkinBasis.pushPullRadianceRecursive(subElementRef, bdown2, btmp, galerkinStateRef, epsilon);
                GalerkinBasis.pull(elementRef, bup2, subElementRef, btmp, epsilon);
                ColorRgbMath.arrayAdd(bupRef, bup2, n);
            }
        }

        if (
            galerkinStateRef.isJacobi() ||
            galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL
        ) {
            ColorRgbMath.arrayCopy(radiance, bupRef, n);
        } else {
            ColorRgbMath.arrayAdd(radiance, bupRef, n);
            ColorRgbMath.arrayAdd(unShotRadiance, bupRef, n);
        }
    }

    /// BORROW: `parentBasisRef`, `childBasisRef`, `cubatureRuleRef`, `filterRef`: valid during the call
    private static computeFilterCoefficients(
        parentBasisRef: GalerkinBasis,
        parentSize: number,
        childBasisRef: GalerkinBasis,
        childSize: number,
        upTransform: Matrix2x2,
        cubatureRuleRef: CubatureRule,
        filterRef: number[][],
    ): void {
        for (let alpha = 0; alpha < parentSize; alpha++) {
            for (let beta = 0; beta < childSize; beta++) {
                let x = 0.0;
                for (let k = 0; k < cubatureRuleRef.getNumberOfNodes(); k++) {
                    let up = new Vector2Dd(cubatureRuleRef.getU(k), cubatureRuleRef.getV(k));
                    up = upTransform.transformPoint(up);
                    x +=
                        cubatureRuleRef.getWeight(k) *
                        parentBasisRef.function[alpha]!(up.x(), up.y()) *
                        childBasisRef.function[beta]!(cubatureRuleRef.getU(k), cubatureRuleRef.getV(k));
                }
                filterRef[alpha]![beta] = x;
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
