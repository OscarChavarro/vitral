#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"

const char *MonitoredPersistenceElement::IMPLICITLY_CLOSED = "implicitly closed";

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

MonitoredPersistenceElement::MonitoredPersistenceElement(PersistenceElement *inner, PersistenceEventSink *sink):
    inner(inner), sink(sink), openLabels(NULL), currentPosition(0), nextSequence(0), nextLabelId(0),
    valueCapture(FALSE), positionQueryCapture(FALSE)
{
    long offset = 0;

    if ( inner->isSeekable() && inner->position(&offset) == PERSISTENCE_OK ) {
        currentPosition = offset;
    }
}

MonitoredPersistenceElement::~MonitoredPersistenceElement()
{
    while ( openLabels != NULL ) {
        MonitoredPersistenceOpenLabel *top = openLabels;
        openLabels = top->getBelow();
        delete top->getLabel();
        delete top;
    }
}

PersistenceElement *
MonitoredPersistenceElement::getInner()
{
    return inner;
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

    return inner->position(&offset) == PERSISTENCE_OK ? offset : estimate;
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
    sink->accept(event);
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
    sink->accept(event);
    return status;
}

int
MonitoredPersistenceElement::readText(int status, PersistenceDataType dataType, long start, String *text)
{
    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, dataType, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = *text;
    }
    report(PERSISTENCE_OP_READ, dataType, PERSISTENCE_NOT_APPLICABLE, start, innerPosition(start) - start,
           captured);
    return status;
}

int
MonitoredPersistenceElement::writeText(int status, PersistenceDataType dataType, long start, const char *text)
{
    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, dataType, PERSISTENCE_NOT_APPLICABLE, start);
    }
    const char *written = text == NULL ? "" : text;
    report(PERSISTENCE_OP_WRITE, dataType, PERSISTENCE_NOT_APPLICABLE, start, (long)strlen(written) + 1,
           String(written));
    return status;
}

//= Position ================================================================

BOOLEAN
MonitoredPersistenceElement::isSeekable()
{
    return inner->isSeekable();
}

int
MonitoredPersistenceElement::position(long *offset)
{
    PersistenceEvent event;

    if ( offset == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( positionQueryCapture ) {
        event.setSequence(nextSequence++);
        event.setOperation(PERSISTENCE_OP_SEEK);
        event.setOffset(currentPosition);
        event.setTargetOffset(currentPosition);
        event.setParentLabelId(parentLabelId());
        sink->accept(event);
    }
    *offset = currentPosition;
    return PERSISTENCE_OK;
}

int
MonitoredPersistenceElement::seek(long offset)
{
    long start = currentPosition;
    int status = inner->seek(offset);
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
    sink->accept(event);
    return status;
}

int
MonitoredPersistenceElement::skip(long count)
{
    long start = currentPosition;
    int status = inner->skip(count);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_SKIP, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start, count, String());
    return status;
}

int
MonitoredPersistenceElement::length(long *size)
{
    return inner->length(size);
}

//= Reads ===================================================================

