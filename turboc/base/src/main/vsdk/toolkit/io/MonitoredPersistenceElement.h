#ifndef __MONITORED_PERSISTENCE_ELEM__
#define __MONITORED_PERSISTENCE_ELEM__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceEventSink.h"

/// A label open in a `MonitoredPersistenceElement`, in a stack linked downwards
struct MonitoredPersistenceOpenLabel {
private:
    /// OWN: deleted by the `MonitoredPersistenceElement` when the label ends, together with this
    /// entry.
    PersistenceLabel *label;
    /// BORROW: label owned by the wrapped element; valid until its `endLabel`; never deleted here.
    PersistenceLabel *innerRef;
    long start;
    /// ARENA: entry of the stack `openLabels` of the same `MonitoredPersistenceElement`; deleted
    /// when its label ends.
    MonitoredPersistenceOpenLabel *belowRef;

public:
    /// BORROW (return): label of this entry; valid until it ends; deleted only by the
    /// `MonitoredPersistenceElement`.
    PersistenceLabel *getLabel() const { return label; }
    /// OWN: `value`: ownership passes to this entry; deleted by the `MonitoredPersistenceElement`
    /// when the label ends.
    void setLabel(PersistenceLabel *value) { label = value; }
    /// BORROW (return): label owned by the wrapped element; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *getInner() const { return innerRef; }
    /// BORROW: `valueRef`: label owned by the wrapped element; valid until its `endLabel`; never
    /// deleted here.
    void setInner(PersistenceLabel *valueRef) { innerRef = valueRef; }
    long getStart() const { return start; }
    void setStart(long value) { start = value; }
    /// ARENA (return): entry of the stack `openLabels` of the same `MonitoredPersistenceElement`,
    /// or null.
    MonitoredPersistenceOpenLabel *getBelow() const { return belowRef; }
    /// ARENA: `valueRef`: entry of the stack `openLabels` of the same
    /// `MonitoredPersistenceElement`, or null.
    void setBelow(MonitoredPersistenceOpenLabel *valueRef) { belowRef = valueRef; }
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
    /// BORROW: wrapped element of the caller; must outlive this monitor, which closes it but never
    /// deletes it.
    PersistenceElement *innerRef;
    /// BORROW: sink of the caller; must outlive this monitor; never deleted here.
    PersistenceEventSink *sinkRef;
    /// OWN: top of the stack of open labels; its entries and their labels deleted in `endLabel`,
    /// `close` or the destructor.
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
    /// BORROW: `openRef`, `errorRef`: valid during the call; never deleted here.
    void reportLabelEnd(MonitoredPersistenceOpenLabel *openRef, const char *errorRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int readText(int status, PersistenceDataType dataType, long start, String *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int writeText(int status, PersistenceDataType dataType, long start, const char *textRef);

  public:
    /// The error of the label end of a label closed by another one
    /// BORROW: string constant; never deleted.
    static const char *const IMPLICITLY_CLOSED;

    /**
    @param innerRef the element whose operations are reported; the count of
    positions starts at its position when it is seekable, and at 0 otherwise
    */
    /// BORROW: `innerRef`: element of the caller; must outlive this monitor, which closes it but
    /// never deletes it.
    /// BORROW: `sinkRef`: sink of the caller; must outlive this monitor; never deleted here.
    MonitoredPersistenceElement(PersistenceElement *innerRef, PersistenceEventSink *sinkRef);
    virtual ~MonitoredPersistenceElement();

    /// BORROW (return): the wrapped element, of the caller of the constructor; never deleted here.
    PersistenceElement *getInner();
    /// Whether events give the values read and written. Off by default
    void setValueCapture(BOOLEAN valueCapture);
    /// Whether `position` is reported, as a seek to the current position. Off by default
    void setPositionQueryCapture(BOOLEAN positionQueryCapture);

    virtual BOOLEAN isSeekable();
    /// BORROW: `offsetRef`: valid during the call; never deleted here.
    virtual int position(long *offsetRef);
    virtual int seek(long offset);
    virtual int skip(long count);
    /// BORROW: `sizeRef`: valid during the call; never deleted here.
    virtual int length(long *sizeRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt8(int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt8(int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt16LE(int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt16BE(int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt16LE(long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt16BE(long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt32LE(long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt32BE(long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt32LE(unsigned long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt32BE(unsigned long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt64LE(long long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt64BE(long long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readFloat32LE(float *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readFloat32BE(float *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readFloat64LE(double *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readFloat64BE(double *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readBoolean(BOOLEAN *valueRef);
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual int readBytes(unsigned char *bufferRef, int offset, int count);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readFixedSizeAsciiString(int size, String *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readAsciiString(String *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readUtf8String(String *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readAsciiLine(String *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readUtf8Line(String *textRef);
    /// BORROW: `separatorsRef`, `textRef`: valid during the call; never deleted here.
    virtual int readAsciiToken(const unsigned char *separatorsRef, int separatorsLength, String *textRef);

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
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual int writeBytes(const unsigned char *bufferRef, int offset, int count);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int writeAsciiString(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int writeUtf8String(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int writeAsciiLine(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int writeUtf8Line(const char *textRef);
    virtual int flush();

    /// BORROW: `typeNameRef`, `nameRef`: valid during the call; never deleted here.
    /// BORROW (return): label owned by this element, or the shared `NONE`; valid until `endLabel`;
    /// never deleted by the caller.
    virtual PersistenceLabel *startLabel(const char *typeNameRef, const char *nameRef);
    /**
    Ends the label and the ones started after it, and deletes them. Labels
    that are not open in this element, such as `&PersistenceLabel::NONE`,
    are ignored. The label end event gives the range of the whole label.
    */
    /// BORROW: `labelRef`: valid during the call; never deleted here.
    virtual void endLabel(PersistenceLabel *labelRef);
    virtual int close();
private:
    // Not copyable: declared and not defined
    MonitoredPersistenceElement(const MonitoredPersistenceElement&);
    MonitoredPersistenceElement& operator=(const MonitoredPersistenceElement&);
};

#endif
