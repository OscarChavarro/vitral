import { afterEach, describe, expect, it, vi } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { CubatureDegree } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureDegree.js";
import { CubatureFamily } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureFamily.js";
import { CubatureRule } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";
import { TriangleCubatureRule } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.js";
import { expectDoubleEq } from "../../../GTestAssertions.js";
import { CubatureRuleTestSupport } from "./CubatureRuleTestSupport.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRuleTest.cpp`.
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

function ruleOf(d: number): TriangleCubatureRule {
    return new TriangleCubatureRule(ALL_REQUESTS[d]!.degree, ALL_REQUESTS[d]!.family);
}

/**
True when the rule is invariant under the permutation of the barycentric
coordinates (u, v, 1 - u - v) of its nodes: the permuted node, with the
same weight, is a node of the rule
*/
function invariantUnderPermutation(rule: CubatureRule, permutation: readonly number[]): boolean {
    for (let k = 0; k < rule.getNumberOfNodes(); k++) {
        const barycentric = [rule.getU(k), rule.getV(k), 1.0 - rule.getU(k) - rule.getV(k)];
        if (
            !CubatureRuleTestSupport.hasNode(
                rule,
                barycentric[permutation[0]!]!,
                barycentric[permutation[1]!]!,
                0.0,
                rule.getWeight(k),
            )
        ) {
            return false;
        }
    }
    return true;
}

// The two rotations and the three reflections of the triangle, as permutations of the barycentric coordinates
const ROTATIONS = [
    [1, 2, 0],
    [2, 0, 1],
];
const REFLECTIONS = [
    [1, 0, 2],
    [0, 2, 1],
    [2, 1, 0],
];

