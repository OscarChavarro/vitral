import { _AlgebraicExpressionNode } from "./_AlgebraicExpressionNode.js";
import type { AlgebraicExpression } from "./AlgebraicExpression.js";
export class _AlgebraicExpressionVariableNode extends _AlgebraicExpressionNode {
    /// BORROW: `parentRef`: expression that owns the tree of this node, and outlives it
    public constructor(
        private readonly parentRef: AlgebraicExpression,
        private readonly name: string,
    ) {
        super();
    }
    public eval(): number {
        return this.parentRef.getVariableValue(this.name);
    }
    public override toString(): string {
        return this.name;
    }
}
