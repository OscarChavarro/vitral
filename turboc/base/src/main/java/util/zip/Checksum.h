#ifndef __CHECKSUM__
#define __CHECKSUM__

/**
Emulation of `java.util.zip.Checksum`: a number that is computed from bytes,
to find out whether they were damaged.

C++ port note: the value is an unsigned number of 32 bits, because `long` has
32 in some platforms.
*/
class Checksum {
  public:
    virtual ~Checksum() {}

    /// @param value a byte: only its lowest 8 bits are used
    virtual void
    update(int value) = 0;

    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    virtual void
    update(const unsigned char *bytesRef, int offset, int length) = 0;

    virtual unsigned long
    getValue() const = 0;

    virtual void
    reset() = 0;
};

#endif
