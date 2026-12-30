import { afterEach, describe, expect, it, vi } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { CubatureDegree } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureDegree.js";
import { CubatureFamily } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureFamily.js";
import { CubatureRule } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";
import { QuadrilateralCubatureRule } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.js";
import { CubatureRuleTestSupport } from "./CubatureRuleTestSupport.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/QuadrilateralCubatureRuleTest.cpp`.
*/

// The twelve rules requested by RenderPark: the non-product rules of degree
// 1 to 9, then the Gauss product rules of degree 3, 5 and 7
interface RuleRequest {
    degree: CubatureDegree;
    family: CubatureFamily;
}

const ALL_REQUESTS: readonly RuleRequest[] = [
    { degree: CubatureDegree.DEGREE_1, family: CubatureFamily.NON_PRODUCT },
    { degree: CubatureDegree.DEGREE_2, family: CubatureFamily.NON_PRODUCT },
    { degree: CubatureDegree.DEGREE_3, family: CubatureFamily.NON_PRODUCT },
    { degree: CubatureDegree.DEGREE_4, family: CubatureFamily.NON_PRODUCT },
    { degree: CubatureDegree.DEGREE_5, family: CubatureFamily.NON_PRODUCT },
    { degree: CubatureDegree.DEGREE_6, family: CubatureFamily.NON_PRODUCT },
    { degree: CubatureDegree.DEGREE_7, family: CubatureFamily.NON_PRODUCT },
    { degree: CubatureDegree.DEGREE_8, family: CubatureFamily.NON_PRODUCT },
    { degree: CubatureDegree.DEGREE_9, family: CubatureFamily.NON_PRODUCT },
    { degree: CubatureDegree.DEGREE_3, family: CubatureFamily.GAUSS_PRODUCT },
    { degree: CubatureDegree.DEGREE_5, family: CubatureFamily.GAUSS_PRODUCT },
    { degree: CubatureDegree.DEGREE_7, family: CubatureFamily.GAUSS_PRODUCT },
];
// Relative error below which a monomial counts as integrated exactly
const EXACT = 1.0e-12;

function ruleOf(d: number): QuadrilateralCubatureRule {
    return new QuadrilateralCubatureRule(ALL_REQUESTS[d]!.degree, ALL_REQUESTS[d]!.family);
}

/**
The 8 symmetries of the square (dihedral group D4) about its center
(1/2, 1/2), on the centered coordinates (x, y) = (u - 1/2, v - 1/2), in the
order of the cpp enum SquareSymmetry: IDENTITY (x, y), U_REFLECTION (-x, y),
V_REFLECTION (x, -y), HALF_TURN (-x, -y), DIAGONAL (y, x), QUARTER_TURN
(-y, x), THREE_QUARTER_TURN (y, -x), ANTI_DIAGONAL (-y, -x)
*/
const NUMBER_OF_SQUARE_SYMMETRIES = 8;

function invariantUnderSquareSymmetry(rule: CubatureRule, symmetry: number): boolean {
    for (let k = 0; k < rule.getNumberOfNodes(); k++) {
        const x = rule.getU(k) - 0.5;
        const y = rule.getV(k) - 0.5;
        const image = [
            [x, y],
            [-x, y],
            [x, -y],
            [-x, -y],
            [y, x],
            [-y, x],
            [y, -x],
            [-y, -x],
        ];
        if (
            !CubatureRuleTestSupport.hasNode(
                rule,
                image[symmetry]![0]! + 0.5,
                image[symmetry]![1]! + 0.5,
                0.0,
                rule.getWeight(k),
            )
        ) {
            return false;
        }
    }
    return true;
}

describe("QuadrilateralCubatureRuleTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        vi.restoreAllMocks();
    });

    /**
    Degree actually built for each request (degree, family); the product rules keep their own degree
    */
    it("given_everyDegree_when_constructed_then_degreeAndNodesAsTabulated", () => {
        const expectedDegree = [1, 2, 3, 4, 5, 6, 7, 8, 9, 3, 5, 7];
        const expectedNodes = [1, 3, 4, 6, 7, 10, 12, 16, 17, 4, 9, 16];
        for (let d = 0; d < 12; d++) {
            // 1. Arrange and 2. Action
            const rule = ruleOf(d);

            // 3. Assert
            expect(rule.getDegree(), `request ${d}`).toBe(expectedDegree[d]);
            expect(rule.getNumberOfNodes(), `request ${d}`).toBe(expectedNodes[d]);
            expect(rule.getDescription()).not.toBeNull();
        }
    });

    it("given_everyDegree_when_monomialsUpToDegreeIntegrated_then_exact", () => {
        for (let d = 0; d < 12; d++) {
            // 1. Arrange
            const rule = ruleOf(d);

            for (let degree = 0; degree <= rule.getDegree(); degree++) {
                // 2. Action
                const error = CubatureRuleTestSupport.worstRelativeError(
                    rule,
                    CubatureRuleTestSupport.UNIT_SQUARE,
                    degree,
                );

                // 3. Assert
                expect(error, `${rule.getDescription()}, monomials of degree ${degree}`).toBeLessThan(EXACT);
            }
        }
    });

    // The tabulated degree is the largest one: the rules are not exact one degree above
    it("given_everyDegree_when_monomialsOfNextDegreeIntegrated_then_notExact", () => {
        for (let d = 0; d < 12; d++) {
            // 1. Arrange
            const rule = ruleOf(d);

            // 2. Action
            const error = CubatureRuleTestSupport.worstRelativeError(
                rule,
                CubatureRuleTestSupport.UNIT_SQUARE,
                rule.getDegree() + 1,
            );

            // 3. Assert
            expect(error, rule.getDescription()).toBeGreaterThan(EXACT);
        }
    });

    it("given_everyDegree_when_constructed_then_nodesInsideDomainAndWeightsSumToOne", () => {
        for (let d = 0; d < 12; d++) {
            // 1. Arrange
            const rule = ruleOf(d);
            let sum = 0.0;

            for (let k = 0; k < rule.getNumberOfNodes(); k++) {
                // 2. Action
                sum += rule.getWeight(k);

                // 3. Assert
                const where = `${rule.getDescription()} node ${k}`;
                expect(rule.getU(k), where).toBeGreaterThanOrEqual(0.0);
                expect(rule.getV(k), where).toBeGreaterThanOrEqual(0.0);
                expect(rule.getU(k), where).toBeLessThanOrEqual(1.0);
                expect(rule.getV(k), where).toBeLessThanOrEqual(1.0);
                expect(rule.getT(k), where).toBe(0.0);
            }
            expect(Math.abs(sum - 1.0), rule.getDescription()).toBeLessThanOrEqual(1.0e-15);
        }
    });

    /**
    Hashes of the nodes and weights of every rule, taken from the static
    implementation before the immutable redesign (RenderPark, 2026)
    */
    it("given_everyDegree_when_nodesHashed_then_matchPreRedesignTables", () => {
        const expected = [
            0xdd9f5935a257f119n,
            0xfdc9ce2fdfa2762cn,
            0xa8cabe26fe85d1e5n,
            0x6a26f805bc970767n,
            0x6a19c81e120d25ccn,
            0xa4a96b7b0b8955d2n,
            0x915bc3990283f0b9n,
            0xf291cbb3a18fcb66n,
            0xeba6e0cd1eb16b1fn,
            0x7bafe6aed0111c61n,
            0x10e47efd3f1be33dn,
            0x2ceb291ee548cb3dn,
        ];
        for (let d = 0; d < 12; d++) {
            // 1. Arrange and 2. Action
            const rule = ruleOf(d);

            // 3. Assert
            expect(CubatureRuleTestSupport.hashOf(rule), rule.getDescription()).toBe(expected[d]);
        }
    });

    // The product Gauss rules are the tensor products of the 1D Gauss-Legendre rules [GAUS1815]
    it("given_productDegrees_when_constructed_then_squaredNumberOfNodes", () => {
        // 1. Arrange and 2. Action
        const rule3 = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT);
        const rule5 = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_5, CubatureFamily.GAUSS_PRODUCT);
        const rule7 = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_7, CubatureFamily.GAUSS_PRODUCT);

        // 3. Assert
        expect(rule3.getNumberOfNodes()).toBe(2 * 2);
        expect(rule5.getNumberOfNodes()).toBe(3 * 3);
        expect(rule7.getNumberOfNodes()).toBe(4 * 4);
    });

    // Gauss product rules exist for odd degrees 3, 5 and 7 only
    it("given_gaussProductOfOtherDegree_when_constructed_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        const degrees = [
            CubatureDegree.DEGREE_1,
            CubatureDegree.DEGREE_2,
            CubatureDegree.DEGREE_4,
            CubatureDegree.DEGREE_6,
            CubatureDegree.DEGREE_8,
            CubatureDegree.DEGREE_9,
        ];

        // 2. Action and 3. Assert
        for (const degree of degrees) {
            expect(
                () => new QuadrilateralCubatureRule(degree, CubatureFamily.GAUSS_PRODUCT),
                `degree ${degree as number}`,
            ).toThrow(VSDKFatalException);
        }
    });

    /**
    Symmetry group of each rule, as tabulated: the product rules and the rules of
    degree 1, 3 and 7 have the full group D4; degree 2 (3 nodes at 120 degrees)
    only the reflection v -> 1 - v; the rules of [WISS1986] (degree 4, 6, 8) only
    u -> 1 - u; Radon's rule (degree 5) the group of the rectangle (both
    reflections and the half turn); the rule of [MOLL1976] (degree 9) the
    rotations only
    */
    it("given_everyDegree_when_squareSymmetriesApplied_then_invariantUnderItsSymmetryGroup", () => {
        const D4 = [true, true, true, true, true, true, true, true];
        const V_ONLY = [true, false, true, false, false, false, false, false];
        const U_ONLY = [true, true, false, false, false, false, false, false];
        const RECTANGLE = [true, true, true, true, false, false, false, false];
        const ROTATIONS = [true, false, false, true, false, true, true, false];
        const expected = [D4, V_ONLY, D4, U_ONLY, RECTANGLE, U_ONLY, D4, U_ONLY, ROTATIONS, D4, D4, D4];
        for (let d = 0; d < 12; d++) {
            // 1. Arrange
            const rule = ruleOf(d);

            for (let s = 0; s < NUMBER_OF_SQUARE_SYMMETRIES; s++) {
                // 2. Action
                const invariant = invariantUnderSquareSymmetry(rule, s);

                // 3. Assert
                expect(invariant, `${rule.getDescription()}, symmetry ${s}`).toBe(expected[d]![s]);
            }
        }
    });

    it("given_everyDegree_when_constructed_then_weightsPositive", () => {
        for (let d = 0; d < 12; d++) {
            // 1. Arrange and 2. Action
            const rule = ruleOf(d);

            // 3. Assert
            for (let k = 0; k < rule.getNumberOfNodes(); k++) {
                expect(rule.getWeight(k), `${rule.getDescription()} node ${k}`).toBeGreaterThan(0.0);
            }
        }
    });

    /**
    The Gauss product rule of degree 2n - 1 is the tensor product of the n-node
    1D Gauss-Legendre rule [GAUS1815] with itself: n^2 nodes (x_i, x_j) with
    weights w_i w_j, the 1D rule computed here from the Legendre polynomials
    */
    it("given_gaussProductDegrees_when_constructed_then_tensorProductOfGaussLegendreRule", () => {
        const degrees = [CubatureDegree.DEGREE_3, CubatureDegree.DEGREE_5, CubatureDegree.DEGREE_7];
        for (const degree of degrees) {
            // 1. Arrange
            const n = Math.trunc(((degree as number) + 1) / 2);
            const nodes = [0.0, 0.0, 0.0, 0.0];
            const weights = [0.0, 0.0, 0.0, 0.0];
            CubatureRuleTestSupport.gaussLegendre(n, nodes, weights);

            // 2. Action
            const rule = new QuadrilateralCubatureRule(degree, CubatureFamily.GAUSS_PRODUCT);

            // 3. Assert
            expect(rule.getNumberOfNodes()).toBe(n * n);
            for (let i = 0; i < n; i++) {
                for (let j = 0; j < n; j++) {
                    expect(
                        CubatureRuleTestSupport.hasNode(rule, nodes[i]!, nodes[j]!, 0.0, weights[i]! * weights[j]!),
                        `${rule.getDescription()}, node ${i},${j}`,
                    ).toBe(true);
                }
            }
        }
    });

    // The underlying int of CubatureDegree admits values outside DEGREE_1 .. DEGREE_9: no rule has them
    it("given_degreeOutsideEnumeration_when_constructed_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        const degrees = [0 as CubatureDegree, 10 as CubatureDegree];

        // 2. Action and 3. Assert
        for (const degree of degrees) {
            expect(
                () => new QuadrilateralCubatureRule(degree, CubatureFamily.NON_PRODUCT),
                `degree ${degree as number}`,
            ).toThrow(VSDKFatalException);
            expect(
                () => new QuadrilateralCubatureRule(degree, CubatureFamily.GAUSS_PRODUCT),
                `degree ${degree as number}`,
            ).toThrow(VSDKFatalException);
        }
    });

    // When fatal errors neither exit nor throw, an unsupported request builds the degree 1 rule
    it("given_unsupportedRequest_when_fatalErrorReturns_then_degree1Rule", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        const degree1 = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

        // 2. Action
        const product = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_2, CubatureFamily.GAUSS_PRODUCT);
        const outside = new QuadrilateralCubatureRule(10 as CubatureDegree, CubatureFamily.NON_PRODUCT);
        Logger.setWithFatalExceptions(true);

        // 3. Assert
        expect(CubatureRuleTestSupport.sameNodes(product, degree1)).toBe(true);
        expect(CubatureRuleTestSupport.sameNodes(outside, degree1)).toBe(true);
    });
});
