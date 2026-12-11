package vsdk.toolkit.common.commandLineOptions;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The conversions of option values, which take the whole text as the C++
port does with `strtol` and `strtod`
*/
class CommandLineValueParserTest
{
    @Test
    void wholeTextNumbers()
    {
        int[] integer = {0};
        long[] longValue = {0L};
        double[] real = {0.0};
        expectTrue(CommandLineValueParser.parseInteger("-42", integer));
        expectEq(-42, integer[0]);
        expectFalse(CommandLineValueParser.parseInteger("42x", integer));
        expectFalse(CommandLineValueParser.parseInteger("", integer));
        expectFalse(CommandLineValueParser.parseInteger(" 1", integer));
        expectFalse(CommandLineValueParser.parseInteger("4294967296", integer));
        expectTrue(CommandLineValueParser.parseLong("4294967296", longValue));
        expectTrue(CommandLineValueParser.parseDouble("1e-7", real));
        expectEq(1e-7, real[0]);
        expectTrue(CommandLineValueParser.parseDouble("8.16", real));
        expectEq(8.16, real[0]);
        expectFalse(CommandLineValueParser.parseDouble("nan", real));
        expectFalse(CommandLineValueParser.parseDouble("inf", real));
        expectFalse(CommandLineValueParser.parseDouble("0x10", real));
        expectFalse(CommandLineValueParser.parseDouble("1.5 ", real));
    }

    @Test
    void signsAsStrtolAcceptsThem()
    {
        long[] value = {0L};
        expectTrue(CommandLineValueParser.parseLong("+5", value));
        expectEq(5L, value[0]);
        expectFalse(CommandLineValueParser.parseLong("-", value));
        expectFalse(CommandLineValueParser.parseLong("+-5", value));
        expectFalse(CommandLineValueParser.parseLong("9223372036854775808", value));
        expectTrue(CommandLineValueParser.parseLong("-9223372036854775808", value));
        expectEq(Long.MIN_VALUE, value[0]);
    }
}
