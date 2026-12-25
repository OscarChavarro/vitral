#ifndef __READER_PLY_HEADER__
#define __READER_PLY_HEADER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

// A property of an element: a scalar of a type, or a list of values of a
// type preceded by their count, of the count type.
class _ReaderPlyProperty {
  private:
    String name;
    BOOLEAN list;
    String countType;
    String type;

  public:
    _ReaderPlyProperty();
    // A scalar property.
    _ReaderPlyProperty(const String& name, const String& type);
    // A list property.
    _ReaderPlyProperty(const String& name, const String& countType, const String& type);

    // True for the list of vertex indices of a face.
    BOOLEAN isFaceIndexList() const;

    const String &getName() const { return name; }
    BOOLEAN isList() const { return list; }
    const String &getCountType() const { return countType; }
    const String &getType() const { return type; }
};

class _ReaderPlyElement {
  private:
    String name;
    int count;
    ArrayList<_ReaderPlyProperty> properties;

  public:
    // Only used by ArrayList
    _ReaderPlyElement();
    _ReaderPlyElement(const String& name, int count);

    const String &getName() const { return name; }
    int getCount() const { return count; }
    const ArrayList<_ReaderPlyProperty> &getProperties() const { return properties; }
    ArrayList<_ReaderPlyProperty> &getProperties() { return properties; }
};

// The header of a PLY file: its format and its elements, each with a number
// of records and the properties of a record. Keywords are read in any case.
class _ReaderPlyHeader {
  public:
    enum {
        ASCII = 0,
        BINARY_LITTLE_ENDIAN = 1,
        BINARY_BIG_ENDIAN = 2
    };

  private:
    int format;
    ArrayList<_ReaderPlyElement> elements;

  public:
    _ReaderPlyHeader();

    // Reads the header up to its `end_header` line. FALSE, with the problem,
    // when the stream is not PLY, its format is not supported, or the header
    // ends early or has a malformed line (Java throws for them).
    /// BORROW: `headerRef`, `problemRef`: valid during the call; never deleted here.
    static BOOLEAN read(InputStream& input, _ReaderPlyHeader* headerRef, String* problemRef);

    // The next line, without its end (`\n`, and `\r` anywhere); FALSE at the
    // end of the stream. The bytes are read one by one, since binary data
    // may follow.
    /// BORROW: `lineRef`: valid during the call; never deleted here.
    static BOOLEAN readLine(InputStream& input, String* lineRef);

    static ArrayList<String> splitWhitespace(const String& line);

    // Java's `Integer.parseInt` and `Double.parseDouble`, without
    // exceptions: FALSE, with the problem, when the text is not a number.
    /// BORROW: `valueRef`, `problemRef`: valid during the call; never deleted here.
    static BOOLEAN parseInt(const String& text, int* valueRef, String* problemRef);
    /// BORROW: `valueRef`, `problemRef`: valid during the call; never deleted here.
    static BOOLEAN parseDouble(const String& text, double* valueRef, String* problemRef);

    int getFormat() const { return format; }
    const ArrayList<_ReaderPlyElement> &getElements() const { return elements; }
    ArrayList<_ReaderPlyElement> &getElements() { return elements; }
};

#endif
