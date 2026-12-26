#ifndef __DECIMAL_FORMAT__
#define __DECIMAL_FORMAT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/lang/StringBuffer.h"
#include "java/text/FieldPosition.h"

/**
Emulation of `java.text.DecimalFormat` with the symbols of the English
language: writes a number with the digits of a pattern, rounded to the nearest
one, and to the even digit when both are at the same distance.

C++ port note: the patterns only have `#`, `0`, `,` and `.`: without a prefix, a
suffix, a percent, an exponent nor a pattern for the negative numbers.
*/
class DecimalFormat {
  private:
    int minimumIntegerDigits;
    int minimumFractionDigits;
    int maximumFractionDigits;
    // Digits of each group of the integer part, 0 without groups
    int groupingSize;
    BOOLEAN decimalSeparatorAlwaysShown;

    static void
    throwMalformed(const String &pattern);

    void
    applyPattern(const String &pattern);

    /// BORROW: `positionRef`: field to look for, or null; valid during the call; never deleted here.
    void
    write(BOOLEAN isNegative, const String &integerDigits, const String &fractionDigits, StringBuffer &out,
          FieldPosition *positionRef) const;

  public:
    enum Field { INTEGER_FIELD = 0, FRACTION_FIELD = 1 };

    /**
    With the pattern `#,##0.###`.
    */
    DecimalFormat();

    /**
    @throws IllegalArgumentException when the pattern is not valid, or has
    something that is not in this port
    */
    explicit DecimalFormat(const String &pattern);

    String
    format(double value) const;

    String
    format(long value) const;

    // An integer is a `long`, as in Java, and not a `double`
    String format(int value) const { return format((long)value); }

#ifdef VSDK_HAS_LONG_LONG
    String
    format(long long value) const;
#endif

    /**
    Adds the text to `out`.
    @param position gives the place in `out` of its field
    @return `out`
    */
    StringBuffer &
    format(double value, StringBuffer &out, FieldPosition &position) const;

    StringBuffer &
    format(long value, StringBuffer &out, FieldPosition &position) const;

#ifdef VSDK_HAS_LONG_LONG
    StringBuffer &
    format(long long value, StringBuffer &out, FieldPosition &position) const;
#endif
};

#endif
