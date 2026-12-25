#ifndef __PERSISTENCE_EVENT__
#define __PERSISTENCE_EVENT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/// Turbo C++ port of `vsdk.toolkit.io.PersistenceOperation`: what an event reports
enum PersistenceOperation {
    PERSISTENCE_OP_READ = 0,
    PERSISTENCE_OP_WRITE,
    /// A move; a reported position query is a seek to the current position
    PERSISTENCE_OP_SEEK,
    /// Bytes jumped over without interpreting them
    PERSISTENCE_OP_SKIP,
    PERSISTENCE_OP_LABEL_START,
    PERSISTENCE_OP_LABEL_END,
    PERSISTENCE_OP_CLOSE,
    /// An operation that failed; its status is still returned
    PERSISTENCE_OP_ERROR
};

/// Turbo C++ port of `vsdk.toolkit.io.PersistenceDataType`
enum PersistenceDataType {
    PERSISTENCE_INT8 = 0,
    PERSISTENCE_UINT8,
    PERSISTENCE_INT16,
    PERSISTENCE_UINT16,
    PERSISTENCE_INT32,
    PERSISTENCE_UINT32,
    PERSISTENCE_INT64,
    PERSISTENCE_FLOAT32,
    PERSISTENCE_FLOAT64,
    PERSISTENCE_BOOLEAN,
    PERSISTENCE_BYTES,
    PERSISTENCE_FIXED_ASCII_STRING,
    PERSISTENCE_ASCII_STRING,
    PERSISTENCE_UTF8_STRING,
    PERSISTENCE_ASCII_LINE,
    PERSISTENCE_UTF8_LINE,
    PERSISTENCE_ASCII_TOKEN,
    /// Events that read or write no data, such as seeks
    PERSISTENCE_NONE
};

/// Turbo C++ port of `vsdk.toolkit.io.PersistenceByteOrder`
enum PersistenceByteOrder {
    PERSISTENCE_LITTLE_ENDIAN = 0,
    PERSISTENCE_BIG_ENDIAN,
    /// Single bytes, texts and events without data
    PERSISTENCE_NOT_APPLICABLE
};

/**
Turbo C++ port of `vsdk.toolkit.io.PersistenceEvent` (a Java record): one
operation of a `MonitoredPersistenceElement`. `toJson` gives the event as
one line of the NDJSON format shared by every Vitral port
(`doc/persistenceEventFormat.md`). Turbo C++ events never give a call site.
*/
class PersistenceEvent {
  public:
    /// The longest text kept in `value`
    enum { MAXIMUM_VALUE_LENGTH = 64 };

  private:
    /// 0, 1, 2... per monitor
    long sequence;
    PersistenceOperation operation;
    PersistenceDataType dataType;
    PersistenceByteOrder byteOrder;
    /// The first byte touched; for seeks, the position before them
    long offset;
    /// The bytes touched; 0 for seeks and label starts
    long length;
    /// For seeks, the new position; -1 otherwise
    long targetOffset;
    /// Whether `value` holds the decoded value (values are captured) or the text of a label
    BOOLEAN valuePresent;
    /// The decoded value as text, empty for bytes; for label ends, the text of the label (`PersistenceLabel::setText`)
    String value;
    /// For label starts and ends, the label; -1 otherwise
    int labelId;
    /// The innermost label open around the event, or -1
    int parentLabelId;
    /// For label starts and ends, the type and the name of the label
    String labelType;
    String labelName;
    /// Whether `error` holds a message (errors, implicitly closed labels)
    BOOLEAN errorPresent;
    String error;

  public:
    PersistenceEvent();

    /// The event as a JSON object in one line, without its line end
    String toJson() const;

    /// BORROW (return): string constant; never deleted by the caller.
    static const char *operationName(PersistenceOperation operation);
    /// BORROW (return): string constant; never deleted by the caller.
    static const char *dataTypeName(PersistenceDataType dataType);
    /// BORROW (return): string constant; never deleted by the caller.
    static const char *byteOrderName(PersistenceByteOrder byteOrder);

    long getSequence() const { return sequence; }
    void setSequence(long value) { sequence = value; }
    PersistenceOperation getOperation() const { return operation; }
    void setOperation(PersistenceOperation value) { operation = value; }
    PersistenceDataType getDataType() const { return dataType; }
    void setDataType(PersistenceDataType value) { dataType = value; }
    PersistenceByteOrder getByteOrder() const { return byteOrder; }
    void setByteOrder(PersistenceByteOrder value) { byteOrder = value; }
    long getOffset() const { return offset; }
    void setOffset(long value) { offset = value; }
    long getLength() const { return length; }
    void setLength(long value) { length = value; }
    long getTargetOffset() const { return targetOffset; }
    void setTargetOffset(long value) { targetOffset = value; }
    const String &getValue() const { return value; }
    void setValue(const String &value) { this->value = value; }
    int getLabelId() const { return labelId; }
    void setLabelId(int value) { labelId = value; }
    int getParentLabelId() const { return parentLabelId; }
    void setParentLabelId(int value) { parentLabelId = value; }
    const String &getLabelType() const { return labelType; }
    void setLabelType(const String &value) { labelType = value; }
    const String &getLabelName() const { return labelName; }
    void setLabelName(const String &value) { labelName = value; }
    const String &getError() const { return error; }
    void setError(const String &value) { error = value; }
    BOOLEAN hasValue() const { return valuePresent; }
    void setValuePresent(BOOLEAN value) { valuePresent = value; }
    BOOLEAN hasError() const { return errorPresent; }
    void setErrorPresent(BOOLEAN value) { errorPresent = value; }
};

#endif
