#include <limits.h>
#include <string.h>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyRecords.h"

_ReaderPlyRecords* _ReaderPlyRecords::of(const _ReaderPlyHeader& header, InputStream& input)
{
    if ( header.getFormat() == _ReaderPlyHeader::ASCII ) {
        return new _ReaderPlyAsciiRecords(input);
    }
    return new _ReaderPlyBinaryRecords(input, header.getFormat() == _ReaderPlyHeader::BINARY_BIG_ENDIAN);
}

_ReaderPlyRecords::_ReaderPlyRecords() : problem()
{
}

_ReaderPlyRecords::~_ReaderPlyRecords()
{
}

void _ReaderPlyRecords::fail(const String& text)
{
    if ( problem.isEmpty() ) {
        problem = text;
    }
}

BOOLEAN _ReaderPlyRecords::failed() const
{
    return !problem.isEmpty();
}

const String& _ReaderPlyRecords::getProblem() const
{
    return problem;
}

void _ReaderPlyRecords::skipList(const _ReaderPlyProperty& property)
{
    int count = readInt(property.getCountType());
    for ( int i = 0; i < count && hasMore() && !failed(); i++ ) {
        skip(property.getType());
    }
}

_ReaderPlyAsciiRecords::_ReaderPlyAsciiRecords(InputStream& input)
    : _ReaderPlyRecords(), input(input), values(), next(0)
{
}

void _ReaderPlyAsciiRecords::begin()
{
    String line;
    if ( failed() ) {
        return;
    }
    if ( !_ReaderPlyHeader::readLine(input, &line) ) {
        fail("PLY file ends before its data");
        return;
    }
    values = _ReaderPlyHeader::splitWhitespace(line);
    next = 0;
}

BOOLEAN _ReaderPlyAsciiRecords::hasMore() const
{
    return !failed() && next < values.size();
}

String _ReaderPlyAsciiRecords::nextValue()
{
    if ( next >= values.size() ) {
        next++;
        return String("");
    }
    return values.get(next++);
}

double _ReaderPlyAsciiRecords::readDouble(const String&)
{
    double value = 0.0;
    String problem;
    if ( failed() ) {
        return 0.0;
    }
    if ( !_ReaderPlyHeader::parseDouble(nextValue(), &value, &problem) ) {
        fail(problem);
        return 0.0;
    }
    return value;
}

int _ReaderPlyAsciiRecords::readInt(const String&)
{
    int value = 0;
    String problem;
    if ( failed() ) {
        return 0;
    }
    if ( !_ReaderPlyHeader::parseInt(nextValue(), &value, &problem) ) {
        fail(problem);
        return 0;
    }
    return value;
}

void _ReaderPlyAsciiRecords::skip(const String&)
{
    next++;
}

void _ReaderPlyAsciiRecords::skipRest(const _ReaderPlyElement&)
{
}

_ReaderPlyBinaryRecords::_ReaderPlyBinaryRecords(InputStream& input, BOOLEAN bigEndian)
    : _ReaderPlyRecords(), input(input), bigEndian(bigEndian)
{
}

void _ReaderPlyBinaryRecords::begin()
{
}

BOOLEAN _ReaderPlyBinaryRecords::hasMore() const
{
    return !failed();
}

static int plyTypeSize(const String& type)
{
    if ( type.equals("char") || type.equals("int8") || type.equals("uchar") ||
         type.equals("uint8") ) {
        return 1;
    }
    if ( type.equals("short") || type.equals("int16") || type.equals("ushort") ||
         type.equals("uint16") ) {
        return 2;
    }
    if ( type.equals("int") || type.equals("int32") || type.equals("uint") ||
         type.equals("uint32") || type.equals("float") || type.equals("float32") ) {
        return 4;
    }
    if ( type.equals("double") || type.equals("float64") ) {
        return 8;
    }
    return 0;
}

static BOOLEAN hostIsBigEndian()
{
    unsigned short one = 1;
    return *((unsigned char*)&one) == 0;
}

int _ReaderPlyBinaryRecords::read(const String& type, unsigned char* bytesRef)
{
    const int size = plyTypeSize(type);
    unsigned char raw[8];
    int i;

    if ( failed() ) {
        return 0;
    }
    if ( size == 0 ) {
        fail(String("PLY type \"") + type + "\" is not supported");
        return 0;
    }
    if ( FilePersistenceElement::readBytesChecked(input, raw, size) != PERSISTENCE_OK ) {
        fail("PLY file ends before its data");
        return 0;
    }
    for ( i = 0; i < size; i++ ) {
        bytesRef[i] = raw[bigEndian == hostIsBigEndian() ? i : size - 1 - i];
    }
    return size;
}

// The unsigned integer of the bytes, in the byte order of the host.
/// BORROW: `bytesRef`: valid during the call; never deleted here.
static double unsignedValue(const unsigned char* bytesRef, int size)
{
    double value = 0.0;
    int i;
    for ( i = 0; i < size; i++ ) {
        value = value * 256.0 + bytesRef[hostIsBigEndian() ? i : size - 1 - i];
    }
    return value;
}

double _ReaderPlyBinaryRecords::readDouble(const String& type)
{
    unsigned char bytes[8];
    const int size = read(type, bytes);
    double value;

    if ( size == 0 ) {
        return 0.0;
    }
    if ( type.equals("float") || type.equals("float32") ) {
        float out;
        memcpy(&out, bytes, sizeof(out));
        return out;
    }
    if ( type.equals("double") || type.equals("float64") ) {
        double out;
        memcpy(&out, bytes, sizeof(out));
        return out;
    }
    value = unsignedValue(bytes, size);
    if ( type.equals("char") || type.equals("int8") ||
         type.equals("short") || type.equals("int16") ||
         type.equals("int") || type.equals("int32") ) {
        double range = 1.0;
        int i;
        for ( i = 0; i < size; i++ ) {
            range *= 256.0;
        }
        if ( value >= range / 2.0 ) {
            value -= range;
        }
    }
    return value;
}

int _ReaderPlyBinaryRecords::readInt(const String& type)
{
    double value = readDouble(type);
    if ( Double::isNaN(value) ) {
        return 0;
    }
    if ( value >= (double)INT_MAX ) {
        return INT_MAX;
    }
    if ( value <= (double)INT_MIN ) {
        return INT_MIN;
    }
    return (int)value;
}

void _ReaderPlyBinaryRecords::skip(const String& type)
{
    unsigned char bytes[8];
    read(type, bytes);
}

void _ReaderPlyBinaryRecords::skipRest(const _ReaderPlyElement& element)
{
    long int i;
    for ( i = 0; i < element.getProperties().size() && !failed(); i++ ) {
        const _ReaderPlyProperty& property = element.getProperties().get(i);
        if ( property.isList() ) {
            skipList(property);
        }
        else {
            skip(property.getType());
        }
    }
}
