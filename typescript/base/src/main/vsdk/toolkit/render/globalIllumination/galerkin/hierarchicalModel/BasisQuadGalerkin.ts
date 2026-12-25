import { GalerkinBasis } from "./GalerkinBasis.js";

export class BasisQuadGalerkin {
    /// OWN: single object of the class, made on the first use; lives as long as the program
    private static instanceValue: GalerkinBasis | null = null;

    public static instance(): GalerkinBasis {
        if (BasisQuadGalerkin.instanceValue !== null) {
            return BasisQuadGalerkin.instanceValue;
        }

        const quadBasis = new GalerkinBasis("orthonormal basis for the unit square", GalerkinBasis.MAX_BASIS_SIZE, [
            BasisQuadGalerkin.qg0,
            BasisQuadGalerkin.qg1,
            BasisQuadGalerkin.qg2,
            BasisQuadGalerkin.qg3,
            BasisQuadGalerkin.qg4,
            BasisQuadGalerkin.qg5,
            BasisQuadGalerkin.qg6,
            BasisQuadGalerkin.qg7,
            BasisQuadGalerkin.qg8,
            BasisQuadGalerkin.qg9,
        ]);
        BasisQuadGalerkin.instanceValue = quadBasis;
        return BasisQuadGalerkin.instanceValue;
    }

    private constructor() {}

    private static qg0(_u: number, _v: number): number {
        return 1.0;
    }

    private static qg1(u: number, _v: number): number {
        return -1.732050807568877 + 3.464101615137753 * u;
    }

    private static qg2(_u: number, v: number): number {
        return -1.732050807568877 + 3.464101615137753 * v;
    }

    private static qg3(u: number, v: number): number {
        return 3.000000000000003 + -6.000000000000006 * u + -6.000000000000009 * v + 12.000000000000021 * u * v;
    }

    private static qg4(u: number, _v: number): number {
        return 2.236067977499749 + -13.416407864998552 * u + 13.416407864998591 * u * u;
    }

    private static qg5(_u: number, v: number): number {
        return 2.236067977499781 + -13.416407864998723 * v + 13.41640786499876 * v * v;
    }

    private static qg6(u: number, _v: number): number {
        return (
            -2.645751311064023 + 31.749015732770424 * u + -79.372539331927356 * u * u + 52.915026221285316 * u * u * u
        );
    }

    private static qg7(u: number, v: number): number {
        return (
            -3.872983346207165 +
            23.237900077242056 * u +
            7.745966692414697 * v +
            -46.475800154488844 * u * v +
            -23.2379000772392 * u * u +
            46.475800154488617 * u * u * v
        );
    }

    private static qg8(u: number, v: number): number {
        return (
            -3.872983346207866 +
            7.745966692416303 * u +
            23.237900077246348 * v +
            -46.475800154495623 * u * v +
            -23.237900077245619 * v * v +
            46.475800154491409 * u * v * v
        );
    }

    private static qg9(_u: number, v: number): number {
        return (
            -2.645751311064409 + 31.749015732781054 * v + -79.372539331951486 * v * v + 52.915026221299712 * v * v * v
        );
    }
}
