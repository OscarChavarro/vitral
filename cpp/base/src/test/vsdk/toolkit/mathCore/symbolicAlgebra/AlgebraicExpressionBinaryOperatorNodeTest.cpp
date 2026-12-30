#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpression.h"
#include "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpressionException.h"
#include "vsdk/toolkit/mathCore/symbolicAlgebra/_AlgebraicExpressionBinaryOperatorNode.h"
#include "vsdk/toolkit/mathCore/symbolicAlgebra/_AlgebraicExpressionConstantNode.h"

/// The value of `6 operator 1.5`
static double valueOf(char operatorChar) {
    AlgebraicExpression expression;
    _AlgebraicExpressionBinaryOperatorNode node(&expression, operatorChar);
    node.setLeftOperand(new _AlgebraicExpressionConstantNode(6.0));
    node.setRightOperand(new _AlgebraicExpressionConstantNode(1.5));
    return node.eval();
}

TEST(AlgebraicExpressionBinaryOperatorNodeTest, given_nonCommutativeOperators_when_eval_then_operandOrderIsRespected) {
    // Action
    const double difference = valueOf('-');
    const double quotient = valueOf('/');

    // Assert
    EXPECT_EQ(difference, 4.5);
    EXPECT_EQ(quotient, 4.0);
}

TEST(AlgebraicExpressionBinaryOperatorNodeTest, given_unknownOperator_when_eval_then_exceptionNamesIt) {
    // Action
    java::String message;
    try {
        valueOf('%');
    }
    catch ( const AlgebraicExpressionException &e ) {
        message = e.getMessage();
    }

    // Assert
    EXPECT_NE(message.indexOf("%"), -1);
}

TEST(AlgebraicExpressionBinaryOperatorNodeTest, given_operands_when_replaced_then_theNewOnesAreUsed) {
    // 1. Arrange
    AlgebraicExpression expression;
    _AlgebraicExpressionBinaryOperatorNode node(&expression, '-');
    node.setLeftOperand(new _AlgebraicExpressionConstantNode(6.0));
    node.setRightOperand(new _AlgebraicExpressionConstantNode(1.5));

    // Action
    node.setLeftOperand(new _AlgebraicExpressionConstantNode(10.0));
    node.setRightOperand(new _AlgebraicExpressionConstantNode(4.0));

    // Assert
    EXPECT_EQ(node.eval(), 6.0);
    EXPECT_STREQ(node.toString().c_str(), "(10.00) - (4.00)");
}
