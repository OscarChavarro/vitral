#ifndef __CHARACTER_DATA__
#define __CHARACTER_DATA__

namespace java {

/**
The code points of the letters and of the decimal digits, as in the JDK 17
(Unicode 13), for `Character`.
*/
class _CharacterData {
  public:
    static bool isDigit(int codePoint);
    static bool isLetter(int codePoint);

  private:
    struct Range {
        int first;
        int last;
    };

    static const Range LETTERS[];
    static const Range DIGITS[];

    /// BORROW: `rangesRef`: valid during the call; never deleted here.
    static bool contains(const Range *rangesRef, int count, int codePoint);
};

}

#endif
