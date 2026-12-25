#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"

const char *const MonitoredPersistenceElement::IMPLICITLY_CLOSED = "implicitly closed";

/// BORROW (return): string constant; never deleted by the caller.
static const char *
statusName(int status)
{
    switch ( status ) {
      case PERSISTENCE_END_OF_STREAM: return "PERSISTENCE_END_OF_STREAM";
      case PERSISTENCE_IO_ERROR: return "PERSISTENCE_IO_ERROR";
      case PERSISTENCE_INVALID_ARGUMENT: return "PERSISTENCE_INVALID_ARGUMENT";
      case PERSISTENCE_NOT_SEEKABLE: return "PERSISTENCE_NOT_SEEKABLE";
      default: return "PERSISTENCE_OK";
    }
}

/// The shortest text that gives back the number: 9 digits for floats, 17 for doubles
static String
numberText(double value, int digits)
{
    char buffer[40];

    sprintf(buffer, "%.*g", digits, value);
    return String(buffer);
}

/// The text, cut at the longest value of an event
static String
shortText(const String &text)
{
    if ( text.length() > PersistenceEvent::MAXIMUM_VALUE_LENGTH ) {
        return text.substring(0, PersistenceEvent::MAXIMUM_VALUE_LENGTH);
    }
    return text;
}

MonitoredPersistenceElement::MonitoredPersistenceElement(PersistenceElement *innerRef, PersistenceEventSink *sinkRef):
    innerRef(innerRef), sinkRef(sinkRef), openLabels(NULL), currentPosition(0), nextSequence(0), nextLabelId(0),
    valueCapture(FALSE), positionQueryCapture(FALSE)
{
    long offset = 0;

    if ( innerRef->isSeekable() && innerRef->position(&offset) == PERSISTENCE_OK ) {
        currentPosition = offset;
    }
}

MonitoredPersistenceElement::~MonitoredPersistenceElement()
{
    while ( openLabels != NULL ) {
        /// OWN: entry taken out of the stack `openLabels`; deleted in this loop with its label.
        MonitoredPersistenceOpenLabel *top = openLabels;
        openLabels = top->getBelow();
        delete top->getLabel();
        delete top;
    }
}

PersistenceElement *
MonitoredPersistenceElement::getInner()
{
    return innerRef;
}

void
MonitoredPersistenceElement::setValueCapture(BOOLEAN valueCapture)
{
    this->valueCapture = valueCapture;
}

void
MonitoredPersistenceElement::setPositionQueryCapture(BOOLEAN positionQueryCapture)
{
    this->positionQueryCapture = positionQueryCapture;
}

//= Reporting ===============================================================

int
MonitoredPersistenceElement::parentLabelId() const
{
    return openLabels == NULL ? -1 : openLabels->getLabel()->getId();
}

long
MonitoredPersistenceElement::innerPosition(long estimate)
{
    long offset = 0;

    return innerRef->position(&offset) == PERSISTENCE_OK ? offset : estimate;
}

void
MonitoredPersistenceElement::report(PersistenceOperation operation, PersistenceDataType dataType,
                                    PersistenceByteOrder byteOrder, long start, long width, const String &value)
{
    PersistenceEvent event;

    currentPosition = start + width;
    event.setSequence(nextSequence++);
    event.setOperation(operation);
    event.setDataType(dataType);
    event.setByteOrder(byteOrder);
    event.setOffset(start);
    event.setLength(width);
    event.setValuePresent(valueCapture && (operation == PERSISTENCE_OP_READ ||
                                      operation == PERSISTENCE_OP_WRITE));
    if ( event.hasValue() ) {
        event.setValue(shortText(value));
    }
    event.setParentLabelId(parentLabelId());
    sinkRef->accept(event);
}

