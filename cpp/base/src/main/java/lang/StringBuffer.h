#ifndef __JAVA_STRING_BUFFER__
#define __JAVA_STRING_BUFFER__

#include "java/lang/Appendable.h"
#include "java/lang/CharSequence.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

namespace java {

/**
Emulation of `java.lang.StringBuffer`: a `StringBuilder` that several threads
can use at the same time, as each method runs alone.
*/
class StringBuffer : public Appendable, public CharSequence {
  private:
    StringBuilder builder;
    ReentrantLock lock;

    StringBuffer(const StringBuffer &other);
    StringBuffer &operator=(const StringBuffer &other);

    // Locking changes the lock, also in the methods that only read
    ReentrantLock &lockOf() const { return const_cast<StringBuffer *>(this)->lock; }

  public:
    StringBuffer();
    explicit StringBuffer(const String &text);
    ~StringBuffer() override;

    int
    length() const override;

    /**
    @throws StringIndexOutOfBoundsException when the index is not in the text
    */
    char
    charAt(int index) const override;

    String
    subSequence(int start, int end) const override;

    /**
    @throws StringIndexOutOfBoundsException when `newLength` is negative
    */
    void
    setLength(int newLength);

    StringBuffer &
    append(const String &text) override;

    StringBuffer &
    append(const String &text, int start, int end) override;

    /// BORROW: `textRef`: valid during the call; never deleted here.
    StringBuffer &
    append(const char *textRef);

    StringBuffer &
    append(char ch) override;

    StringBuffer &
    append(int value);

    StringBuffer &
    append(long value);

    StringBuffer &
    append(long long value);

    StringBuffer &
    append(double value);

    StringBuffer &
    append(float value);

    StringBuffer &
    append(bool value);

    String
    toString() const override;
};

}

#endif
