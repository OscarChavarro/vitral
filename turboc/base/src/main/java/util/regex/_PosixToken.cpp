#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/regex/_Anchor.h"
#include "java/util/regex/_PosixToken.h"

_PosixToken
_PosixToken::of(unsigned char character)
{
    switch ( character ) {
      case '|':
        return _PosixToken(Alternative);
      case '*':
        return _PosixToken(Asterisk);
      case '+':
        return _PosixToken(Plus);
      case '?':
        return _PosixToken(Question);
      case '{':
        return _PosixToken(OpenInterval);
      case '}':
        return _PosixToken(CloseInterval);
      case '(':
        return _PosixToken(OpenGroup);
      case ')':
        return _PosixToken(CloseGroup);
      case '[':
        return _PosixToken(OpenBracket);
      case '.':
        return _PosixToken(Period);
      case '^':
        return _PosixToken(Anchor, (int)_Anchor::LineFirst);
      case '$':
        return _PosixToken(Anchor, (int)_Anchor::LineLast);
      default:
        return _PosixToken(Character, character);
    }
}

_PosixToken
_PosixToken::ofEscaped(unsigned char character)
{
    if ( character >= '1' && character <= '9' ) {
        return _PosixToken(BackReference, character - '0');
    }
    switch ( character ) {
      case '<':
        return _PosixToken(Anchor, (int)_Anchor::WordFirst);
      case '>':
        return _PosixToken(Anchor, (int)_Anchor::WordLast);
      case '`':
        return _PosixToken(Anchor, (int)_Anchor::BufferFirst);
      case '\'':
        return _PosixToken(Anchor, (int)_Anchor::BufferLast);
      case 'b':
        return _PosixToken(WordBorder);
      case 'B':
        return _PosixToken(NotWordBorder);
      case 'w':
        return _PosixToken(Word);
      case 'W':
        return _PosixToken(NotWord);
      case 's':
        return _PosixToken(Space);
      case 'S':
        return _PosixToken(NotSpace);
      default:
        return _PosixToken(Character, character);
    }
}