int
MonitoredPersistenceElement::reportFailure(int status, PersistenceDataType dataType, PersistenceByteOrder byteOrder,
                                           long start)
{
    PersistenceEvent event;

    currentPosition = innerPosition(start);
    event.setSequence(nextSequence++);
    event.setOperation(PERSISTENCE_OP_ERROR);
    event.setDataType(dataType);
    event.setByteOrder(byteOrder);
    event.setOffset(start);
    event.setLength(currentPosition > start ? currentPosition - start : 0);
    event.setParentLabelId(parentLabelId());
    event.setErrorPresent(TRUE);
    event.setError(statusName(status));
    sinkRef->accept(event);
    return status;
}

int
MonitoredPersistenceElement::readText(int status, PersistenceDataType dataType, long start, String *textRef)
{
    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, dataType, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = *textRef;
    }
    report(PERSISTENCE_OP_READ, dataType, PERSISTENCE_NOT_APPLICABLE, start, innerPosition(start) - start,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeText(int status, PersistenceDataType dataType, long start, const char *textRef)
{
    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, dataType, PERSISTENCE_NOT_APPLICABLE, start);
    }
    /// BORROW: parameter `textRef`, string constant; valid in this function; never deleted here.
    const char *writtenRef = textRef == NULL ? "" : textRef;
    report(PERSISTENCE_OP_WRITE, dataType, PERSISTENCE_NOT_APPLICABLE, start, (long)strlen(writtenRef) + 1,
           String(writtenRef));
    return status;
}

//= Position ================================================================

BOOLEAN
MonitoredPersistenceElement::isSeekable()
{
    return innerRef->isSeekable();
}

int
MonitoredPersistenceElement::position(long *offsetRef)
{
    PersistenceEvent event;

    if ( offsetRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( positionQueryCapture ) {
        event.setSequence(nextSequence++);
        event.setOperation(PERSISTENCE_OP_SEEK);
        event.setOffset(currentPosition);
        event.setTargetOffset(currentPosition);
        event.setParentLabelId(parentLabelId());
        sinkRef->accept(event);
    }
    *offsetRef = currentPosition;
    return PERSISTENCE_OK;
}

int
MonitoredPersistenceElement::seek(long offset)
{
    long start = currentPosition;
    int status = innerRef->seek(offset);
    PersistenceEvent event;

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start);
    }
    currentPosition = offset;
    event.setSequence(nextSequence++);
    event.setOperation(PERSISTENCE_OP_SEEK);
    event.setOffset(start);
    event.setTargetOffset(offset);
    event.setParentLabelId(parentLabelId());
    sinkRef->accept(event);
    return status;
}

int
MonitoredPersistenceElement::skip(long count)
{
    long start = currentPosition;
    int status = innerRef->skip(count);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_SKIP, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start, count, String());
    return status;
}

int
MonitoredPersistenceElement::length(long *sizeRef)
{
    return innerRef->length(sizeRef);
}

//= Reads ===================================================================

