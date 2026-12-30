package vsdk.toolkit.mathCore.symbolicAlgebra;
import java.io.Serial;

public class _AlgebraicExpressionVariableNode extends _AlgebraicExpressionNode
{
    @Serial private static final long serialVersionUID = 20071014L;

    /// BORROW: expression that owns the tree of this node, and outlives it.
    private AlgebraicExpression parentRef;
    private String name;

    /// BORROW: `parentRef`: expression that owns the tree of this node, and outlives it.
    public _AlgebraicExpressionVariableNode(AlgebraicExpression parentRef, String name)
    {
        this.parentRef = parentRef;
        this.name = name;
    }

    @Override
    public double eval() throws AlgebraicExpressionException
    {
        double val = parentRef.getVariableValue(name);
        return val;
    }

    @Override
    public String toString()
    {
        String msg;

        msg = name;
        return msg;
    }

}
