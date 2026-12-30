package vsdk.toolkit.mathCore.symbolicAlgebra;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class AlgebraicExpressionBinaryOperatorNodeTest
{
    private static _AlgebraicExpressionBinaryOperatorNode node(char operator)
    {
        final _AlgebraicExpressionBinaryOperatorNode node =
            new _AlgebraicExpressionBinaryOperatorNode(new AlgebraicExpression(), operator);
        node.setLeftOperand(new _AlgebraicExpressionConstantNode(6.0));
        node.setRightOperand(new _AlgebraicExpressionConstantNode(1.5));
        return node;
    }

    @Test
    void given_nonCommutativeOperators_when_eval_then_operandOrderIsRespected()
        throws AlgebraicExpressionException
    {
        // Action
        final double difference = node('-').eval();
        final double quotient = node('/').eval();

        // Assert
        assertThat(difference).isEqualTo(4.5);
        assertThat(quotient).isEqualTo(4.0);
    }

    @Test
    void given_unknownOperator_when_eval_then_exceptionNamesIt()
    {
        // 1. Arrange
        final _AlgebraicExpressionBinaryOperatorNode node = node('%');

        // Action / Assert
        assertThatThrownBy(node::eval)
            .isInstanceOf(AlgebraicExpressionException.class)
            .hasMessageContaining("%");
    }
}
