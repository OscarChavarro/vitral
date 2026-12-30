package vsdk.toolkit.mathCore.symbolicAlgebra;

import java.io.Serial;

public class _AlgebraicExpressionBinaryOperatorNode extends _AlgebraicExpressionNode
{
    @Serial
    private static final long serialVersionUID = 20071014L;

    /// BORROW: expression that owns the tree of this node, and outlives it.
    private AlgebraicExpression parentRef;
    private char operator;
    /// OWN: part of this object; released with it, or in
    /// `_AlgebraicExpressionBinaryOperatorNode.setLeftOperand`.
    private _AlgebraicExpressionNode leftOperand;
    /// OWN: part of this object; released with it, or in
    /// `_AlgebraicExpressionBinaryOperatorNode.setRightOperand`.
    private _AlgebraicExpressionNode rightOperand;

    /// BORROW: `parentRef`: expression that owns the tree of this node, and outlives it.
    public _AlgebraicExpressionBinaryOperatorNode(AlgebraicExpression parentRef, char op)
    {
        this.parentRef = parentRef;
        operator = op;
    }

    /// OWN: `operand`: ownership passes to this node; released with it, or when it is replaced.
    public void setLeftOperand(_AlgebraicExpressionNode operand)
    {
        this.leftOperand = operand;
    }

    /// OWN: `operand`: ownership passes to this node; released with it, or when it is replaced.
    public void setRightOperand(_AlgebraicExpressionNode operand)
    {
        this.rightOperand = operand;
    }

    @Override
    public double eval() throws AlgebraicExpressionException
    {
        double lval = leftOperand.eval();
        double rval = rightOperand.eval();
        double val = Double.NaN;

        switch( operator ) {
          case '+':    val = lval + rval;    break;
          case '-':    val = lval - rval;    break;
          case '*':    val = lval * rval;    break;
          case '/':    val = lval / rval;    break;
          case '^':    val = Math.pow(lval, rval);    break;
          default:
            throw new AlgebraicExpressionException("Unknown binary operator \"" + operator + "\"");
        }
        return val;
    }

    @Override
    public String toString()
    {
        String msg;

        msg = "(" + leftOperand.toString() + ") " + operator + " (" + rightOperand.toString() + ")";
        return msg;
    }
}
