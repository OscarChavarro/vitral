#ifndef __JAVA_STRING_READER__
#define __JAVA_STRING_READER__

#include "java/io/Reader.h"
#include "java/lang/String.h"

namespace java {

/**
Emulation of `java.io.StringReader`: gives the characters of a text. After
`close`, its other methods throw `IOException`.
*/
class StringReader : public Reader {
  private:
    String text;
    int length;
    int next;
    int marked;
    bool closed;

    void
    requireOpen() const;

  public:
    explicit StringReader(const String &text);
    ~StringReader() override;

    int
    read() override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(char *bufferRef, int offset, int length) override;

    /**
    As Java, a negative `count` goes back, and at the end of the text nothing
    is skipped.
    @return the characters skipped, negative when it goes back
    */
    long
    skip(long count);

    /**
    Marks this place, where `reset` goes back.
    @param readAheadLimit not used, but not negative
    @throws IllegalArgumentException when it is negative
    */
    void
    mark(int readAheadLimit);

    /**
    Goes to the marked place, or to the start.
    */
    void
    reset();

    void
    close() override;
};

}

#endif