int
MonitoredPersistenceElement::readInt8(int *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readInt8(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start, 1,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt8(int *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readUInt8(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT8, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT8, PERSISTENCE_NOT_APPLICABLE, start, 1,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt16LE(int *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readInt16LE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt16BE(int *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readInt16BE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt16LE(long *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readUInt16LE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT16, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT16, PERSISTENCE_LITTLE_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt16BE(long *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readUInt16BE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT16, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT16, PERSISTENCE_BIG_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt32LE(long *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readInt32LE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt32BE(long *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readInt32BE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt32LE(unsigned long *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readUInt32LE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt32BE(unsigned long *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readUInt32BE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt64LE(long long *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readInt64LE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt64BE(long long *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readInt64BE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*valueRef);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readFloat32LE(float *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readFloat32LE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(*valueRef, 9);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readFloat32BE(float *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readFloat32BE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(*valueRef, 9);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readFloat64LE(double *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readFloat64LE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(*valueRef, 17);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readFloat64BE(double *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readFloat64BE(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(*valueRef, 17);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readBoolean(BOOLEAN *valueRef)
{
    long start = currentPosition;
    int status = innerRef->readBoolean(valueRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String(*valueRef ? "true" : "false");
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start, 1,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readBytes(unsigned char *bufferRef, int offset, int count)
{
    long start = currentPosition;
    int status = innerRef->readBytes(bufferRef, offset, count);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start, count, String());
    return status;
}

int
MonitoredPersistenceElement::readFixedSizeAsciiString(int size, String *textRef)
{
    long start = currentPosition;
    int status = innerRef->readFixedSizeAsciiString(size, textRef);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FIXED_ASCII_STRING, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = *textRef;
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FIXED_ASCII_STRING, PERSISTENCE_NOT_APPLICABLE, start,
           size > 0 ? size : 0, captured);
    return status;
}

int
MonitoredPersistenceElement::readAsciiString(String *textRef)
{
    long start = currentPosition;

    return readText(innerRef->readAsciiString(textRef), PERSISTENCE_ASCII_STRING, start, textRef);
}

int
MonitoredPersistenceElement::readUtf8String(String *textRef)
{
    long start = currentPosition;

    return readText(innerRef->readUtf8String(textRef), PERSISTENCE_UTF8_STRING, start, textRef);
}

int
MonitoredPersistenceElement::readAsciiLine(String *textRef)
{
    long start = currentPosition;

    return readText(innerRef->readAsciiLine(textRef), PERSISTENCE_ASCII_LINE, start, textRef);
}

int
MonitoredPersistenceElement::readUtf8Line(String *textRef)
{
    long start = currentPosition;

    return readText(innerRef->readUtf8Line(textRef), PERSISTENCE_UTF8_LINE, start, textRef);
}

int
MonitoredPersistenceElement::readAsciiToken(const unsigned char *separatorsRef, int separatorsLength, String *textRef)
{
    long start = currentPosition;

    return readText(innerRef->readAsciiToken(separatorsRef, separatorsLength, textRef), PERSISTENCE_ASCII_TOKEN, start,
                    textRef);
}

//= Writes ==================================================================

int
MonitoredPersistenceElement::writeInt8(int value)
{
    long start = currentPosition;
    int status = innerRef->writeInt8(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(value);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start, 1,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeInt16LE(int value)
{
    long start = currentPosition;
    int status = innerRef->writeInt16LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(value);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeInt16BE(int value)
{
    long start = currentPosition;
    int status = innerRef->writeInt16BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(value);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeInt32LE(long value)
{
    long start = currentPosition;
    int status = innerRef->writeInt32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(value);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeInt32BE(long value)
{
    long start = currentPosition;
    int status = innerRef->writeInt32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(value);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeInt64LE(long long value)
{
    long start = currentPosition;
    int status = innerRef->writeInt64LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(value);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeInt64BE(long long value)
{
    long start = currentPosition;
    int status = innerRef->writeInt64BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(value);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeFloat32LE(float value)
{
    long start = currentPosition;
    int status = innerRef->writeFloat32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(value, 9);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeFloat32BE(float value)
{
    long start = currentPosition;
    int status = innerRef->writeFloat32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(value, 9);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeFloat64LE(double value)
{
    long start = currentPosition;
    int status = innerRef->writeFloat64LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(value, 17);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeFloat64BE(double value)
{
    long start = currentPosition;
    int status = innerRef->writeFloat64BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(value, 17);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeBoolean(BOOLEAN value)
{
    long start = currentPosition;
    int status = innerRef->writeBoolean(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String(value ? "true" : "false");
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start, 1,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeBytes(const unsigned char *bufferRef, int offset, int count)
{
    long start = currentPosition;
    int status = innerRef->writeBytes(bufferRef, offset, count);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start, count, String());
    return status;
}

int
MonitoredPersistenceElement::writeAsciiString(const char *textRef)
{
    long start = currentPosition;

    return writeText(innerRef->writeAsciiString(textRef), PERSISTENCE_ASCII_STRING, start, textRef);
}

int
MonitoredPersistenceElement::writeUtf8String(const char *textRef)
{
    long start = currentPosition;

    return writeText(innerRef->writeUtf8String(textRef), PERSISTENCE_UTF8_STRING, start, textRef);
}

int
MonitoredPersistenceElement::writeAsciiLine(const char *textRef)
{
    long start = currentPosition;

    return writeText(innerRef->writeAsciiLine(textRef), PERSISTENCE_ASCII_LINE, start, textRef);
}

int
MonitoredPersistenceElement::writeUtf8Line(const char *textRef)
{
    long start = currentPosition;

    return writeText(innerRef->writeUtf8Line(textRef), PERSISTENCE_UTF8_LINE, start, textRef);
}

int
MonitoredPersistenceElement::flush()
{
    return innerRef->flush();
}

//= Labels ==================================================================

PersistenceLabel *
MonitoredPersistenceElement::startLabel(const char *typeNameRef, const char *nameRef)
{
    /// OWN: handed to `label`, returned to the caller.
    PersistenceLabel *label = new PersistenceLabel(this, nextLabelId++, typeNameRef, nameRef);
    /// OWN: handed to `openLabels`.
    MonitoredPersistenceOpenLabel *open = new MonitoredPersistenceOpenLabel;
    PersistenceEvent event;

    event.setSequence(nextSequence++);
    event.setOperation(PERSISTENCE_OP_LABEL_START);
    event.setOffset(currentPosition);
    event.setLabelId(label->getId());
    event.setParentLabelId(parentLabelId());
    event.setLabelType(label->getTypeName());
    event.setLabelName(label->getName());
    sinkRef->accept(event);
    open->setLabel(label);
    open->setInner(innerRef->startLabel(label->getTypeName(), label->getName()));
    open->setStart(currentPosition);
    open->setBelow(openLabels);
    openLabels = open;
    return label;
}

/// Reports the end of the label on top of the stack, and takes it out
void
MonitoredPersistenceElement::reportLabelEnd(MonitoredPersistenceOpenLabel *openRef, const char *errorRef)
{
    PersistenceEvent event;

    openLabels = openRef->getBelow();
    event.setSequence(nextSequence++);
    event.setOperation(PERSISTENCE_OP_LABEL_END);
    event.setOffset(openRef->getStart());
    event.setLength(currentPosition - openRef->getStart());
    event.setLabelId(openRef->getLabel()->getId());
    event.setParentLabelId(parentLabelId());
    event.setLabelType(openRef->getLabel()->getTypeName());
    event.setLabelName(openRef->getLabel()->getName());
    event.setValuePresent(openRef->getLabel()->getText().length() > 0);
    event.setValue(openRef->getLabel()->getText());
    if ( errorRef != NULL ) {
        event.setErrorPresent(TRUE);
        event.setError(errorRef);
    }
    sinkRef->accept(event);
}

void
MonitoredPersistenceElement::endLabel(PersistenceLabel *labelRef)
{
    /// BORROW: `openLabels`, result of `MonitoredPersistenceOpenLabel::getBelow`; valid in this
    /// function; never deleted here.
    MonitoredPersistenceOpenLabel *openRef;
    /// OWN: entry taken out of the stack `openLabels`; deleted in this loop with its label.
    MonitoredPersistenceOpenLabel *top;

    for ( openRef = openLabels; openRef != NULL && openRef->getLabel() != labelRef; openRef = openRef->getBelow() ) {
    }
    if ( openRef == NULL ) {
        return;
    }
    do {
        top = openLabels;
        reportLabelEnd(top, top == openRef ? (const char *)NULL : IMPLICITLY_CLOSED);
        if ( top == openRef ) {
            innerRef->endLabel(top->getInner());
        }
        delete top->getLabel();
        delete top;
    } while ( top != openRef );
}

int
MonitoredPersistenceElement::close()
{
    long start = currentPosition;
    int status;

    while ( openLabels != NULL ) {
        /// OWN: entry taken out of the stack `openLabels`; deleted in this loop with its label.
        MonitoredPersistenceOpenLabel *top = openLabels;
        reportLabelEnd(top, IMPLICITLY_CLOSED);
        innerRef->endLabel(top->getInner());
        delete top->getLabel();
        delete top;
    }
    status = innerRef->close();
    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_CLOSE, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start, 0, String());
    return status;
}
