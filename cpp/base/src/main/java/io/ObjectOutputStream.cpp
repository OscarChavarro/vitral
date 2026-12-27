#include <typeinfo>

#include "java/io/NotSerializableException.h"
#include "java/io/ObjectOutputStream.h"
#include "java/io/_ModifiedUtf8.h"
#include "java/lang/IndexOutOfBoundsException.h"

namespace java {

ObjectOutputStream::ObjectOutputStream(OutputStream *outputRef) : blockOutput(outputRef), dataOutput(&blockOutput) {
    dataOutput.writeShort(STREAM_MAGIC);
    dataOutput.writeShort(STREAM_VERSION);
    blockOutput.setBlockDataMode(true);
}

ObjectOutputStream::~ObjectOutputStream() {
}

void
ObjectOutputStream::writeObject(const String &text) {
    const bool oldMode = blockOutput.setBlockDataMode(false);
    const long long length = _ModifiedUtf8::encodedLength(text);
    if ( length <= 0xFFFF ) {
        dataOutput.writeByte(TC_STRING);
        dataOutput.writeShort(static_cast<int>(length));
    } else {
        dataOutput.writeByte(TC_LONGSTRING);
        dataOutput.writeLong(length);
    }
    _ModifiedUtf8::encode(text, &blockOutput);
    blockOutput.setBlockDataMode(oldMode);
}

void
ObjectOutputStream::writeObject(const Object *objectRef) {
    if ( objectRef != nullptr ) {
        throw NotSerializableException(typeid(*objectRef).name());
    }
    const bool oldMode = blockOutput.setBlockDataMode(false);
    dataOutput.writeByte(TC_NULL);
    blockOutput.setBlockDataMode(oldMode);
}

void
ObjectOutputStream::reset() {
    blockOutput.setBlockDataMode(false);
    dataOutput.writeByte(TC_RESET);
    blockOutput.setBlockDataMode(true);
}

void
ObjectOutputStream::write(int value) {
    blockOutput.write(value);
}

void
ObjectOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    if ( offset < 0 || length < 0 ) {
        throw IndexOutOfBoundsException();
    }
    blockOutput.write(bufferRef, offset, length);
}

void
ObjectOutputStream::writeBoolean(bool value) {
    dataOutput.writeBoolean(value);
}

void
ObjectOutputStream::writeByte(int value) {
    dataOutput.writeByte(value);
}

void
ObjectOutputStream::writeShort(int value) {
    dataOutput.writeShort(value);
}

void
ObjectOutputStream::writeChar(int value) {
    dataOutput.writeChar(value);
}

void
ObjectOutputStream::writeInt(int value) {
    dataOutput.writeInt(value);
}

void
ObjectOutputStream::writeLong(long long value) {
    dataOutput.writeLong(value);
}

void
ObjectOutputStream::writeFloat(float value) {
    dataOutput.writeFloat(value);
}

void
ObjectOutputStream::writeDouble(double value) {
    dataOutput.writeDouble(value);
}

void
ObjectOutputStream::writeBytes(const String &text) {
    dataOutput.writeBytes(text);
}

void
ObjectOutputStream::writeChars(const String &text) {
    dataOutput.writeChars(text);
}

void
ObjectOutputStream::writeUTF(const String &text) {
    dataOutput.writeUTF(text);
}

void
ObjectOutputStream::drain() {
    blockOutput.drain();
}

void
ObjectOutputStream::flush() {
    blockOutput.flush();
}

void
ObjectOutputStream::close() {
    blockOutput.close();
}

}
