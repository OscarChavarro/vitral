#ifndef __STRING_TOKENIZER__
#define __STRING_TOKENIZER__

#include "java/lang/String.h"
namespace java {

class StringTokenizer {
  private:
    /// OWN: deleted in `StringTokenizer::dispose`.
    char *text;
    /// OWN: deleted in `StringTokenizer::dispose`.
    char *delimiters;
    int cursor;

    bool
    isDelimiter(char ch) const;

    int
    findTokenStart(int from) const;

    int
    findTokenEnd(int from) const;

  public:
    /// BORROW: `delimitersRef`: valid during the call; never deleted here.
    explicit StringTokenizer(const java::String &text, const char *delimitersRef = " \t\n\r\f");
    StringTokenizer(const StringTokenizer &) = delete;
    StringTokenizer &operator=(const StringTokenizer &) = delete;
    ~StringTokenizer();

    void
    dispose();

    bool
    hasMoreTokens() const;

    java::String
    nextToken();
};

}

#endif
