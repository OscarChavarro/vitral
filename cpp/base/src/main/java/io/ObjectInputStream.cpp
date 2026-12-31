#include "java/io/EOFException.h"
#include "java/io/ObjectInputStream.h"
#include "java/io/OptionalDataException.h"
#include "java/io/StreamCorruptedException.h"
#include "java/io/WriteAbortedException.h"
#include "java/io/_ModifiedUtf8.h"
#include "java/lang/ClassNotFoundException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/ArrayList.txx"

namespace java {

static StreamCorruptedException
invalidHandle(int handle) {
    return StreamCorruptedException(String::format("invalid handle value: %08X", static_cast<unsigned int>(handle)));
}

static StreamCorruptedException
invalidTypeCode(int code) {
    return StreamCorruptedException(String::format("invalid type code: %02X", static_cast<unsigned int>(code)));
}

ObjectInputStream::ObjectInputStream(InputStream *inputRef) : blockInput(inputRef), dataInput(&blockInput), handles() {
    const unsigned int magic = static_cast<unsigned int>(dataInput.readUnsignedShort());
    const unsigned int version = static_cast<unsigned int>(dataInput.readUnsignedShort());
    if ( magic != static_cast<unsigned int>(STREAM_MAGIC) || version != static_cast<unsigned int>(STREAM_VERSION) ) {
        throw StreamCorruptedException(String::format("invalid stream header: %04X%04X", magic, version));
    }
    blockInput.setBlockDataMode(true);
}

ObjectInputStream::~ObjectInputStream() {
}

int
ObjectInputStream::peekByte() {
    const int value = blockInput.peek();
    if ( value < 0 ) {
        throw EOFException();
    }
    return value;
}

void
ObjectInputStream::forgetOnReset() {
    if ( blockInput.takeReset() ) {
        handles.clear();
    }
}

String *
ObjectInputStream::readObject() {
    const bool oldMode = blockInput.getBlockDataMode();
    const int remaining = blockInput.currentBlockRemaining();
    if ( remaining > 0 ) {
        throw OptionalDataException(remaining);
    }
    blockInput.setBlockDataMode(false);
    try {
        /// OWN: handed to the caller, or null.
        String *text = readContent(oldMode);
        blockInput.setBlockDataMode(oldMode);
        return text;
    }
    catch ( ... ) {
        blockInput.setBlockDataMode(oldMode);
        throw;
    }
}

String *
ObjectInputStream::readContent(bool oldMode) {
    // Found by a read of primitive values
    forgetOnReset();
    int code = peekByte();
    while ( code == TC_RESET ) {
        blockInput.read();
        handles.clear();
        code = peekByte();
    }
    switch ( code ) {
      case TC_NULL:
        blockInput.read();
        return nullptr;
      case TC_REFERENCE: {
        blockInput.read();
        const int handle = dataInput.readInt();
        if ( handle < baseWireHandle || handle - baseWireHandle >= handles.size() ) {
            throw invalidHandle(handle);
        }
        return new String(handles.get(handle - baseWireHandle));
      }
      case TC_STRING:
        blockInput.read();
        return readText(dataInput.readUnsignedShort());
      case TC_LONGSTRING:
        blockInput.read();
        return readText(dataInput.readLong());
      case TC_BLOCKDATA:
      case TC_BLOCKDATALONG:
        if ( oldMode ) {
            blockInput.setBlockDataMode(true);
            blockInput.peek();
            throw OptionalDataException(blockInput.currentBlockRemaining());
        }
        throw StreamCorruptedException("unexpected block data");
      case TC_ENDBLOCKDATA:
        if ( oldMode ) {
            throw OptionalDataException(true);
        }
        throw StreamCorruptedException("unexpected end of block data");
      case TC_EXCEPTION:
        throw WriteAbortedException("writing aborted");
      case TC_CLASSDESC:
      case TC_OBJECT:
      case TC_ARRAY:
      case TC_CLASS:
      case TC_PROXYCLASSDESC:
      case TC_ENUM:
        failWithClass();
        return nullptr;
      default:
        throw invalidTypeCode(code);
    }
}

/**
@throws ClassNotFoundException with the name of the class of the object, or the
one of its first interface when it is a proxy
@throws StreamCorruptedException when the class is not after the object, as
there are no classes read before
*/
void
ObjectInputStream::failWithClass() {
    int code = dataInput.readUnsignedByte();
    if ( code != TC_CLASSDESC && code != TC_PROXYCLASSDESC ) {
        code = dataInput.readUnsignedByte();
    }
    if ( code == TC_REFERENCE ) {
        throw invalidHandle(dataInput.readInt());
    }
    if ( code != TC_CLASSDESC && code != TC_PROXYCLASSDESC ) {
        throw invalidTypeCode(code);
    }
    if ( code == TC_PROXYCLASSDESC ) {
        // The number of interfaces
        dataInput.readInt();
    }
    throw ClassNotFoundException(dataInput.readUTF());
}

String *
ObjectInputStream::readText(long long length) {
    handles.add(_ModifiedUtf8::read(&blockInput, length));
    return new String(handles.get(handles.size() - 1));
}

int
ObjectInputStream::read() {
    return dataInput.read();
}

int
ObjectInputStream::read(unsigned char *bufferRef, int offset, int length) {
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    return dataInput.read(bufferRef, offset, length);
}

void
ObjectInputStream::readFully(unsigned char *bufferRef, int offset, int length) {
    dataInput.readFully(bufferRef, offset, length);
}

int
ObjectInputStream::skipBytes(int count) {
    return dataInput.skipBytes(count);
}

bool
ObjectInputStream::readBoolean() {
    return dataInput.readBoolean();
}

signed char
ObjectInputStream::readByte() {
    return dataInput.readByte();
}

int
ObjectInputStream::readUnsignedByte() {
    return dataInput.readUnsignedByte();
}

short
ObjectInputStream::readShort() {
    return dataInput.readShort();
}

int
ObjectInputStream::readUnsignedShort() {
    return dataInput.readUnsignedShort();
}

unsigned short
ObjectInputStream::readChar() {
    return dataInput.readChar();
}

int
ObjectInputStream::readInt() {
    return dataInput.readInt();
}

long long
ObjectInputStream::readLong() {
    return dataInput.readLong();
}

float
ObjectInputStream::readFloat() {
    return dataInput.readFloat();
}

double
ObjectInputStream::readDouble() {
    return dataInput.readDouble();
}

String
ObjectInputStream::readLine() {
    return dataInput.readLine();
}

String
ObjectInputStream::readUTF() {
    const int length = dataInput.readUnsignedShort();
    return _ModifiedUtf8::read(&dataInput, length);
}

long
ObjectInputStream::skip(long count) {
    return dataInput.skip(count);
}

int
ObjectInputStream::available() {
    return dataInput.available();
}

void
ObjectInputStream::close() {
    handles.clear();
    blockInput.close();
}

void
ObjectInputStream::dispose() {
}

}
