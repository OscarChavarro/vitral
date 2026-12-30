import { describe, expect, it } from "vitest";
import { AlgebraicExpression } from "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpression.js";
import { AlgebraicExpressionException } from "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpressionException.js";

describe("AlgebraicExpressionTest", () => {
    it.each([
        ["(sin(PI/2) + -4)", "(sin((PI) / (2.00))) + (-4.00)", -3],
        ["2^3^2", "(2.00) ^ ((3.00) ^ (2.00))", 512],
        ["8 / 4 / 2", "((8.00) / (4.00)) / (2.00)", 1],
        ["9 - 3 - 1", "((9.00) - (3.00)) - (1.00)", 5],
        ["(-0)", "-0.00", -0],
        ["sqrt 4", "sqrt(4.00)", 2],
    ])("preserves the Java expression tree and value for %s", (source, tree, value) => {
        // Action
        const expression = new AlgebraicExpression();
        expression.setExpression(source);

        // Assert
        expect(expression.toString()).toBe(tree);
        expect(expression.eval()).toBe(value);
    });

    it("preserves the previous expression after a failed parse", () => {
        // 1. Arrange
        const expression = new AlgebraicExpression();
        expression.setExpression("PI");

        // Action / Assert
        expect(() => expression.setExpression("-")).toThrow("Parse error, invalid placement for operator '-'");

        expect(() => expression.setExpression("()")).toThrow(AlgebraicExpressionException);

        // Assert
        expect(expression.eval()).toBe(Math.PI);
    });

    it("reports an unknown function even when its name is on Object.prototype", () => {
        // 1. Arrange
        const expression = new AlgebraicExpression();
        expression.setExpression("constructor(0)");

        // Action / Assert
        expect(() => expression.eval()).toThrow(
            new AlgebraicExpressionException('Unknown unary operator or function "constructor"'),
        );
    });

    it.each([
        ["8/4*2", 4],
        ["10 - 4 + 3", 9],
        ["20 - 2*3 - 4", 10],
        ["-2^2", -4],
        ["(-2)^2", 4],
        ["2^-1", 0.5],
        ["5-2", 3],
        ["5-2-1", 2],
        ["2*-3", -6],
        [".5 + 2.", 2.5],
        ["\t1 +\r\n 2\t* 3\n", 7],
        ["cbrt(-8)", -2],
        ["x-2", 3],
        ["-x + 3", -2],
        ["x - -2", 7],
        ["x-x-x", -5],
        ["-x^2", -25],
    ])("evaluates %j with x = 5 by the usual rules", (source, value) => {
        // 1. Arrange
        const expression = new AlgebraicExpression();
        expression.setExpression(source);
        expression.defineValue("x", 5);

        // Action
        const result = expression.eval();

        // Assert
        expect(result).toBeCloseTo(value, 12);
    });

    it.each(["", " \t", "()", "2 +", "+2", "2*", "sin()", "(2", "2)", "((1 + 2)", "2 3", "1.2.3", "2x"])(
        "rejects the malformed text %j",
        (source) => {
            // 1. Arrange
            const expression = new AlgebraicExpression();

            // Action / Assert
            expect(() => expression.setExpression(source)).toThrow(AlgebraicExpressionException);
        },
    );
});
