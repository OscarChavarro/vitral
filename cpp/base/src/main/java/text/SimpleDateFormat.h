#ifndef __JAVA_SIMPLE_DATE_FORMAT__
#define __JAVA_SIMPLE_DATE_FORMAT__

#include "java/lang/String.h"
#include "java/util/Date.h"

namespace java {

/**
Emulation of `java.text.SimpleDateFormat`, in the local time and with the names
of the English language: writes and reads the dates with a pattern.

C++ port note: the letters of the patterns are `y`, `M` (from three on, the name
of the month), `d`, `H`, `m`, `s` and `S`, and the calendar is the Gregorian one
also before 1582.
*/
class SimpleDateFormat {
  private:
    String pattern;

    static void
    checkPattern(const String &pattern);

    static bool
    isLetter(char symbol);

    int
    countRepetitions(int offset) const;

  public:
    /**
    @throws IllegalArgumentException when the pattern has a letter, out of
    single quotes, that is not one of the above
    */
    explicit SimpleDateFormat(const String &pattern);

    String
    format(const Date &date) const;

    /**
    Reads the date at the start of the text; what is after it is not looked at.
    As in Java, a number out of its range changes the next field (the month 13
    is the January of the next year), and the fields that are not in the
    pattern are the ones of the start of 1970.
    @throws ParseException when the text does not have the format
    */
    Date
    parse(const String &text) const;
};

}

#endif
