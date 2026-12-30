#include "java/util/regex/_Anchor.h"
#include "java/util/regex/_PosixToken.h"

namespace java {
namespace util {
namespace regex {

_PosixToken
_PosixToken::of(unsigned char character)
{
    switch ( character ) {
      case '|':
        return _PosixToken(Type::Alternative);
      case '*':
        return _PosixToken(Type::Asterisk);
      case '+':
        return _PosixToken(Type::Plus);
      case '?':
        return _PosixToken(Type::Question);
      case '{':
        return _PosixToken(Type::OpenInterval);
      case '}':
        return _PosixToken(Type::CloseInterval);
      case '(':
        return _PosixToken(Type::OpenGroup);
      case ')':
        return _PosixToken(Type::CloseGroup);
      case '[':
        return _PosixToken(Type::OpenBracket);
      case '.':
        return _PosixToken(Type::Period);
      case '^':
        return _PosixToken(Type::Anchor, (int)_Anchor::LineFirst);
      case '$':
        return _PosixToken(Type::Anchor, (int)_Anchor::LineLast);
      default:
        return _PosixToken(Type::Character, character);
    }
}

_PosixToken
_PosixToken::ofEscaped(unsigned char character)
{
    if ( character >= '1' && character <= '9' ) {
        return _PosixToken(Type::BackReference, character - '0');
    }
    switch ( character ) {
      case '<':
        return _PosixToken(Type::Anchor, (int)_Anchor::WordFirst);
      case '>':
        return _PosixToken(Type::Anchor, (int)_Anchor::WordLast);
      case '`':
        return _PosixToken(Type::Anchor, (int)_Anchor::BufferFirst);
      case '\'':
        return _PosixToken(Type::Anchor, (int)_Anchor::BufferLast);
      case 'b':
        return _PosixToken(Type::WordBorder);
      case 'B':
        return _PosixToken(Type::NotWordBorder);
      case 'w':
        return _PosixToken(Type::Word);
      case 'W':
        return _PosixToken(Type::NotWord);
      case 's':
        return _PosixToken(Type::Space);
      case 'S':
        return _PosixToken(Type::NotSpace);
      default:
        return _PosixToken(Type::Character, character);
    }
}

}
}
}
