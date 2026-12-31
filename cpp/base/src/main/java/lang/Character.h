#ifndef __CHARACTER__
#define __CHARACTER__

namespace java {

class Character {
  public:
    /// The argument of these methods is a code point; a negative one is
    /// in no class
    static bool isDigit(int value);

    /**
    Emulation of `Character.isSpace`: the ISO-LATIN-1 white space, without the
    vertical tab.
    */
    static bool isSpace(int value);
    static bool isLetter(int value);
};

}

#endif