int
MonitoredPersistenceElement::readInt8(int *value)
{
    long start = currentPosition;
    int status = inner->readInt8(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start, 1,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt8(int *value)
{
    long start = currentPosition;
    int status = inner->readUInt8(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT8, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT8, PERSISTENCE_NOT_APPLICABLE, start, 1,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt16LE(int *value)
{
    long start = currentPosition;
    int status = inner->readInt16LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt16BE(int *value)
{
    long start = currentPosition;
    int status = inner->readInt16BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt16LE(long *value)
{
    long start = currentPosition;
    int status = inner->readUInt16LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT16, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT16, PERSISTENCE_LITTLE_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt16BE(long *value)
{
    long start = currentPosition;
    int status = inner->readUInt16BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT16, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT16, PERSISTENCE_BIG_ENDIAN, start, 2,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt32LE(long *value)
{
    long start = currentPosition;
    int status = inner->readInt32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt32BE(long *value)
{
    long start = currentPosition;
    int status = inner->readInt32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt32LE(unsigned long *value)
{
    long start = currentPosition;
    int status = inner->readUInt32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readUInt32BE(unsigned long *value)
{
    long start = currentPosition;
    int status = inner->readUInt32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt64LE(long long *value)
{
    long start = currentPosition;
    int status = inner->readInt64LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readInt64BE(long long *value)
{
    long start = currentPosition;
    int status = inner->readInt64BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String::valueOf(*value);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readFloat32LE(float *value)
{
    long start = currentPosition;
    int status = inner->readFloat32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(*value, 9);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readFloat32BE(float *value)
{
    long start = currentPosition;
    int status = inner->readFloat32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(*value, 9);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readFloat64LE(double *value)
{
    long start = currentPosition;
    int status = inner->readFloat64LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(*value, 17);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readFloat64BE(double *value)
{
    long start = currentPosition;
    int status = inner->readFloat64BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = numberText(*value, 17);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readBoolean(BOOLEAN *value)
{
    long start = currentPosition;
    int status = inner->readBoolean(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = String(*value ? "true" : "false");
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start, 1,
           captured);
    return status;
}

int
MonitoredPersistenceElement::readBytes(unsigned char *buffer, int offset, int count)
{
    long start = currentPosition;
    int status = inner->readBytes(buffer, offset, count);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start, count, String());
    return status;
}

int
MonitoredPersistenceElement::readFixedSizeAsciiString(int size, String *text)
{
    long start = currentPosition;
    int status = inner->readFixedSizeAsciiString(size, text);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FIXED_ASCII_STRING, PERSISTENCE_NOT_APPLICABLE, start);
    }
    String captured;
    if ( valueCapture ) {
        captured = *text;
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FIXED_ASCII_STRING, PERSISTENCE_NOT_APPLICABLE, start,
           size > 0 ? size : 0, captured);
    return status;
}

int
MonitoredPersistenceElement::readAsciiString(String *text)
{
    long start = currentPosition;

    return readText(inner->readAsciiString(text), PERSISTENCE_ASCII_STRING, start, text);
}

int
MonitoredPersistenceElement::readUtf8String(String *text)
{
    long start = currentPosition;

    return readText(inner->readUtf8String(text), PERSISTENCE_UTF8_STRING, start, text);
}

int
MonitoredPersistenceElement::readAsciiLine(String *text)
{
    long start = currentPosition;

    return readText(inner->readAsciiLine(text), PERSISTENCE_ASCII_LINE, start, text);
}

int
MonitoredPersistenceElement::readUtf8Line(String *text)
{
    long start = currentPosition;

    return readText(inner->readUtf8Line(text), PERSISTENCE_UTF8_LINE, start, text);
}

int
MonitoredPersistenceElement::readAsciiToken(const unsigned char *separators, int separatorsLength, String *text)
{
    long start = currentPosition;

    return readText(inner->readAsciiToken(separators, separatorsLength, text), PERSISTENCE_ASCII_TOKEN, start,
                    text);
}

//= Writes ==================================================================

int
MonitoredPersistenceElement::writeInt8(int value)
{
    long start = currentPosition;
    int status = inner->writeInt8(value);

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
    int status = inner->writeInt16LE(value);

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
    int status = inner->writeInt16BE(value);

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
    int status = inner->writeInt32LE(value);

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
    int status = inner->writeInt32BE(value);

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
    int status = inner->writeInt64LE(value);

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
    int status = inner->writeInt64BE(value);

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
    int status = inner->writeFloat32LE(value);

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
    int status = inner->writeFloat32BE(value);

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
    int status = inner->writeFloat64LE(value);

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
    int status = inner->writeFloat64BE(value);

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
    int status = inner->writeBoolean(value);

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
MonitoredPersistenceElement::writeBytes(const unsigned char *buffer, int offset, int count)
{
    long start = currentPosition;
    int status = inner->writeBytes(buffer, offset, count);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start, count, String());
    return status;
}

int
MonitoredPersistenceElement::writeAsciiString(const char *text)
{
    long start = currentPosition;

    return writeText(inner->writeAsciiString(text), PERSISTENCE_ASCII_STRING, start, text);
}

int
MonitoredPersistenceElement::writeUtf8String(const char *text)
{
    long start = currentPosition;

    return writeText(inner->writeUtf8String(text), PERSISTENCE_UTF8_STRING, start, text);
}

int
MonitoredPersistenceElement::writeAsciiLine(const char *text)
{
    long start = currentPosition;

    return writeText(inner->writeAsciiLine(text), PERSISTENCE_ASCII_LINE, start, text);
}

int
MonitoredPersistenceElement::writeUtf8Line(const char *text)
{
    long start = currentPosition;

    return writeText(inner->writeUtf8Line(text), PERSISTENCE_UTF8_LINE, start, text);
}

int
MonitoredPersistenceElement::flush()
{
    return inner->flush();
}

//= Labels ==================================================================

PersistenceLabel *
MonitoredPersistenceElement::startLabel(const char *typeName, const char *name)
{
    PersistenceLabel *label = new PersistenceLabel(this, nextLabelId++, typeName, name);
    MonitoredPersistenceOpenLabel *open = new MonitoredPersistenceOpenLabel;
    PersistenceEvent event;

    event.setSequence(nextSequence++);
    event.setOperation(PERSISTENCE_OP_LABEL_START);
    event.setOffset(currentPosition);
    event.setLabelId(label->getId());
    event.setParentLabelId(parentLabelId());
    event.setLabelType(label->getTypeName());
    event.setLabelName(label->getName());
    sink->accept(event);
    open->setLabel(label);
    open->setInner(inner->startLabel(label->getTypeName(), label->getName()));
    open->setStart(currentPosition);
    open->setBelow(openLabels);
    openLabels = open;
    return label;
}

/// Reports the end of the label on top of the stack, and takes it out
void
MonitoredPersistenceElement::reportLabelEnd(MonitoredPersistenceOpenLabel *open, const char *error)
{
    PersistenceEvent event;

    openLabels = open->getBelow();
    event.setSequence(nextSequence++);
    event.setOperation(PERSISTENCE_OP_LABEL_END);
    event.setOffset(open->getStart());
    event.setLength(currentPosition - open->getStart());
    event.setLabelId(open->getLabel()->getId());
    event.setParentLabelId(parentLabelId());
    event.setLabelType(open->getLabel()->getTypeName());
    event.setLabelName(open->getLabel()->getName());
    event.setValuePresent(open->getLabel()->getText().length() > 0);
    event.setValue(open->getLabel()->getText());
    if ( error != NULL ) {
        event.setErrorPresent(TRUE);
        event.setError(error);
    }
    sink->accept(event);
}

void
MonitoredPersistenceElement::endLabel(PersistenceLabel *label)
{
    MonitoredPersistenceOpenLabel *open;
    MonitoredPersistenceOpenLabel *top;

    for ( open = openLabels; open != NULL && open->getLabel() != label; open = open->getBelow() ) {
    }
    if ( open == NULL ) {
        return;
    }
    do {
        top = openLabels;
        reportLabelEnd(top, top == open ? (const char *)NULL : IMPLICITLY_CLOSED);
        if ( top == open ) {
            inner->endLabel(top->getInner());
        }
        delete top->getLabel();
        delete top;
    } while ( top != open );
}

int
MonitoredPersistenceElement::close()
{
    long start = currentPosition;
    int status;

    while ( openLabels != NULL ) {
        MonitoredPersistenceOpenLabel *top = openLabels;
        reportLabelEnd(top, IMPLICITLY_CLOSED);
        inner->endLabel(top->getInner());
        delete top->getLabel();
        delete top;
    }
    status = inner->close();
    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_CLOSE, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start, 0, String());
    return status;
}
