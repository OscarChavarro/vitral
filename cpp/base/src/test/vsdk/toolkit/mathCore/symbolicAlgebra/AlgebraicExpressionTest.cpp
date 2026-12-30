#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpression.h"
#include "vsdk/toolkit/mathCore/symbolicAlgebra/AlgebraicExpressionException.h"

// Value of the expression with x = 5
static double evaluate(const char *text) {
    AlgebraicExpression expression;
    expression.setExpression(text);
    expression.defineValue("x", 5.0);
    return expression.eval();
}

TEST(AlgebraicExpressionTest, OperatorsAssociateAsUsual) {
    // Action / Assert
    EXPECT_DOUBLE_EQ(evaluate("8 - 3 - 2"), 3.0);
    EXPECT_DOUBLE_EQ(evaluate("8/4/2"), 1.0);
    EXPECT_DOUBLE_EQ(evaluate("8/4*2"), 4.0);
    EXPECT_DOUBLE_EQ(evaluate("10 - 4 + 3"), 9.0);
    EXPECT_DOUBLE_EQ(evaluate("20 - 2*3 - 4"), 10.0);
    EXPECT_DOUBLE_EQ(evaluate("2 + 3*4"), 14.0);
    EXPECT_DOUBLE_EQ(evaluate("2^3^2"), 512.0);
    EXPECT_DOUBLE_EQ(evaluate("(2^3)^2"), 64.0);
}

TEST(AlgebraicExpressionTest, MinusIsAnOperatorNextToItsOperands) {
    // Action / Assert
    EXPECT_DOUBLE_EQ(evaluate("5-2"), 3.0);
    EXPECT_DOUBLE_EQ(evaluate("5-2-1"), 2.0);
    EXPECT_DOUBLE_EQ(evaluate("2*-3"), -6.0);
    EXPECT_DOUBLE_EQ(evaluate("-2^2"), -4.0);
    EXPECT_DOUBLE_EQ(evaluate("(-2)^2"), 4.0);
    EXPECT_DOUBLE_EQ(evaluate("2^-1"), 0.5);
    EXPECT_DOUBLE_EQ(evaluate("x-2"), 3.0);
    EXPECT_DOUBLE_EQ(evaluate("-x + 3"), -2.0);
    EXPECT_DOUBLE_EQ(evaluate("x - -2"), 7.0);
    EXPECT_DOUBLE_EQ(evaluate("x-x-x"), -5.0);
    EXPECT_DOUBLE_EQ(evaluate("-x^2"), -25.0);
}

TEST(AlgebraicExpressionTest, NumbersAndWhitespaceAreRead) {
    // Action / Assert
    EXPECT_DOUBLE_EQ(evaluate(".5 + 2."), 2.5);
    EXPECT_DOUBLE_EQ(evaluate("\t1 +\r\n 2\t* 3\n"), 7.0);
}

TEST(AlgebraicExpressionTest, CubicRootOfANegativeNumberIsNegative) {
    // Action / Assert
    EXPECT_DOUBLE_EQ(evaluate("cbrt(-8)"), -2.0);
    EXPECT_DOUBLE_EQ(evaluate("cbrt(27)"), 3.0);
}

