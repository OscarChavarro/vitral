import { NullPointerException } from "../../../../java/lang/NullPointerException.js";
import { AlgebraicExpressionException } from "./AlgebraicExpressionException.js";
import { _AlgebraicExpressionNode } from "./_AlgebraicExpressionNode.js";

export class _AlgebraicExpressionBinaryOperatorNode extends _AlgebraicExpressionNode {
    /// OWN: part of this object until `_AlgebraicExpressionBinaryOperatorNode.setLeftOperand`
    private leftOperand: _AlgebraicExpressionNode | null = null;
    /// OWN: part of this object until `_AlgebraicExpressionBinaryOperatorNode.setRightOperand`
    private rightOperand: _AlgebraicExpressionNode | null = null;
    /// BORROW: `_parentRef`: expression that owns the tree of this node, and outlives it
    public constructor(
        _parentRef: unknown,
        private readonly operator: string,
    ) {
        super();
    }
    /// OWN: `operand`: ownership passes to this node; held until it is replaced or released with it
    public setLeftOperand(operand: _AlgebraicExpressionNode): void {
        this.leftOperand = operand;
    }
    /// OWN: `operand`: ownership passes to this node; held until it is replaced or released with it
    public setRightOperand(operand: _AlgebraicExpressionNode): void {
        this.rightOperand = operand;
    }

    public eval(): number {
        if (this.leftOperand === null) {
            throw new NullPointerException();
        }
        const left = this.leftOperand.eval();
        if (this.rightOperand === null) {
            throw new NullPointerException();
        }
        const right = this.rightOperand.eval();
        switch (this.operator) {
            case "+":
                return left + right;
            case "-":
                return left - right;
            case "*":
                return left * right;
            case "/":
                return left / right;
            case "^":
                return Math.pow(left, right);
            default:
                throw new AlgebraicExpressionException(`Unknown binary operator "${this.operator}"`);
        }
    }

    public override toString(): string {
        if (this.leftOperand === null) {
            throw new NullPointerException();
        }
        const left = this.leftOperand.toString();
        if (this.rightOperand === null) {
            throw new NullPointerException();
        }
        return `(${left}) ${this.operator} (${this.rightOperand.toString()})`;
    }
}
