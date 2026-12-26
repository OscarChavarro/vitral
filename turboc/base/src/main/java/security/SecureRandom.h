#ifndef __SECURE_RANDOM__
#define __SECURE_RANDOM__

/**
Emulation of `java.security.SecureRandom`: random bytes that can not be
guessed, from the generator of the operating system.
*/
class SecureRandom {
  public:
    /**
    Fills an array with random bytes.
    @throws IllegalStateException if the system has no generator
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    void nextBytes(unsigned char *bytesRef, int length);
};

#endif