TEST(AlgebraicExpressionTest, MalformedTextIsRejected) {
    // Action / Assert
    EXPECT_THROW(evaluate(""), AlgebraicExpressionException);
    EXPECT_THROW(evaluate(" \t"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("()"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("2 +"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("+2"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("sin()"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("(2"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("2)"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("((1 + 2)"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("2 3"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("1.2.3"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("2x"), AlgebraicExpressionException);
}

const double EPS = 1.0e-12;

TEST(AlgebraicExpressionTest, given_arithmeticExpression_when_eval_then_usualPrecedenceIsApplied) {
    struct Case {
        const char * text;
        double expected;
    };
    const Case cases[] = {
        {"7", 7.0},
        {"-7.5", -7.5},
        {"1 + 2", 3.0},
        {"5 - 2", 3.0},
        {"3*4", 12.0},
        {"7/2", 3.5},
        {"2^10", 1024.0},
        {"2 + 3*4", 14.0},
        {"2*3 + 4", 10.0},
        {"2*3^2", 18.0},
        {"12/2^2", 3.0},
        {"1 + 2 + 3 + 4", 10.0},
        {"2*3*4", 24.0},
        {"2^3^2", 512.0},
        {"2^-1", 0.5},
        {"-2 + 3", 1.0}};
    for ( const Case &testCase : cases ) {
        const char * text = testCase.text;
        const double expected = testCase.expected;
        // 1. Arrange
        AlgebraicExpression expression;
        expression.setExpression(text);

        // Action
        const double value = expression.eval();

        // Assert
        EXPECT_NEAR(value, expected, EPS);
    }
}

TEST(AlgebraicExpressionTest, given_parenthesizedExpression_when_eval_then_groupsAreEvaluatedFirst) {
    struct Case {
        const char * text;
        double expected;
    };
    const Case cases[] = {
        {"(7)", 7.0},
        {"((1 + 2))", 3.0},
        {"(2 + 3)*4", 20.0},
        {"4*(2 + 3)", 20.0},
        {"(1 + 2)*(3 + 4)", 21.0},
        {"((1 + 2)*(3 + 4))/(5 + 2)", 3.0},
        {"(10 - 4) - 3", 3.0},
        {"10 - (4 - 3)", 9.0},
        {"-(1 + 2)", -3.0},
        {"(2^3)^2", 64.0}};
    for ( const Case &testCase : cases ) {
        const char * text = testCase.text;
        const double expected = testCase.expected;
        // 1. Arrange
        AlgebraicExpression expression;
        expression.setExpression(text);

        // Action
        const double value = expression.eval();

        // Assert
        EXPECT_NEAR(value, expected, EPS);
    }
}

TEST(AlgebraicExpressionTest, given_function_when_eval_then_knownValuesAreObtained) {
    struct Case {
        const char * text;
        double expected;
    };
    const Case cases[] = {
        {"sin(PI/6)", 0.5},
        {"cos(PI/3)", 0.5},
        {"tan(PI/4)", 1.0},
        {"asin(1)", 1.5707963267948966},
        {"acos(-1)", 3.141592653589793},
        {"atan(1)", 0.7853981633974483},
        {"abs(-3.5)", 3.5},
        {"cbrt(27)", 3.0},
        {"ceil(1.2)", 2.0},
        {"ceil(-1.2)", -1.0},
        {"floor(1.8)", 1.0},
        {"floor(-1.2)", -2.0},
        {"sinh(ln(2))", 0.75},
        {"cosh(ln(2))", 1.25},
        {"tanh(ln(2))", 0.6},
        {"toDegrees(PI)", 180.0},
        {"toRadians(180)", 3.141592653589793},
        {"exp(0)", 1.0},
        {"log(E^3)", 3.0},
        {"ln(E^2)", 2.0},
        {"log10(1000)", 3.0},
        {"sqrt(2)*sqrt(2)", 2.0},
        {"sin(1)^2 + cos(1)^2", 1.0}};
    for ( const Case &testCase : cases ) {
        const char * text = testCase.text;
        const double expected = testCase.expected;
        // 1. Arrange
        AlgebraicExpression expression;
        expression.setExpression(text);

        // Action
        const double value = expression.eval();

        // Assert
        EXPECT_NEAR(value, expected, EPS);
    }
}

TEST(AlgebraicExpressionTest, given_expressionWithVariables_when_theyAreRedefined_then_evalFollowsTheirValues) {
    // 1. Arrange
    AlgebraicExpression expression;
    expression.setExpression("a_1*x^2 + y");
    expression.defineValue("a_1", 2.0);
    expression.defineValue("x", 3.0);
    expression.defineValue("y", -1.0);

    // Action
    const double first = expression.eval();
    expression.defineValue("x", -1.0);
    const double second = expression.eval();

    // Assert
    EXPECT_EQ(first, 17.0);
    EXPECT_EQ(second, 1.0);
    EXPECT_EQ(expression.getVariableValue("x"), -1.0);
}

TEST(AlgebraicExpressionTest, given_newExpression_when_constantsAreRead_then_piAndEAreDefined) {
    // 1. Arrange
    AlgebraicExpression expression;

    // Action
    const double pi = expression.getVariableValue("PI");
    const double e = expression.getVariableValue("E");

    // Assert
    EXPECT_EQ(pi, M_PI);
    EXPECT_EQ(e, M_E);
}

TEST(AlgebraicExpressionTest, given_undefinedVariable_when_eval_then_exceptionNamesIt) {
    // 1. Arrange
    AlgebraicExpression expression;
    expression.setExpression("1 + velocity");

    // Action / Assert
    EXPECT_THROW(expression.eval(), AlgebraicExpressionException);
    // MESSAGE hasMessageContaining "velocity"
}

TEST(AlgebraicExpressionTest, given_unknownFunction_when_eval_then_exceptionNamesIt) {
    // 1. Arrange
    AlgebraicExpression expression;
    expression.setExpression("sinc(1)");

    // Action / Assert
    EXPECT_THROW(expression.eval(), AlgebraicExpressionException);
    // MESSAGE hasMessageContaining "sinc"
}

TEST(AlgebraicExpressionTest, given_expressionNotSet_when_eval_then_exceptionIsThrownAndTextTellsIt) {
    // 1. Arrange
    AlgebraicExpression expression;

    // Action
    const java::String text = expression.toString();

    // Assert
    EXPECT_STREQ(text.c_str(), "<Invalid Expression>");
    EXPECT_THROW(expression.eval(), AlgebraicExpressionException);
}

TEST(AlgebraicExpressionTest, given_operatorWithoutOperands_when_parsed_then_exceptionIsThrown) {
    for ( const char * text : {"*", "+", "2 + *", "3*(/)"} ) {
        // 1. Arrange
        AlgebraicExpression expression;

        // Action / Assert
        EXPECT_THROW(expression.setExpression(text), AlgebraicExpressionException);
        // MESSAGE hasMessageContaining "invalid placement for operator"
    }
}

/**
The text is fully parenthesized, so parsing it again has to rebuild an
equivalent tree.
*/
TEST(AlgebraicExpressionTest, given_expression_when_itsTextIsParsedAgain_then_theValueIsTheSame) {
    const char * cases[] = {
        "2 + 3*4",
        "(2 + 3)*4",
        "-(1 + x)",
        "sin(x)/2",
        "2^3^2",
        "10 - (4 - x)",
        "abs(-x)*4"};
    for ( const char *text : cases ) {
        // 1. Arrange
        AlgebraicExpression original;
        original.setExpression(text);
        original.defineValue("x", 1.25);

        // Action
        AlgebraicExpression rebuilt;
        rebuilt.setExpression(original.toString());
        rebuilt.defineValue("x", 1.25);

        // Assert
        EXPECT_NEAR(rebuilt.eval(), original.eval(), EPS);
        EXPECT_STREQ(rebuilt.toString().c_str(), original.toString().c_str());
    }
}

TEST(AlgebraicExpressionTest, given_expression_when_convertedToText_then_groupingIsExplicit) {
    // Action
    AlgebraicExpression expression;
    expression.setExpression("a + sin(b)*2");
    const java::String text = expression.toString();

    // Assert
    EXPECT_STREQ(text.c_str(), "(a) + ((sin(b)) * (2.00))");
}

TEST(AlgebraicExpressionTest, given_operatorsOfTheSamePrecedence_when_eval_then_theyAssociateAsUsual) {
    struct Case {
        const char * text;
        double expected;
    };
    const Case cases[] = {
        {"8 - 3 - 2", 3.0},
        {"8/4/2", 1.0},
        {"8/4*2", 4.0},
        {"10 - 4 + 3", 9.0},
        {"20 - 2*3 - 4", 10.0},
        {"-2^2", -4.0},
        {"(-2)^2", 4.0},
        {"5-2", 3.0},
        {"5-2-1", 2.0},
        {"2*-3", -6.0},
        {".5 + 2.", 2.5}};
    for ( const Case &testCase : cases ) {
        const char * text = testCase.text;
        const double expected = testCase.expected;
        // 1. Arrange
        AlgebraicExpression expression;
        expression.setExpression(text);

        // Action
        const double value = expression.eval();

        // Assert
        EXPECT_NEAR(value, expected, EPS);
    }
}

TEST(AlgebraicExpressionTest, given_signNextToAVariable_when_eval_then_itIsAnOperator) {
    struct Case {
        const char * text;
        double expected;
    };
    const Case cases[] = {
        {"x-2", 3.0},
        {"-x + 3", -2.0},
        {"x - -2", 7.0},
        {"x-x-x", -5.0},
        {"-x^2", -25.0}};
    for ( const Case &testCase : cases ) {
        const char * text = testCase.text;
        const double expected = testCase.expected;
        // 1. Arrange
        AlgebraicExpression expression;
        expression.setExpression(text);
        expression.defineValue("x", 5.0);

        // Action
        const double value = expression.eval();

        // Assert
        EXPECT_NEAR(value, expected, EPS);
    }
}

TEST(AlgebraicExpressionTest, given_tabsAndLineBreaks_when_parsed_then_theyAreWhitespace) {
    // 1. Arrange
    AlgebraicExpression expression;
    expression.setExpression("\t1 +\r\n 2\t* 3\n");

    // Action
    const double value = expression.eval();

    // Assert
    EXPECT_EQ(value, 7.0);
}

TEST(AlgebraicExpressionTest, given_negativeNumber_when_cbrt_then_itsRootIsNegative) {
    // 1. Arrange
    AlgebraicExpression expression;
    expression.setExpression("cbrt(-8)");

    // Action
    const double value = expression.eval();

    // Assert
    EXPECT_NEAR(value, -2.0, EPS);
}

TEST(AlgebraicExpressionTest, given_malformedText_when_parsed_then_expressionExceptionIsThrown) {
    const char * cases[] = {
        "",
        " \t",
        "()",
        "2 +",
        "2*",
        "sin()",
        "(2",
        "2)",
        "((1 + 2)",
        "2 3",
        "+2",
        "1.2.3",
        "2x"};
    for ( const char *text : cases ) {
        // 1. Arrange
        AlgebraicExpression expression;

        // Action / Assert
        EXPECT_THROW(expression.setExpression(text), AlgebraicExpressionException);
    }
}
