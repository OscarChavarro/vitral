#ifndef __STRING_BUILDER__
#define __STRING_BUILDER__

#include "java/lang/Appendable.h"
#include "java/lang/CharSequence.h"
#include "java/lang/String.h"
namespace java {

class StringBuilder : public Appendable, public CharSequence {
  private:
    /// OWN: deleted in `StringBuilder::dispose`, `StringBuilder::ensureCapacity`.
    char *value;
    int lengthValue;
    int capacity;

    void
    ensureCapacity(int requiredLength);

    /// BORROW: `textRef`: valid during the call; never deleted here.
    void
    assignText(const char *textRef, int textLength);

  public:
    StringBuilder();
    StringBuilder(const StringBuilder &other);
    explicit StringBuilder(const String &text);
    ~StringBuilder() override;

    void
    dispose();

    StringBuilder &
    operator=(const StringBuilder &other);

    int
    length() const override;

    char
    charAt(int index) const override;

    /**
    @throws StringIndexOutOfBoundsException when the range is not in the text
    */
    String
    subSequence(int start, int end) const override;

    /**
    As Java `StringBuilder.setLength`: truncates the text, or extends it
    with null characters (which end the text given by `toString`, a C
    string).
    @throws IndexOutOfBoundsException when `newLength` is negative
    */
    void
    setLength(int newLength);

    StringBuilder &
    append(const String &text) override;

    StringBuilder &
    append(const String &text, int start, int end) override;

    /// BORROW: `textRef`: valid during the call; never deleted here.
    StringBuilder &
    append(const char *textRef);

    /// BORROW: `textRef`: valid during the call; never deleted here.
    StringBuilder &
    append(const char *textRef, int offset, int textLength);

    StringBuilder &
    append(char ch) override;

    StringBuilder &
    append(int value);

    StringBuilder &
    append(long value);

    StringBuilder &
    append(long long value);

    StringBuilder &
    append(unsigned int value);

    StringBuilder &
    append(unsigned long value);

    StringBuilder &
    append(unsigned long long value);

    /// As Java, with the text of `Double.toString` (i.e. "1.0")
    StringBuilder &
    append(double value);

    /// As Java, with the text of `Float.toString`: 0.1f is "0.1"
    StringBuilder &
    append(float value);

    /// As Java: "true" or "false"
    StringBuilder &
    append(bool value);

    String
    toString() const override;
};

}

#endif
