import { afterEach, describe, expect, it, vi } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { CubatureRule } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";

/**
Translation of `cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRuleTest.cpp`.
*/

// Documented limit: at most 20 nodes per rule
const MAXIMUM_NODES = 20;

describe("CubatureRuleTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        vi.restoreAllMocks();
    });

    it("given_nodeArrays_when_constructed_then_gettersReturnCopies", () => {
        // 1. Arrange
        const u = [0.25, 0.75];
        const v = [0.5, 0.125];
        const t = [0.0, 1.0];
        const w = [0.375, 0.625];

        // 2. Action
        const rule = new CubatureRule("two nodes", 1, 2, u, v, t, w);
        u[0] = v[0] = t[0] = w[0] = -1.0;

        // 3. Assert
        expect(rule.getDescription()).toBe("two nodes");
        expect(rule.getDegree()).toBe(1);
        expect(rule.getNumberOfNodes()).toBe(2);
        expect(rule.getU(0)).toBe(0.25);
        expect(rule.getV(0)).toBe(0.5);
        expect(rule.getT(0)).toBe(0.0);
        expect(rule.getWeight(0)).toBe(0.375);
        expect(rule.getU(1)).toBe(0.75);
        expect(rule.getV(1)).toBe(0.125);
        expect(rule.getT(1)).toBe(1.0);
        expect(rule.getWeight(1)).toBe(0.625);
    });

    it("given_maximumNumberOfNodes_when_constructed_then_allNodesKept", () => {
        // 1. Arrange
        const u: number[] = [];
        const w: number[] = [];
        for (let k = 0; k < MAXIMUM_NODES; k++) {
            u[k] = k;
            w[k] = 1.0 / MAXIMUM_NODES;
        }

        // 2. Action
        const rule = new CubatureRule("full", 0, MAXIMUM_NODES, u, u, u, w);

        // 3. Assert
        expect(rule.getNumberOfNodes()).toBe(MAXIMUM_NODES);
        expect(rule.getMaximumNumberOfNodes()).toBe(MAXIMUM_NODES);
        expect(rule.getU(MAXIMUM_NODES - 1)).toBe(MAXIMUM_NODES - 1.0);
    });

    it("given_oneNode_when_constructed_then_smallestRuleAccepted", () => {
        // 1. Arrange
        const u = [0.5];
        const v = [0.25];
        const t = [0.125];
        const w = [1.0];

        // 2. Action
        const rule = new CubatureRule("center", 1, 1, u, v, t, w);

        // 3. Assert
        expect(rule.getNumberOfNodes()).toBe(1);
        expect(rule.getU(0)).toBe(0.5);
        expect(rule.getV(0)).toBe(0.25);
        expect(rule.getT(0)).toBe(0.125);
        expect(rule.getWeight(0)).toBe(1.0);
    });

    // When fatal errors neither exit nor throw, the rule keeps its description
    // and degree but no node
    it("given_numberOfNodesOutsideRange_when_fatalErrorReturns_then_ruleKeepsNoNodes", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        const x = new Array<number>(MAXIMUM_NODES + 1).fill(0.0);
        const numbers = [-1, 0, MAXIMUM_NODES + 1];

        for (const number of numbers) {
            // 2. Action
            const rule = new CubatureRule("rejected", 3, number, x, x, x, x);

            // 3. Assert
            expect(rule.getNumberOfNodes(), `number of nodes ${number}`).toBe(0);
            expect(rule.getDegree(), `number of nodes ${number}`).toBe(3);
            expect(rule.getDescription()).toBe("rejected");
        }
        Logger.setWithFatalExceptions(true);
    });

    it("given_numberOfNodesOutsideRange_when_constructed_then_fatalError", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        const x = new Array<number>(MAXIMUM_NODES + 1).fill(0.0);

        // 2. Action and 3. Assert
        expect(() => new CubatureRule("none", 1, 0, x, x, x, x)).toThrow(VSDKFatalException);
        expect(() => new CubatureRule("too many", 1, MAXIMUM_NODES + 1, x, x, x, x)).toThrow(VSDKFatalException);
    });
});
