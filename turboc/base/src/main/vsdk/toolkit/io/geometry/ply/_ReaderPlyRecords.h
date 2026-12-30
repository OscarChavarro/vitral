#ifndef __READER_PLY_RECORDS__
#define __READER_PLY_RECORDS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h"

// The values of the element records of a PLY file, which are the same for
// its three formats once read: an ASCII record is a line of numbers, and a
// binary record is a run of scalars of the types of the header.
//
// Where Java throws (the stream ends before a record or a value, a value is
// not a number, a type is not supported), the records keep the first
// problem, and give 0 for the values from then on.
class _ReaderPlyRecords {
  private:
    String problem;

  protected:
    // Keeps the first problem.
    void fail(const String& text);

  public:
    // A new reader of the records, owned by the caller.
    /// OWN (return): new object; the caller deletes it.
    static _ReaderPlyRecords* of(const _ReaderPlyHeader& header, InputStream& input);

    _ReaderPlyRecords();
    virtual ~_ReaderPlyRecords();

    BOOLEAN failed() const;
    const String& getProblem() const;

    // Starts the next record.
    virtual void begin() = 0;

    // FALSE when an ASCII record has no values left.
    virtual BOOLEAN hasMore() const = 0;

    virtual double readDouble(const String& type) = 0;

    virtual int readInt(const String& type) = 0;

    virtual void skip(const String& type) = 0;

    // Skips what is left of the record.
    virtual void skipRest(const _ReaderPlyElement& element) = 0;

    // Skips a list property, with as many values as the record has.
    void skipList(const _ReaderPlyProperty& property);
};

class _ReaderPlyAsciiRecords : public _ReaderPlyRecords {
  private:
    /// BORROW: stream of the caller; must outlive this object; never deleted here.
    InputStream& input;
    ArrayList<String> values;
    int next;

    // The next value, or "" past the end of the record.
    String nextValue();

  public:
    _ReaderPlyAsciiRecords(InputStream& input);

    virtual void begin();
    virtual BOOLEAN hasMore() const;
    virtual double readDouble(const String& type);
    virtual int readInt(const String& type);
    virtual void skip(const String& type);
    // The line of the record is already read.
    virtual void skipRest(const _ReaderPlyElement& element);
};

class _ReaderPlyBinaryRecords : public _ReaderPlyRecords {
  private:
    /// BORROW: stream of the caller; must outlive this object; never deleted here.
    InputStream& input;
    BOOLEAN bigEndian;

    // The bytes of a scalar in the byte order of the host, and its size;
    // 0 after a problem.
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    int read(const String& type, unsigned char* bytesRef);

  public:
    _ReaderPlyBinaryRecords(InputStream& input, BOOLEAN bigEndian);

    virtual void begin();
    virtual BOOLEAN hasMore() const;
    virtual double readDouble(const String& type);
    // Java's `(int)` of the value: 0 for NaN, saturated to the int range.
    virtual int readInt(const String& type);
    virtual void skip(const String& type);
    virtual void skipRest(const _ReaderPlyElement& element);
};

#endif