describe("TriangleCubatureRuleTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        vi.restoreAllMocks();
    });

    /**
    Degree actually built for each request (degree, family): there is no triangle
    rule of degree 6 (it gives the degree 7 rule) and no product rule over the
    triangle (Gauss product of degree 3, 5, 7 gives the non-product rule of degree
    5, 7, 9)
    */
    it("given_everyDegree_when_constructed_then_degreeAndNodesAsTabulated", () => {
        const expectedDegree = [1, 2, 3, 4, 5, 7, 7, 8, 9, 5, 7, 9];
        const expectedNodes = [1, 3, 4, 6, 7, 12, 12, 16, 19, 7, 12, 19];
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
                    CubatureRuleTestSupport.STANDARD_TRIANGLE,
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
                CubatureRuleTestSupport.STANDARD_TRIANGLE,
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
                expect(rule.getU(k) + rule.getV(k), where).toBeLessThanOrEqual(1.0 + 1.0e-15);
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
            0xb0cdfae86501e039n,
            0xa68638a53d2b0940n,
            0x7f42ff539eab1046n,
            0xf5ac89377327101fn,
            0xdcddb725cd04a490n,
            0x53a7163ba7757c31n,
            0x53a7163ba7757c31n,
            0xe856d673bcca250bn,
            0xa12f7b9da4f4106fn,
            0xdcddb725cd04a490n,
            0x53a7163ba7757c31n,
            0xa12f7b9da4f4106fn,
        ];
        for (let d = 0; d < 12; d++) {
            // 1. Arrange and 2. Action
            const rule = ruleOf(d);

            // 3. Assert
            expect(CubatureRuleTestSupport.hashOf(rule), rule.getDescription()).toBe(expected[d]);
        }
    });

    // The degree 3 rule of Stroud T2:3-1 [STRO1971] has a negative weight at the centroid
    it("given_degree3_when_constructed_then_negativeCentroidWeight", () => {
        // 1. Arrange and 2. Action
        const rule = new TriangleCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.NON_PRODUCT);

        // 3. Assert
        expect(rule.getNumberOfNodes()).toBe(4);
        expectDoubleEq(rule.getU(0), 1.0 / 3.0);
        expectDoubleEq(rule.getV(0), 1.0 / 3.0);
        expectDoubleEq(rule.getWeight(0), -27.0 / 48.0);
    });

    // No product rules over the triangle: only degrees 3, 5 and 7 have a fallback
    it("given_gaussProductWithoutFallback_when_constructed_then_fatalError", () => {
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
                () => new TriangleCubatureRule(degree, CubatureFamily.GAUSS_PRODUCT),
                `degree ${degree as number}`,
            ).toThrow(VSDKFatalException);
        }
    });

    // Every rule is invariant under the rotations of the triangle (cyclic permutations of the barycentric coordinates)
    it("given_everyDegree_when_barycentricCoordinatesRotated_then_ruleInvariant", () => {
        for (let d = 0; d < 12; d++) {
            // 1. Arrange
            const rule = ruleOf(d);

            for (const rotation of ROTATIONS) {
                // 2. Action
                const invariant = invariantUnderPermutation(rule, rotation);

                // 3. Assert
                expect(invariant, rule.getDescription()).toBe(true);
            }
        }
    });

    /**
    The rules of degree 1, 2, 3, 4, 5, 8 and 9 are fully symmetric: invariant
    under the reflections of the triangle too (orbits of 1, 3 and 6 nodes)
    */
    it("given_fullySymmetricRules_when_barycentricCoordinatesReflected_then_ruleInvariant", () => {
        const degrees = [
            CubatureDegree.DEGREE_1,
            CubatureDegree.DEGREE_2,
            CubatureDegree.DEGREE_3,
            CubatureDegree.DEGREE_4,
            CubatureDegree.DEGREE_5,
            CubatureDegree.DEGREE_8,
            CubatureDegree.DEGREE_9,
        ];
        for (const degree of degrees) {
            // 1. Arrange
            const rule = new TriangleCubatureRule(degree, CubatureFamily.NON_PRODUCT);

            for (const reflection of REFLECTIONS) {
                // 2. Action
                const invariant = invariantUnderPermutation(rule, reflection);

                // 3. Assert
                expect(invariant, rule.getDescription()).toBe(true);
            }
        }
    });

    /**
    The degree 7 rule of [GATE1988] has four orbits of 3 nodes under the
    rotations only: no reflection of the triangle leaves it invariant
    */
    it("given_degree7Rule_when_barycentricCoordinatesReflected_then_ruleNotInvariant", () => {
        // 1. Arrange
        const rule = new TriangleCubatureRule(CubatureDegree.DEGREE_7, CubatureFamily.NON_PRODUCT);

        for (const reflection of REFLECTIONS) {
            // 2. Action
            const invariant = invariantUnderPermutation(rule, reflection);

            // 3. Assert
            expect(invariant, rule.getDescription()).toBe(false);
        }
    });

    // Only the degree 3 rule of Stroud T2:3-1 [STRO1971] has a negative weight
    it("given_everyDegreeButThree_when_constructed_then_weightsPositive", () => {
        for (let d = 0; d < 12; d++) {
            // 1. Arrange and 2. Action
            const rule = ruleOf(d);
            if (rule.getDegree() === 3) {
                continue;
            }

            // 3. Assert
            for (let k = 0; k < rule.getNumberOfNodes(); k++) {
                expect(rule.getWeight(k), `${rule.getDescription()} node ${k}`).toBeGreaterThan(0.0);
            }
        }
    });

    // There is no degree 6 rule over the triangle: the degree 7 rule is built
    it("given_degree6Request_when_constructed_then_sameNodesAsDegree7", () => {
        // 1. Arrange and 2. Action
        const degree6 = new TriangleCubatureRule(CubatureDegree.DEGREE_6, CubatureFamily.NON_PRODUCT);
        const degree7 = new TriangleCubatureRule(CubatureDegree.DEGREE_7, CubatureFamily.NON_PRODUCT);

        // 3. Assert
        expect(CubatureRuleTestSupport.sameNodes(degree6, degree7)).toBe(true);
    });

    // No product rule over the triangle: Gauss product of degree 3, 5, 7 gives the non-product rule of degree 5, 7, 9
    it("given_gaussProductRequest_when_constructed_then_sameNodesAsNonProductOfDegreePlusTwo", () => {
        const requested = [CubatureDegree.DEGREE_3, CubatureDegree.DEGREE_5, CubatureDegree.DEGREE_7];
        const built = [CubatureDegree.DEGREE_5, CubatureDegree.DEGREE_7, CubatureDegree.DEGREE_9];
        for (let r = 0; r < 3; r++) {
            // 1. Arrange and 2. Action
            const product = new TriangleCubatureRule(requested[r]!, CubatureFamily.GAUSS_PRODUCT);
            const nonProduct = new TriangleCubatureRule(built[r]!, CubatureFamily.NON_PRODUCT);

            // 3. Assert
            expect(CubatureRuleTestSupport.sameNodes(product, nonProduct), `degree ${requested[r]! as number}`).toBe(
                true,
            );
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
                () => new TriangleCubatureRule(degree, CubatureFamily.NON_PRODUCT),
                `degree ${degree as number}`,
            ).toThrow(VSDKFatalException);
            expect(
                () => new TriangleCubatureRule(degree, CubatureFamily.GAUSS_PRODUCT),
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
        const degree1 = new TriangleCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

        // 2. Action
        const product = new TriangleCubatureRule(CubatureDegree.DEGREE_2, CubatureFamily.GAUSS_PRODUCT);
        const outside = new TriangleCubatureRule(10 as CubatureDegree, CubatureFamily.NON_PRODUCT);
        Logger.setWithFatalExceptions(true);

        // 3. Assert
        expect(CubatureRuleTestSupport.sameNodes(product, degree1)).toBe(true);
        expect(CubatureRuleTestSupport.sameNodes(outside, degree1)).toBe(true);
    });
});
