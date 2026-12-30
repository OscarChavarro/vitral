import { afterEach, describe, expect, it, vi } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { BoxCubatureRule } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/BoxCubatureRule.js";
import { CubatureDegree } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureDegree.js";
import { CubatureFamily } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureFamily.js";
import { CubatureRuleTestSupport } from "./CubatureRuleTestSupport.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/BoxCubatureRuleTest.cpp`.
*/

// Relative error below which a monomial counts as integrated exactly
const EXACT = 1.0e-12;

describe("BoxCubatureRuleTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        vi.restoreAllMocks();
    });

    it("given_supportedDegrees_when_constructed_then_degreeAndNodesAsTabulated", () => {
        // 1. Arrange and 2. Action
        const cornersAndCenter = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);
        const product = new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT);

        // 3. Assert
        expect(cornersAndCenter.getDegree()).toBe(1);
        expect(cornersAndCenter.getNumberOfNodes()).toBe(9);
        expect(product.getDegree()).toBe(3);
        expect(product.getNumberOfNodes()).toBe(8);
    });

    it("given_supportedDegrees_when_monomialsIntegrated_then_exactUpToDegreeOnly", () => {
        const rules = [
            new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT),
            new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT),
        ];
        for (const rule of rules) {
            // 1. Arrange

            // 2. Action and 3. Assert
            for (let degree = 0; degree <= rule.getDegree(); degree++) {
                expect(
                    CubatureRuleTestSupport.worstRelativeError(rule, CubatureRuleTestSupport.UNIT_BOX, degree),
                    `${rule.getDescription()}, monomials of degree ${degree}`,
                ).toBeLessThan(EXACT);
            }
            expect(
                CubatureRuleTestSupport.worstRelativeError(
                    rule,
                    CubatureRuleTestSupport.UNIT_BOX,
                    rule.getDegree() + 1,
                ),
                rule.getDescription(),
            ).toBeGreaterThan(EXACT);
        }
    });

    it("given_supportedDegrees_when_constructed_then_nodesInsideUnitBoxAndWeightsSumToOne", () => {
        const rules = [
            new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT),
            new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT),
        ];
        for (const rule of rules) {
            // 1. Arrange
            let sum = 0.0;

            for (let k = 0; k < rule.getNumberOfNodes(); k++) {
                // 2. Action
                sum += rule.getWeight(k);

                // 3. Assert
                expect(rule.getU(k)).toBeGreaterThanOrEqual(0.0);
                expect(rule.getV(k)).toBeGreaterThanOrEqual(0.0);
                expect(rule.getT(k)).toBeGreaterThanOrEqual(0.0);
                expect(rule.getU(k)).toBeLessThanOrEqual(1.0);
                expect(rule.getV(k)).toBeLessThanOrEqual(1.0);
                expect(rule.getT(k)).toBeLessThanOrEqual(1.0);
                expect(rule.getWeight(k)).toBeGreaterThan(0.0);
            }
            expect(Math.abs(sum - 1.0), rule.getDescription()).toBeLessThanOrEqual(1.0e-15);
        }
    });

    // Hash of the degree 1 rule from the static implementation before its immutable redesign (RenderPark, 2026)
    it("given_degree1_when_nodesHashed_then_matchPreRedesignTable", () => {
        // 1. Arrange and 2. Action
        const rule = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

        // 3. Assert
        expect(CubatureRuleTestSupport.hashOf(rule)).toBe(0xffc4693e9589ebc4n);
    });

    it("given_unsupportedDegree_when_constructed_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        expect(() => new BoxCubatureRule(CubatureDegree.DEGREE_2, CubatureFamily.NON_PRODUCT)).toThrow(
            VSDKFatalException,
        );
        expect(() => new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.NON_PRODUCT)).toThrow(
            VSDKFatalException,
        );
        expect(() => new BoxCubatureRule(CubatureDegree.DEGREE_9, CubatureFamily.NON_PRODUCT)).toThrow(
            VSDKFatalException,
        );
        expect(() => new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.GAUSS_PRODUCT)).toThrow(
            VSDKFatalException,
        );
        expect(() => new BoxCubatureRule(CubatureDegree.DEGREE_7, CubatureFamily.GAUSS_PRODUCT)).toThrow(
            VSDKFatalException,
        );
    });

    /**
    Every (degree, family) pair: only (1, NON_PRODUCT) and (3, GAUSS_PRODUCT)
    build a rule, any other pair is a fatal error
    */
    it("given_everyDegreeAndFamily_when_constructed_then_onlyTwoRulesExist", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        const families = [CubatureFamily.NON_PRODUCT, CubatureFamily.GAUSS_PRODUCT];

        for (const family of families) {
            for (let degree = 0; degree <= 10; degree++) {
                const supported =
                    (family === CubatureFamily.NON_PRODUCT && degree === 1) ||
                    (family === CubatureFamily.GAUSS_PRODUCT && degree === 3);

                // 2. Action and 3. Assert
                if (supported) {
                    const rule = new BoxCubatureRule(degree as CubatureDegree, family);
                    expect(rule.getDegree()).toBe(degree);
                } else {
                    expect(
                        () => new BoxCubatureRule(degree as CubatureDegree, family),
                        `degree ${degree} family ${family as number}`,
                    ).toThrow(VSDKFatalException);
                }
            }
        }
    });

    /**
    Both rules are invariant under the 48 symmetries of the cube about its
    center: the 6 permutations of the axes combined with the 8 reflections
    */
    it("given_supportedDegrees_when_cubeSymmetriesApplied_then_ruleInvariant", () => {
        const rules = [
            new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT),
            new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT),
        ];
        const permutations = [
            [0, 1, 2],
            [1, 2, 0],
            [2, 0, 1],
            [1, 0, 2],
            [0, 2, 1],
            [2, 1, 0],
        ];
        for (const rule of rules) {
            for (const permutation of permutations) {
                for (let reflection = 0; reflection < 8; reflection++) {
                    // 1. Arrange
                    let invariant = true;

                    // 2. Action
                    for (let k = 0; k < rule.getNumberOfNodes(); k++) {
                        const centered = [rule.getU(k) - 0.5, rule.getV(k) - 0.5, rule.getT(k) - 0.5];
                        const image = [0.0, 0.0, 0.0];
                        for (let axis = 0; axis < 3; axis++) {
                            const sign = ((reflection >> axis) & 1) !== 0 ? -1.0 : 1.0;
                            image[axis] = sign * centered[permutation[axis]!]! + 0.5;
                        }
                        invariant =
                            invariant &&
                            CubatureRuleTestSupport.hasNode(rule, image[0]!, image[1]!, image[2]!, rule.getWeight(k));
                    }

                    // 3. Assert
                    expect(invariant, `${rule.getDescription()}, reflection ${reflection}`).toBe(true);
                }
            }
        }
    });

    // [BEKA1996]: the 8 corners of the box and its center, weight 1/9 each
    it("given_degree1_when_constructed_then_cornersAndCenterOfUnitBox", () => {
        // 1. Arrange and 2. Action
        const rule = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

        // 3. Assert
        expect(rule.getNumberOfNodes()).toBe(9);
        for (let corner = 0; corner < 8; corner++) {
            expect(
                CubatureRuleTestSupport.hasNode(rule, corner & 1, (corner >> 1) & 1, (corner >> 2) & 1, 1.0 / 9.0),
                `corner ${corner}`,
            ).toBe(true);
        }
        expect(CubatureRuleTestSupport.hasNode(rule, 0.5, 0.5, 0.5, 1.0 / 9.0)).toBe(true);
    });

    // The degree 3 rule is the cube of the 2-node 1D Gauss-Legendre rule [GAUS1815]
    it("given_degree3Product_when_constructed_then_tensorProductOfGaussLegendreRule", () => {
        // 1. Arrange
        const nodes = [0.0, 0.0];
        const weights = [0.0, 0.0];
        CubatureRuleTestSupport.gaussLegendre(2, nodes, weights);

        // 2. Action
        const rule = new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT);

        // 3. Assert
        expect(rule.getNumberOfNodes()).toBe(8);
        for (let i = 0; i < 2; i++) {
            for (let j = 0; j < 2; j++) {
                for (let k = 0; k < 2; k++) {
                    expect(
                        CubatureRuleTestSupport.hasNode(
                            rule,
                            nodes[i]!,
                            nodes[j]!,
                            nodes[k]!,
                            weights[i]! * weights[j]! * weights[k]!,
                        ),
                        `node ${i},${j},${k}`,
                    ).toBe(true);
                }
            }
        }
    });

    // When fatal errors neither exit nor throw, an unsupported request builds the degree 1 rule
    it("given_unsupportedRequest_when_fatalErrorReturns_then_degree1Rule", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        const degree1 = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

        // 2. Action
        const unsupported = new BoxCubatureRule(CubatureDegree.DEGREE_5, CubatureFamily.GAUSS_PRODUCT);
        Logger.setWithFatalExceptions(true);

        // 3. Assert
        expect(CubatureRuleTestSupport.sameNodes(unsupported, degree1)).toBe(true);
    });
});
