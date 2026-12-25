#ifndef __COMMAND_LINE_VALUE_PARSER__
#define __COMMAND_LINE_VALUE_PARSER__

#include "java/lang/String.h"

/**
Conversions of command line values that report failure instead of throwing:
the whole text must be the number, with no leading or trailing characters.
Numbers are read with the C library (`strtol`, `strtod`), so a decimal text
gives the same double as before the framework existed.
*/
class CommandLineValueParser {
  private:
    CommandLineValueParser();

  public:
    /**
    @return true when `text` is a decimal integer that fits in an `int`;
    then `valueRef` gets it
    */
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static bool parseInteger(const java::String &text, int *valueRef);

    /**
    @return true when `text` is a decimal integer that fits in a `long`
    */
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static bool parseLong(const java::String &text, long *valueRef);

    /**
    @return true when `text` is a number for `strtod` (decimal or
    exponent notation; `inf` and `nan` are rejected)
    */
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static bool parseDouble(const java::String &text, double *valueRef);

    /**
    Parses `count` numbers with `parseDouble`.
    @return -1 when all of them are numbers, or the index of the first one
    that is not
    */
    /// BORROW: `textsRef`, `valuesRef`: valid during the call; never deleted here.
    static int parseDoubles(const java::String *textsRef, int count, double *valuesRef);

    /**
    Splits `text` at the commas: `countRef` gets the number of pieces, and
    `piecesRef` (an array of at least `capacity` strings) the first `capacity`
    of them.
    */
    /// BORROW: `piecesRef`, `countRef`: valid during the call; never deleted here.
    static void splitAtCommas(const java::String &text, java::String *piecesRef, int capacity, int *countRef);
};

#endif
