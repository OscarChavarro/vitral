#ifndef __STRING_BUFFER__
#define __STRING_BUFFER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Appendable.h"
#include "java/lang/CharSequence.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

/**
Emulation of `java.lang.StringBuffer`: a `StringBuilder` that several threads
can use at the same time, as each method runs alone.
*/
class StringBuffer : public Appendable, public CharSequence {
  private:
    StringBuilder builder;
    ReentrantLock lock;

  protected:
    void
    appendText(const String &text);

    void
    appendRange(const String &text, int start, int end);

    void
    appendCharacter(char ch);

  private:
    StringBuffer(const StringBuffer &other);
    StringBuffer &operator=(const StringBuffer &other);

    // Locking changes the lock, also in the methods that only read
    ReentrantLock &lockOf() const { return ((StringBuffer *)(this))->lock; }

  public:
    StringBuffer();
    explicit StringBuffer(const String &text);
    virtual ~StringBuffer();

    int
    length() const;

    /**
    @throws StringIndexOutOfBoundsException when the index is not in the text
    */
    char
    charAt(int index) const;

    String
    subSequence(int start, int end) const;

    /**
    @throws StringIndexOutOfBoundsException when `newLength` is negative
    */
    void
    setLength(int newLength);

    StringBuffer &
    append(const String &text);

    StringBuffer &
    append(const String &text, int start, int end);

    /// BORROW: `textRef`: valid during the call; never deleted here.
    StringBuffer &
    append(const char *textRef);

    StringBuffer &
    append(char ch);

    StringBuffer &
    append(int value);

    StringBuffer &
    append(long value);

#ifdef VSDK_HAS_LONG_LONG
    StringBuffer &
    append(long long value);
#endif

    StringBuffer &
    append(double value);

    /// As Java `append(boolean)` (BOOLEAN is an `int`: it cannot overload append)
    StringBuffer &
    appendBoolean(BOOLEAN value);

    String
    toString() const;
};

#endif
