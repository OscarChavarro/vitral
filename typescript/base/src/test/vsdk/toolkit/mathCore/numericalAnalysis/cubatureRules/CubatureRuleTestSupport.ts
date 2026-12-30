import { CubatureRule } from "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";
import { CharacterizationHash } from "../CharacterizationHash.js";

/**
Exact mean values of monomials over the domains of the rules, and the
largest relative error of a rule over all monomials of one total degree

Port of the cpp test helper `CubatureRuleTestSupport`; its `enum Domain`
values are static constants, so the call sites read as in cpp.
*/
export class CubatureRuleTestSupport {
    public static readonly UNIT_SQUARE = 0;
    public static readonly STANDARD_TRIANGLE = 1;
    public static readonly UNIT_BOX = 2;

    public static factorial(n: number): number {
        let r = 1.0;
        for (let i = 2; i <= n; i++) {
            r *= i;
        }
        return r;
    }

    /** Mean of u^a v^b t^c over the domain (c = 0 on 2D domains) */
    public static exactMean(domain: number, a: number, b: number, c: number): number {
        switch (domain) {
            case CubatureRuleTestSupport.STANDARD_TRIANGLE:
                // Integral over the triangle a! b! / (a + b + 2)!, area 1/2
                return (
                    (2.0 * CubatureRuleTestSupport.factorial(a) * CubatureRuleTestSupport.factorial(b)) /
                    CubatureRuleTestSupport.factorial(a + b + 2)
                );
            case CubatureRuleTestSupport.UNIT_BOX:
                return 1.0 / ((a + 1.0) * (b + 1.0) * (c + 1.0));
            default:
                return 1.0 / ((a + 1.0) * (b + 1.0));
        }
    }

    public static ruleMean(rule: CubatureRule, a: number, b: number, c: number): number {
        let sum = 0.0;
        for (let k = 0; k < rule.getNumberOfNodes(); k++) {
            sum +=
                rule.getWeight(k) * Math.pow(rule.getU(k), a) * Math.pow(rule.getV(k), b) * Math.pow(rule.getT(k), c);
        }
        return sum;
    }

    public static worstRelativeError(rule: CubatureRule, domain: number, degree: number): number {
        let worst = 0.0;
        const maximumC = domain === CubatureRuleTestSupport.UNIT_BOX ? degree : 0;
        for (let c = 0; c <= maximumC; c++) {
            for (let a = 0; a + c <= degree; a++) {
                const b = degree - a - c;
                const exact = CubatureRuleTestSupport.exactMean(domain, a, b, c);
                const error = Math.abs(CubatureRuleTestSupport.ruleMean(rule, a, b, c) - exact) / exact;
                worst = error > worst ? error : worst;
            }
        }
        return worst;
    }

    /** True when both rules have the same degree and bit-identical nodes and weights, in the same order */
    public static sameNodes(a: CubatureRule, b: CubatureRule): boolean {
        if (a.getNumberOfNodes() !== b.getNumberOfNodes() || a.getDegree() !== b.getDegree()) {
            return false;
        }
        for (let k = 0; k < a.getNumberOfNodes(); k++) {
            if (
                a.getU(k) !== b.getU(k) ||
                a.getV(k) !== b.getV(k) ||
                a.getT(k) !== b.getT(k) ||
                a.getWeight(k) !== b.getWeight(k)
            ) {
                return false;
            }
        }
        return true;
    }

    /** True when the rule has a node at (u, v, t) with weight w, up to rounding of the tables */
    public static hasNode(rule: CubatureRule, u: number, v: number, t: number, w: number): boolean {
        for (let k = 0; k < rule.getNumberOfNodes(); k++) {
            if (
                Math.abs(rule.getU(k) - u) < 1.0e-12 &&
                Math.abs(rule.getV(k) - v) < 1.0e-12 &&
                Math.abs(rule.getT(k) - t) < 1.0e-12 &&
                Math.abs(rule.getWeight(k) - w) < 1.0e-14
            ) {
                return true;
            }
        }
        return false;
    }

    /**
    The n-node Gauss-Legendre rule [GAUS1815] mapped to [0, 1], weights
    summing to 1: the nodes are the roots of the Legendre polynomial P_n,
    found by Newton's method on the three-term recurrence
    (k + 1) P_(k+1) = (2k + 1) x P_k - k P_(k-1), and the weights over
    [-1, 1] are 2 / ((1 - x^2) P_n'(x)^2), halved by the mapping
    */
    public static gaussLegendre(n: number, nodes: number[], weights: number[]): void {
        const pi = 3.14159265358979323846;
        for (let i = 0; i < n; i++) {
            let x = Math.cos((pi * (i + 0.75)) / (n + 0.5));
            let derivative = 1.0;
            for (let iteration = 0; iteration < 100; iteration++) {
                let previous = 1.0;
                let current = x;
                for (let k = 1; k < n; k++) {
                    const next = ((2.0 * k + 1.0) * x * current - k * previous) / (k + 1.0);
                    previous = current;
                    current = next;
                }
                derivative = (n * (x * current - previous)) / (x * x - 1.0);
                const step = current / derivative;
                x -= step;
                if (Math.abs(step) < 1.0e-17) {
                    break;
                }
            }
            nodes[i] = (x + 1.0) / 2.0;
            weights[i] = 1.0 / ((1.0 - x * x) * derivative * derivative);
        }
    }

    public static hashOf(rule: CubatureRule): bigint {
        const hash = new CharacterizationHash();
        hash.addUnsigned(rule.getNumberOfNodes());
        for (let k = 0; k < rule.getNumberOfNodes(); k++) {
            hash.addDouble(rule.getU(k));
            hash.addDouble(rule.getV(k));
            hash.addDouble(rule.getT(k));
            hash.addDouble(rule.getWeight(k));
        }
        return hash.getHash();
    }
}
