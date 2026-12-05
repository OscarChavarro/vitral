package vsdk.toolkit.io.geometry;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class _CScanfTest
{
    @Test
    void given_numberTexts_when_takingTheirFloatPrefix_then_followsTheCGrammar()
    {
        // 1. Arrange
        String[] texts = {"+1.5x", "-infinityX", "INF", "-inf", "nan(abc_1)",
            "nan(abc", "0x1.8p1", "-0x.8", "0x1p", "0x1p-2", "0xg", ".5",
            "5.", "2E-3", "1e5", "1e", "1e+"};
        int[] lengths = {4, 9, 3, 4, 10, 3, 7, 5, 3, 6, 1, 2, 2, 4, 3, 1, 1};
        double[] values = {1.5, Double.NEGATIVE_INFINITY,
            Double.POSITIVE_INFINITY, Double.NEGATIVE_INFINITY, Double.NaN,
            Double.NaN, 3.0, -0.5, 1.0, 0.25, 0.0, 0.5, 5.0, 0.002, 1e5, 1.0,
            1.0};

        for ( int i = 0; i < texts.length; i++ ) {
            double[] value = {-7};

            // Action
            int length = _CScanf.floatPrefix(texts[i], 0, value);

            // Assert
            assertThat(length).as("length of %s", texts[i])
                .isEqualTo(lengths[i]);
            assertThat(Double.valueOf(value[0])).as("value of %s", texts[i])
                .isEqualTo(Double.valueOf(values[i]));
        }
    }

    @Test
    void given_textsWithoutNumber_when_takingTheirFloatPrefix_then_isEmpty()
    {
        for ( String text : new String[] {".", "abc", "-", "", "+.e1"} ) {
            // 1. Arrange
            double[] value = {-7};

            // Action
            int length = _CScanf.floatPrefix(text, 0, value);

            // Assert
            assertThat(length).as(text).isZero();
            assertThat(value[0]).as(text).isEqualTo(-7);
        }
    }

    @Test
    void given_exponentWithoutDigits_when_scanning_then_consumesTheMarker()
    {
        // 1. Arrange
        double[] value = {0};
        double[] signed = {0};

        // Action
        int length = _CScanf.floatPrefix("1e", 0, value, true);
        int signedLength = _CScanf.floatPrefix("x2.5E-", 1, signed, true);

        // Assert
        assertThat(length).isEqualTo(2);
        assertThat(value[0]).isEqualTo(1.0);
        assertThat(signedLength).isEqualTo(5);
        assertThat(signed[0]).isEqualTo(2.5);
    }

    @Test
    void given_integerTexts_when_takingTheirPrefix_then_readsSignAndDigits()
    {
        // 1. Arrange
        String[] texts = {"-42z", "+7", "x", "99999999999999999999"};
        int[] lengths = {3, 2, 0, 20};

        for ( int i = 0; i < texts.length; i++ ) {
            long[] value = {-1};

            // Action
            int length = _CScanf.integerPrefix(texts[i], 0, value);

            // Assert
            assertThat(length).as(texts[i]).isEqualTo(lengths[i]);
        }
        long[] value = {0};
        _CScanf.integerPrefix("-42z", 0, value);
        assertThat(value[0]).isEqualTo(-42);
    }

    @Test
    void given_textsWithLeadingSpace_when_callingStrtod_then_returnsTheEnd()
    {
        // 1. Arrange
        double[] value = {0};
        double[] none = {9};

        // Action
        int end = _CScanf.strtod(" \t\n\u000b\f\r3.5rest", 0, value);
        int noEnd = _CScanf.strtod("  abc", 0, none);

        // Assert
        assertThat(end).isEqualTo(9);
        assertThat(value[0]).isEqualTo(3.5);
        assertThat(noEnd).isZero();
        assertThat(none[0]).isZero();
        assertThat(_CScanf.strtodWhole(" 2.5")).isEqualTo(2.5);
        assertThat(_CScanf.strtodWhole("2.5x")).isNull();
        assertThat(_CScanf.strtodWhole("")).isNull();
    }

    @Test
    void given_formatsAndInputs_when_scanning_then_assignsAsC()
    {
        // 1. Arrange
        int[] number = {0};
        double[] real = {0};
        String[] word = {null};
        int[] high = {0};
        int[] low = {0};

        // Action
        int all = _CScanf.sscanf("  12 -3.5e2 word", "%d %lf %s", number,
            real, word);
        int split = _CScanf.sscanf("123456", "%2d%d", high, low);
        String[] second = {null};
        int skipped = _CScanf.sscanf("hello world", "%*s %s",
            (Object)second);
        String[] prefix = {null};
        int width = _CScanf.sscanf("abcdef", "%3s", (Object)prefix);

        // Assert
        assertThat(all).isEqualTo(3);
        assertThat(number[0]).isEqualTo(12);
        assertThat(real[0]).isEqualTo(-350.0);
        assertThat(word[0]).isEqualTo("word");
        assertThat(split).isEqualTo(2);
        assertThat(high[0]).isEqualTo(12);
        assertThat(low[0]).isEqualTo(3456);
        assertThat(skipped).isEqualTo(1);
        assertThat(second[0]).isEqualTo("world");
        assertThat(width).isEqualTo(1);
        assertThat(prefix[0]).isEqualTo("abc");
    }

    @Test
    void given_inputsThatStopEarly_when_scanning_then_countsTheAssigned()
    {
        // 1. Arrange
        String[][] cases = {
            {"abc", "%d"}, {"", "%d"}, {"7", "%d %d"}, {"x=5", "x=%d"},
            {"y=5", "x=%d"}, {"", "x"}, {"1 abc", "%lf %lf"}, {"1e", "%lf"},
            {"1.5", "%*f"}, {"1 x", "%*d %d"}, {"5", "%d x"}};
        int[] expected = {0, -1, 1, 1, 0, -1, 1, 1, 0, 0, 1};

        for ( int i = 0; i < cases.length; i++ ) {
            // Action
            int assigned = cases[i][1].contains("lf") ?
                _CScanf.sscanf(cases[i][0], cases[i][1], new double[1],
                    new double[1]) :
                _CScanf.sscanf(cases[i][0], cases[i][1], new int[1],
                    new int[1]);

            // Assert
            assertThat(assigned).as("%s with %s", cases[i][0], cases[i][1])
                .isEqualTo(expected[i]);
        }
    }

    @Test
    void given_unsupportedConversions_when_scanning_then_throws()
    {
        // Action / Assert
        assertThatThrownBy(() -> _CScanf.sscanf("1.5", "%f", new double[1]))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("%lf");
        assertThatThrownBy(() -> _CScanf.sscanf("1", "%x", new int[1]))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("%x");
    }
}
