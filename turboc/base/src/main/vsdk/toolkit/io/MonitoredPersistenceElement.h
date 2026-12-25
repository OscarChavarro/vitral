#ifndef __MONITORED_PERSISTENCE_ELEM__
#define __MONITORED_PERSISTENCE_ELEM__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceEventSink.h"

/// A label open in a `MonitoredPersistenceElement`, in a stack linked downwards
struct MonitoredPersistenceOpenLabel {
private:
    PersistenceLabel *label;
    PersistenceLabel *inner;
    long start;
    MonitoredPersistenceOpenLabel *below;

public:
    PersistenceLabel *getLabel() const { return label; }
    void setLabel(PersistenceLabel *value) { label = value; }
    PersistenceLabel *getInner() const { return inner; }
    void setInner(PersistenceLabel *value) { inner = value; }
    long getStart() const { return start; }
    void setStart(long value) { start = value; }
    MonitoredPersistenceOpenLabel *getBelow() const { return below; }
    void setBelow(MonitoredPersistenceOpenLabel *value) { below = value; }
};

/**
Turbo C++ port of `vsdk.toolkit.io.MonitoredPersistenceElement`.

A `PersistenceElement` that wraps another one and reports each of its
operations as a `PersistenceEvent` to a `PersistenceEventSink`: which data
type was read or written, at which offset, with which byte order and value,
which bytes were skipped, and which labels were open.

Every operation is delegated to the wrapped element, and its status is
returned unchanged; an operation that fails is reported as an error event.
The monitor keeps its own count of the position; it only asks the wrapped
element for it after the reads and writes of texts, whose length depends on
the data.

Labels are numbered by the monitor and forwarded to the wrapped element, so
monitors can be stacked. Ending a label ends the labels started after it,
each with a label end event whose error is "implicitly closed"; closing the
element does the same with the labels still open. The labels given by
`startLabel` are owned by the monitor and deleted when they end.

Neither the wrapped element nor the sink are owned. Events never give a call
site, and values are not captured by default: their texts take memory that DOS does not have.
*/
class MonitoredPersistenceElement : public PersistenceElement {
  private:
    PersistenceElement *inner;
    PersistenceEventSink *sink;
    MonitoredPersistenceOpenLabel *openLabels;
    long currentPosition;
    long nextSequence;
    int nextLabelId;
    BOOLEAN valueCapture;
    BOOLEAN positionQueryCapture;

    int parentLabelId() const;
    long innerPosition(long estimate);
    void report(PersistenceOperation operation, PersistenceDataType dataType, PersistenceByteOrder byteOrder,
                long start, long width, const String &value);
    int reportFailure(int status, PersistenceDataType dataType, PersistenceByteOrder byteOrder, long start);
    void reportLabelEnd(MonitoredPersistenceOpenLabel *open, const char *error);
    int readText(int status, PersistenceDataType dataType, long start, String *text);
    int writeText(int status, PersistenceDataType dataType, long start, const char *text);

  public:
    /// The error of the label end of a label closed by another one
    static const char *IMPLICITLY_CLOSED;

    /**
    @param inner the element whose operations are reported; the count of
    positions starts at its position when it is seekable, and at 0 otherwise
    */
    MonitoredPersistenceElement(PersistenceElement *inner, PersistenceEventSink *sink);
    virtual ~MonitoredPersistenceElement();

    PersistenceElement *getInner();
    /// Whether events give the values read and written. Off by default
    void setValueCapture(BOOLEAN valueCapture);
    /// Whether `position` is reported, as a seek to the current position. Off by default
    void setPositionQueryCapture(BOOLEAN positionQueryCapture);

    virtual BOOLEAN isSeekable();
    virtual int position(long *offset);
    virtual int seek(long offset);
    virtual int skip(long count);
    virtual int length(long *size);
    virtual int readInt8(int *value);
    virtual int readUInt8(int *value);
    virtual int readInt16LE(int *value);
    virtual int readInt16BE(int *value);
    virtual int readUInt16LE(long *value);
    virtual int readUInt16BE(long *value);
    virtual int readInt32LE(long *value);
    virtual int readInt32BE(long *value);
    virtual int readUInt32LE(unsigned long *value);
    virtual int readUInt32BE(unsigned long *value);
    virtual int readInt64LE(long long *value);
    virtual int readInt64BE(long long *value);
    virtual int readFloat32LE(float *value);
    virtual int readFloat32BE(float *value);
    virtual int readFloat64LE(double *value);
    virtual int readFloat64BE(double *value);
    virtual int readBoolean(BOOLEAN *value);
    virtual int readBytes(unsigned char *buffer, int offset, int count);
    virtual int readFixedSizeAsciiString(int size, String *text);
    virtual int readAsciiString(String *text);
    virtual int readUtf8String(String *text);
    virtual int readAsciiLine(String *text);
    virtual int readUtf8Line(String *text);
    virtual int readAsciiToken(const unsigned char *separators, int separatorsLength, String *text);

    virtual int writeInt8(int value);
    virtual int writeInt16LE(int value);
    virtual int writeInt16BE(int value);
    virtual int writeInt32LE(long value);
    virtual int writeInt32BE(long value);
    virtual int writeInt64LE(long long value);
    virtual int writeInt64BE(long long value);
    virtual int writeFloat32LE(float value);
    virtual int writeFloat32BE(float value);
    virtual int writeFloat64LE(double value);
    virtual int writeFloat64BE(double value);
    virtual int writeBoolean(BOOLEAN value);
    virtual int writeBytes(const unsigned char *buffer, int offset, int count);
    virtual int writeAsciiString(const char *text);
    virtual int writeUtf8String(const char *text);
    virtual int writeAsciiLine(const char *text);
    virtual int writeUtf8Line(const char *text);
    virtual int flush();

    virtual PersistenceLabel *startLabel(const char *typeName, const char *name);
    /**
    Ends the label and the ones started after it, and deletes them. Labels
    that are not open in this element, such as `&PersistenceLabel::NONE`,
    are ignored. The label end event gives the range of the whole label.
    */
    virtual void endLabel(PersistenceLabel *label);
    virtual int close();
};

#endif
