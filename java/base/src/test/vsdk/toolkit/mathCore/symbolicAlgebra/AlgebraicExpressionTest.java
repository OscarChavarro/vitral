package vsdk.toolkit.mathCore.symbolicAlgebra;

import java.util.Locale;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class AlgebraicExpressionTest
{
    private static final Offset<Double> EPS = Offset.offset(1.0e-12);

    private Locale previousLocale;

    @BeforeEach
    void fixLocale()
    {
        previousLocale = Locale.getDefault();
        Locale.setDefault(Locale.ROOT);
    }

    @AfterEach
    void restoreLocale()
    {
        Locale.setDefault(previousLocale);
    }

    private static AlgebraicExpression parse(String text) throws AlgebraicExpressionException
    {
        final AlgebraicExpression expression = new AlgebraicExpression();
        expression.setExpression(text);
        return expression;
    }

    @ParameterizedTest
    @CsvSource({
        "7, 7.0",
        "-7.5, -7.5",
        "1 + 2, 3.0",
        "5 - 2, 3.0",
        "3*4, 12.0",
        "7/2, 3.5",
        "2^10, 1024.0",
        "2 + 3*4, 14.0",
        "2*3 + 4, 10.0",
        "2*3^2, 18.0",
        "12/2^2, 3.0",
        "1 + 2 + 3 + 4, 10.0",
        "2*3*4, 24.0",
        "2^3^2, 512.0",
        "2^-1, 0.5",
        "-2 + 3, 1.0"
    })
    void given_arithmeticExpression_when_eval_then_usualPrecedenceIsApplied(
        String text, double expected) throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse(text);

        // Action
        final double value = expression.eval();

        // Assert
        assertThat(value).isCloseTo(expected, EPS);
    }

    @ParameterizedTest
    @CsvSource({
        "(7), 7.0",
        "((1 + 2)), 3.0",
        "(2 + 3)*4, 20.0",
        "4*(2 + 3), 20.0",
        "(1 + 2)*(3 + 4), 21.0",
        "((1 + 2)*(3 + 4))/(5 + 2), 3.0",
        "(10 - 4) - 3, 3.0",
        "10 - (4 - 3), 9.0",
        "-(1 + 2), -3.0",
        "(2^3)^2, 64.0"
    })
    void given_parenthesizedExpression_when_eval_then_groupsAreEvaluatedFirst(
        String text, double expected) throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse(text);

        // Action
        final double value = expression.eval();

        // Assert
        assertThat(value).isCloseTo(expected, EPS);
    }

    @ParameterizedTest
    @CsvSource({
        "sin(PI/6), 0.5",
        "cos(PI/3), 0.5",
        "tan(PI/4), 1.0",
        "asin(1), 1.5707963267948966",
        "acos(-1), 3.141592653589793",
        "atan(1), 0.7853981633974483",
        "abs(-3.5), 3.5",
        "cbrt(27), 3.0",
        "ceil(1.2), 2.0",
        "ceil(-1.2), -1.0",
        "floor(1.8), 1.0",
        "floor(-1.2), -2.0",
        "sinh(ln(2)), 0.75",
        "cosh(ln(2)), 1.25",
        "tanh(ln(2)), 0.6",
        "toDegrees(PI), 180.0",
        "toRadians(180), 3.141592653589793",
        "exp(0), 1.0",
        "log(E^3), 3.0",
        "ln(E^2), 2.0",
        "log10(1000), 3.0",
        "sqrt(2)*sqrt(2), 2.0",
        "sin(1)^2 + cos(1)^2, 1.0"
    })
    void given_function_when_eval_then_knownValuesAreObtained(
        String text, double expected) throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse(text);

        // Action
        final double value = expression.eval();

        // Assert
        assertThat(value).isCloseTo(expected, EPS);
    }

    @Test
    void given_expressionWithVariables_when_theyAreRedefined_then_evalFollowsTheirValues()
        throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse("a_1*x^2 + y");
        expression.defineValue("a_1", 2.0);
        expression.defineValue("x", 3.0);
        expression.defineValue("y", -1.0);

        // Action
        final double first = expression.eval();
        expression.defineValue("x", -1.0);
        final double second = expression.eval();

        // Assert
        assertThat(first).isEqualTo(17.0);
        assertThat(second).isEqualTo(1.0);
        assertThat(expression.getVariableValue("x")).isEqualTo(-1.0);
    }

    @Test
    void given_newExpression_when_constantsAreRead_then_piAndEAreDefined()
        throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = new AlgebraicExpression();

        // Action
        final double pi = expression.getVariableValue("PI");
        final double e = expression.getVariableValue("E");

        // Assert
        assertThat(pi).isEqualTo(Math.PI);
        assertThat(e).isEqualTo(Math.E);
    }

    @Test
    void given_undefinedVariable_when_eval_then_exceptionNamesIt()
        throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse("1 + velocity");

        // Action / Assert
        assertThatThrownBy(expression::eval)
            .isInstanceOf(AlgebraicExpressionException.class)
            .hasMessageContaining("velocity");
    }

    @Test
    void given_unknownFunction_when_eval_then_exceptionNamesIt()
        throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse("sinc(1)");

        // Action / Assert
        assertThatThrownBy(expression::eval)
            .isInstanceOf(AlgebraicExpressionException.class)
            .hasMessageContaining("sinc");
    }

    @Test
    void given_expressionNotSet_when_eval_then_exceptionIsThrownAndTextTellsIt()
    {
        // 1. Arrange
        final AlgebraicExpression expression = new AlgebraicExpression();

        // Action
        final String text = expression.toString();

        // Assert
        assertThat(text).isEqualTo("<Invalid Expression>");
        assertThatThrownBy(expression::eval).isInstanceOf(AlgebraicExpressionException.class);
    }

    @ParameterizedTest
    @ValueSource(strings = {"*", "+", "2 + *", "3*(/)"})
    void given_operatorWithoutOperands_when_parsed_then_exceptionIsThrown(String text)
    {
        // 1. Arrange
        final AlgebraicExpression expression = new AlgebraicExpression();

        // Action / Assert
        assertThatThrownBy(() -> expression.setExpression(text))
            .isInstanceOf(AlgebraicExpressionException.class)
            .hasMessageContaining("invalid placement for operator");
    }

    /**
    The text is fully parenthesized, so parsing it again has to rebuild an
    equivalent tree.
    */
    @ParameterizedTest
    @ValueSource(strings = {
        "2 + 3*4", "(2 + 3)*4", "-(1 + x)", "sin(x)/2", "2^3^2", "10 - (4 - x)", "abs(-x)*4"})
    void given_expression_when_itsTextIsParsedAgain_then_theValueIsTheSame(String text)
        throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression original = parse(text);
        original.defineValue("x", 1.25);

        // Action
        final AlgebraicExpression rebuilt = parse(original.toString());
        rebuilt.defineValue("x", 1.25);

        // Assert
        assertThat(rebuilt.eval()).isCloseTo(original.eval(), EPS);
        assertThat(rebuilt).hasToString(original.toString());
    }

    @Test
    void given_expression_when_convertedToText_then_groupingIsExplicit()
        throws AlgebraicExpressionException
    {
        // Action
        final String text = parse("a + sin(b)*2").toString();

        // Assert
        assertThat(text).isEqualTo("(a) + ((sin(b)) * (2.00))");
    }

    @ParameterizedTest
    @CsvSource({
        "8 - 3 - 2, 3.0",
        "8/4/2, 1.0",
        "8/4*2, 4.0",
        "10 - 4 + 3, 9.0",
        "20 - 2*3 - 4, 10.0",
        "-2^2, -4.0",
        "(-2)^2, 4.0",
        "5-2, 3.0",
        "5-2-1, 2.0",
        "2*-3, -6.0",
        ".5 + 2., 2.5"
    })
    void given_operatorsOfTheSamePrecedence_when_eval_then_theyAssociateAsUsual(
        String text, double expected) throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse(text);

        // Action
        final double value = expression.eval();

        // Assert
        assertThat(value).isCloseTo(expected, EPS);
    }

    @ParameterizedTest
    @CsvSource({"x-2, 3.0", "-x + 3, -2.0", "x - -2, 7.0", "x-x-x, -5.0", "-x^2, -25.0"})
    void given_signNextToAVariable_when_eval_then_itIsAnOperator(String text, double expected)
        throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse(text);
        expression.defineValue("x", 5.0);

        // Action
        final double value = expression.eval();

        // Assert
        assertThat(value).isCloseTo(expected, EPS);
    }

    @Test
    void given_tabsAndLineBreaks_when_parsed_then_theyAreWhitespace()
        throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse("\t1 +\r\n 2\t* 3\n");

        // Action
        final double value = expression.eval();

        // Assert
        assertThat(value).isEqualTo(7.0);
    }

    @Test
    void given_negativeNumber_when_cbrt_then_itsRootIsNegative()
        throws AlgebraicExpressionException
    {
        // 1. Arrange
        final AlgebraicExpression expression = parse("cbrt(-8)");

        // Action
        final double value = expression.eval();

        // Assert
        assertThat(value).isCloseTo(-2.0, EPS);
    }

    @ParameterizedTest
    @ValueSource(strings = {
        "", " \t", "()", "2 +", "2*", "sin()", "(2", "2)", "((1 + 2)", "2 3", "+2", "1.2.3", "2x"})
    void given_malformedText_when_parsed_then_expressionExceptionIsThrown(String text)
    {
        // 1. Arrange
        final AlgebraicExpression expression = new AlgebraicExpression();

        // Action / Assert
        assertThatThrownBy(() -> expression.setExpression(text))
            .isInstanceOf(AlgebraicExpressionException.class);
    }
}
