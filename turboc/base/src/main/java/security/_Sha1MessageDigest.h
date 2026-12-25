#ifndef __SHA1_MESSAGE_DIGEST__
#define __SHA1_MESSAGE_DIGEST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/security/MessageDigest.h"

/**
The SHA-1 of FIPS 180-4, a hash of 160 bits (internal to `MessageDigest`, as
`sun.security.provider.SHA` of the JDK): the message, padded to a whole
number of blocks of 64 bytes, changes the five words of the hash one block at
a time.

Turbo C++ port note: the words of 32 bits are `unsigned long`, the only type
of at least 32 bits of Turbo C++ 3.0, which has 64 bits in a modern compiler:
every result is masked to its 32 low bits.
*/
class _Sha1MessageDigest : public MessageDigest {
  private:
    // The five words of the hash of the blocks processed
    unsigned long state[5];
    // The bytes of the block that is not complete yet
    unsigned char block[64];
    int blockLength;
    // The number of bytes given since the last reset, in two words
    unsigned long byteCountLow;
    unsigned long byteCountHigh;
    // The message schedule of the block that is processed
    unsigned long schedule[80];

    void
    appendToBlock(unsigned char value);

    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    void
    processBlock(const unsigned char *bytesRef);

  protected:
    int
    engineGetDigestLength() const;

    void
    engineUpdate(unsigned char input);

    /// BORROW: `inputRef`: valid during the call; never deleted here.
    void
    engineUpdate(const unsigned char *inputRef, int offset, int length);

    /// BORROW: `outputRef`: valid during the call; never deleted here.
    int
    engineDigest(unsigned char *outputRef, int offset, int length);

    void
    engineReset();

  public:
    static const int DIGEST_LENGTH = 20;

    explicit _Sha1MessageDigest(const String &algorithm);
    virtual ~_Sha1MessageDigest();
};

#endif
