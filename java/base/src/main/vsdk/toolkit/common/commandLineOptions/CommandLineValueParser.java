package vsdk.toolkit.common.commandLineOptions;

/**
Conversions of option values that never throw: each one checks the whole
text, returns whether it is valid, and writes the value to an out
parameter (a one element array). They accept what the C++ port accepts
with `strtol` and `strtod`, so that a command line gives the same values
in every port.
*/
public final class CommandLineValueParser
{
    private CommandLineValueParser()
    {
    }

    /**
    `strtol` skips the white space that follows a first character that is
    neither a space nor a tab; the text after it is what is converted
    */
    private static int firstNonSpace(String text)
    {
        int i = 0;
        while ( i < text.length() ) {
            final char c = text.charAt(i);
            if ( c != '\n' && c != '\u000b' && c != '\f' && c != '\r' && c != ' ' && c != '\t' ) {
                break;
            }
            i++;
        }
        return i;
    }

    /**
    @return true when `text` is a decimal integer that fits in a `long`;
    then `valueRef[0]` gets it
    */
    /// BORROW: `valueRef`: valid during the call.
    public static boolean parseLong(String text, long[] valueRef)
    {
        if ( text.isEmpty() || text.charAt(0) == ' ' || text.charAt(0) == '\t' ) {
            return false;
        }
        final String digits = text.substring(firstNonSpace(text));
        if ( digits.isEmpty() ) {
            return false;
        }
        for ( int i = 0; i < digits.length(); i++ ) {
            final char c = digits.charAt(i);
            final boolean sign = i == 0 && (c == '+' || c == '-');
            if ( !sign && (c < '0' || c > '9') ) {
                return false;
            }
        }
        try {
            valueRef[0] = Long.parseLong(digits);
        }
        catch ( NumberFormatException e ) {
            // A sign alone, or a value out of the range of a long
            return false;
        }
        return true;
    }

    /**
    @return true when `text` is a decimal integer that fits in an `int`;
    then `valueRef[0]` gets it
    */
    /// BORROW: `valueRef`: valid during the call.
    public static boolean parseInteger(String text, int[] valueRef)
    {
        long[] parsed = new long[1];
        if ( !parseLong(text, parsed) || parsed[0] < Integer.MIN_VALUE || parsed[0] > Integer.MAX_VALUE ) {
            return false;
        }
        valueRef[0] = (int)parsed[0];
        return true;
    }

    /**
    @return true when `text` is a number for `strtod` (decimal or
    exponent notation; `inf` and `nan` are rejected); then `valueRef[0]`
    gets it
    */
    /// BORROW: `valueRef`: valid during the call.
    public static boolean parseDouble(String text, double[] valueRef)
    {
        if ( text.isEmpty() || text.charAt(0) == ' ' || text.charAt(0) == '\t' ) {
            return false;
        }
        // Only digits, signs, a point and an exponent: no "inf", "nan" or hexadecimal
        for ( int i = 0; i < text.length(); i++ ) {
            final char c = text.charAt(i);
            if ( !((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.' || c == 'e' || c == 'E') ) {
                return false;
            }
        }
        try {
            valueRef[0] = Double.parseDouble(text);
        }
        catch ( NumberFormatException e ) {
            return false;
        }
        return true;
    }

    /**
    Parses `count` numbers with `parseDouble`.
    @return -1 when all of them are numbers, or the index of the first one
    that is not
    */
    /// BORROW: `textsRef`, `valuesRef`: valid during the call.
    public static int parseDoubles(String[] textsRef, int count, double[] valuesRef)
    {
        double[] parsed = new double[1];
        for ( int i = 0; i < count; i++ ) {
            if ( !parseDouble(textsRef[i], parsed) ) {
                return i;
            }
            valuesRef[i] = parsed[0];
        }
        return -1;
    }

    /**
    Splits `text` at the commas: `countRef[0]` gets the number of pieces, and
    `piecesRef` (an array of at least `capacity` strings) the first `capacity`
    of them.
    */
    /// BORROW: `piecesRef`, `countRef`: valid during the call.
    public static void splitAtCommas(String text, String[] piecesRef, int capacity, int[] countRef)
    {
        int found = 0;
        int begin = 0;
        while ( true ) {
            final int comma = text.indexOf(',', begin);
            final int end = comma < 0 ? text.length() : comma;
            if ( found < capacity ) {
                piecesRef[found] = text.substring(begin, end);
            }
            found++;
            if ( comma < 0 ) {
                break;
            }
            begin = comma + 1;
        }
        countRef[0] = found;
    }
}
