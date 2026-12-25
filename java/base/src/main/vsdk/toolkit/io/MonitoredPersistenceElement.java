package vsdk.toolkit.io;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayDeque;
import java.util.Deque;

/**
A `PersistenceElement` that wraps another one and reports each of its
operations as a `PersistenceEvent` to a `PersistenceEventSink`: which data
type was read or written, at which offset, with which byte order and value,
which bytes were skipped, and which labels were open.

Every operation is delegated to the wrapped element. The monitor keeps its
own count of the position, so it does not ask the wrapped element for it
after every read; it only asks after the reads and writes of texts, whose
length depends on the data.

Labels are numbered by the monitor and forwarded to the wrapped element, so
monitors can be stacked. Ending a label ends the labels started after it,
each with a `LABEL_END` event whose error is "implicitly closed"; closing
the element does the same with the labels still open.

Skips, and seeks to a position after the current one, jump over bytes
without interpreting them: their events give the range jumped over, which
an overlay shows as unprocessed.
*/
public class MonitoredPersistenceElement implements PersistenceElement
{
    /** The error of the `LABEL_END` of a label closed by another one. */
    public static final String IMPLICITLY_CLOSED = "implicitly closed";

    @FunctionalInterface
    private interface Operation<T>
    {
        T run() throws IOException;
    }

    @FunctionalInterface
    private interface Action
    {
        void run() throws IOException;
    }

    /// OWN: `label`: made when the label starts; released when it ends, together with this entry.
    /// BORROW: `inner`: label owned by the wrapped element; valid until its `endLabel`.
    private record OpenLabel(PersistenceLabel label, PersistenceLabel inner,
        long start)
    {
    }

    private static final StackWalker WALKER =
        StackWalker.getInstance(StackWalker.Option.RETAIN_CLASS_REFERENCE);

    /// BORROW: wrapped element of the caller; must outlive this monitor, which closes it.
    private final PersistenceElement innerRef;
    /// BORROW: sink of the caller; must outlive this monitor.
    private final PersistenceEventSink sinkRef;
    /// OWN: top of the stack of open labels; its entries and their labels released in `endLabel`,
    /// in `close`, or with this object.
    private final Deque<OpenLabel> openLabels = new ArrayDeque<>();
    private long currentPosition;
    private long nextSequence;
    private int nextLabelId;
    private boolean valueCapture = true;
    private boolean callSiteCapture;
    private boolean positionQueryCapture;

    /**
    @param innerRef the element whose operations are reported; the count of
    positions starts at its position when it is seekable, and at 0 otherwise
    */
    /// BORROW: `innerRef`: element of the caller; must outlive this monitor, which closes it.
    /// BORROW: `sinkRef`: sink of the caller; must outlive this monitor.
    public MonitoredPersistenceElement(PersistenceElement innerRef,
        PersistenceEventSink sinkRef) throws IOException
    {
        this.innerRef = innerRef;
        this.sinkRef = sinkRef;
        currentPosition = innerRef.isSeekable() ? innerRef.position() : 0;
    }

    /// BORROW (return): the wrapped element, of the caller of the constructor.
    public PersistenceElement getInner()
    {
        return innerRef;
    }

    /** Whether events give the values read and written. On by default. */
    public void setValueCapture(boolean valueCapture)
    {
        this.valueCapture = valueCapture;
    }

    /**
    Whether events give the code that asked for each operation. Off by
    default: it walks the stack for each event.
    */
    public void setCallSiteCapture(boolean callSiteCapture)
    {
        this.callSiteCapture = callSiteCapture;
    }

    /**
    Whether `position()` is reported, as a `SEEK` to the current position.
    Off by default, because readers ask for the position often.
    */
    public void setPositionQueryCapture(boolean positionQueryCapture)
    {
        this.positionQueryCapture = positionQueryCapture;
    }

    //= Reporting ============================================================

    private static boolean isPersistenceChannel(Class<?> type)
    {
        if ( type == PersistenceLabel.class ) {
            return true;
        }
        if ( !PersistenceElement.class.isAssignableFrom(type) ) {
            return false;
        }
        // Legacy persistence classes extend FilePersistenceElement: they are
        // the callers, not the channel
        return type == FilePersistenceElement.class ||
            !FilePersistenceElement.class.isAssignableFrom(type);
    }

    private PersistenceCallSite callSite()
    {
        if ( !callSiteCapture ) {
            return null;
        }
        return WALKER.walk(frames -> frames
            .filter(f -> !isPersistenceChannel(f.getDeclaringClass()))
            .findFirst()
            .map(f -> new PersistenceCallSite(f.getClassName(),
                f.getMethodName(), f.getFileName(), f.getLineNumber()))
            .orElse(null));
    }

    private int parentLabelId()
    {
        OpenLabel top = openLabels.peek();
        return top == null ? -1 : top.label().getId();
    }

    private String text(Object value)
    {
        if ( !valueCapture ) {
            return null;
        }
        String text = String.valueOf(value);
        return text.length() > PersistenceEvent.MAXIMUM_VALUE_LENGTH ?
            text.substring(0, PersistenceEvent.MAXIMUM_VALUE_LENGTH) : text;
    }

    private void report(PersistenceOperation operation,
        PersistenceDataType dataType, PersistenceByteOrder byteOrder,
        long offset, long length, long targetOffset, String value,
        PersistenceCallSite site, String error)
    {
        sinkRef.accept(new PersistenceEvent(nextSequence++, operation, dataType,
            byteOrder, offset, length, targetOffset, value, -1,
            parentLabelId(), null, null, site, error));
    }

    private long innerPosition(long estimate)
    {
        try {
            return innerRef.position();
        }
        catch ( IOException e ) {
            return estimate;
        }
    }

    private void reportFailure(PersistenceDataType dataType,
        PersistenceByteOrder byteOrder, long start, PersistenceCallSite site,
        Exception error)
    {
        currentPosition = innerPosition(start);
        report(PersistenceOperation.ERROR, dataType, byteOrder, start,
            Math.max(0, currentPosition - start), -1, null, site,
            String.valueOf(error.getMessage()));
    }

    /**
    @param width the bytes of the data, or -1 when they depend on the data
    and the wrapped element gives the new position
    */
    private <T> T monitor(PersistenceOperation operation,
        PersistenceDataType dataType, PersistenceByteOrder byteOrder,
        long width, Operation<T> call) throws IOException
    {
        long start = currentPosition;
        PersistenceCallSite site = callSite();
        T value;

        try {
            value = call.run();
        }
        catch ( IOException | RuntimeException e ) {
            reportFailure(dataType, byteOrder, start, site, e);
            throw e;
        }
        currentPosition = width >= 0 ? start + width : innerPosition(start);
        report(operation, dataType, byteOrder, start, currentPosition - start,
            -1, dataType == PersistenceDataType.BYTES ? text("") : text(value),
            site, null);
        return value;
    }

    private <T> T read(PersistenceDataType dataType,
        PersistenceByteOrder byteOrder, long width, Operation<T> call)
        throws IOException
    {
        return monitor(PersistenceOperation.READ, dataType, byteOrder, width,
            call);
    }

    private void write(PersistenceDataType dataType,
        PersistenceByteOrder byteOrder, long width, Object value, Action call)
        throws IOException
    {
        monitor(PersistenceOperation.WRITE, dataType, byteOrder, width, () -> {
            call.run();
            return value;
        });
    }

    private static final PersistenceByteOrder LE =
        PersistenceByteOrder.LITTLE_ENDIAN;
    private static final PersistenceByteOrder BE =
        PersistenceByteOrder.BIG_ENDIAN;
    private static final PersistenceByteOrder NA =
        PersistenceByteOrder.NOT_APPLICABLE;

    //= Position =============================================================

    @Override
    public boolean isSeekable()
    {
        return innerRef.isSeekable();
    }

    @Override
    public long position() throws IOException
    {
        if ( positionQueryCapture ) {
            report(PersistenceOperation.SEEK, PersistenceDataType.NONE, NA,
                currentPosition, 0, currentPosition, null, callSite(), null);
        }
        return currentPosition;
    }

    @Override
    public void seek(long position) throws IOException
    {
        long start = currentPosition;
        PersistenceCallSite site = callSite();

        try {
            innerRef.seek(position);
        }
        catch ( IOException | RuntimeException e ) {
            reportFailure(PersistenceDataType.NONE, NA, start, site, e);
            throw e;
        }
        currentPosition = position;
        report(PersistenceOperation.SEEK, PersistenceDataType.NONE, NA, start,
            0, position, null, site, null);
    }

    @Override
    public void skip(long count) throws IOException
    {
        long start = currentPosition;
        PersistenceCallSite site = callSite();

        try {
            innerRef.skip(count);
        }
        catch ( IOException | RuntimeException e ) {
            reportFailure(PersistenceDataType.NONE, NA, start, site, e);
            throw e;
        }
        currentPosition = start + count;
        report(PersistenceOperation.SKIP, PersistenceDataType.NONE, NA, start,
            count, -1, null, site, null);
    }

    @Override
    public long length() throws IOException
    {
        return innerRef.length();
    }

    //= Reads ================================================================

    @Override
    public int readInt8() throws IOException
    {
        return read(PersistenceDataType.INT8, NA, 1, innerRef::readInt8);
    }

    @Override
    public int readUInt8() throws IOException
    {
        return read(PersistenceDataType.UINT8, NA, 1, innerRef::readUInt8);
    }

    @Override
    public int readInt16LE() throws IOException
    {
        return read(PersistenceDataType.INT16, LE, 2, innerRef::readInt16LE);
    }

    @Override
    public int readInt16BE() throws IOException
    {
        return read(PersistenceDataType.INT16, BE, 2, innerRef::readInt16BE);
    }

    @Override
    public int readUInt16LE() throws IOException
    {
        return read(PersistenceDataType.UINT16, LE, 2, innerRef::readUInt16LE);
    }

    @Override
    public int readUInt16BE() throws IOException
    {
        return read(PersistenceDataType.UINT16, BE, 2, innerRef::readUInt16BE);
    }

    @Override
    public int readInt32LE() throws IOException
    {
        return read(PersistenceDataType.INT32, LE, 4, innerRef::readInt32LE);
    }

    @Override
    public int readInt32BE() throws IOException
    {
        return read(PersistenceDataType.INT32, BE, 4, innerRef::readInt32BE);
    }

    @Override
    public long readUInt32LE() throws IOException
    {
        return read(PersistenceDataType.UINT32, LE, 4, innerRef::readUInt32LE);
    }

    @Override
    public long readUInt32BE() throws IOException
    {
        return read(PersistenceDataType.UINT32, BE, 4, innerRef::readUInt32BE);
    }

    @Override
    public long readInt64LE() throws IOException
    {
        return read(PersistenceDataType.INT64, LE, 8, innerRef::readInt64LE);
    }

    @Override
    public long readInt64BE() throws IOException
    {
        return read(PersistenceDataType.INT64, BE, 8, innerRef::readInt64BE);
    }

    @Override
    public float readFloat32LE() throws IOException
    {
        return read(PersistenceDataType.FLOAT32, LE, 4, innerRef::readFloat32LE);
    }

    @Override
    public float readFloat32BE() throws IOException
    {
        return read(PersistenceDataType.FLOAT32, BE, 4, innerRef::readFloat32BE);
    }

    @Override
    public double readFloat64LE() throws IOException
    {
        return read(PersistenceDataType.FLOAT64, LE, 8, innerRef::readFloat64LE);
    }

    @Override
    public double readFloat64BE() throws IOException
    {
        return read(PersistenceDataType.FLOAT64, BE, 8, innerRef::readFloat64BE);
    }

    @Override
    public boolean readBoolean() throws IOException
    {
        return read(PersistenceDataType.BOOLEAN, NA, 1, innerRef::readBoolean);
    }

    /// BORROW: `bufferRef`: valid during the call.
    @Override
    public void readBytes(byte[] bufferRef, int offset, int length)
        throws IOException
    {
        read(PersistenceDataType.BYTES, NA, length, () -> {
            innerRef.readBytes(bufferRef, offset, length);
            return null;
        });
    }

    @Override
    public String readFixedSizeAsciiString(int size) throws IOException
    {
        return read(PersistenceDataType.FIXED_ASCII_STRING, NA,
            Math.max(size, 0), () -> innerRef.readFixedSizeAsciiString(size));
    }

    @Override
    public String readAsciiString() throws IOException
    {
        return read(PersistenceDataType.ASCII_STRING, NA, -1,
            innerRef::readAsciiString);
    }

    @Override
    public String readUtf8String() throws IOException
    {
        return read(PersistenceDataType.UTF8_STRING, NA, -1,
            innerRef::readUtf8String);
    }

    @Override
    public String readAsciiLine() throws IOException
    {
        return read(PersistenceDataType.ASCII_LINE, NA, -1,
            innerRef::readAsciiLine);
    }

    @Override
    public String readUtf8Line() throws IOException
    {
        return read(PersistenceDataType.UTF8_LINE, NA, -1,
            innerRef::readUtf8Line);
    }

    /// BORROW: `separatorsRef`: valid during the call.
    @Override
    public String readAsciiToken(byte[] separatorsRef) throws IOException
    {
        return read(PersistenceDataType.ASCII_TOKEN, NA, -1,
            () -> innerRef.readAsciiToken(separatorsRef));
    }

    //= Writes ===============================================================

    @Override
    public void writeInt8(int value) throws IOException
    {
        write(PersistenceDataType.INT8, NA, 1, value,
            () -> innerRef.writeInt8(value));
    }

    @Override
    public void writeInt16LE(int value) throws IOException
    {
        write(PersistenceDataType.INT16, LE, 2, value,
            () -> innerRef.writeInt16LE(value));
    }

    @Override
    public void writeInt16BE(int value) throws IOException
    {
        write(PersistenceDataType.INT16, BE, 2, value,
            () -> innerRef.writeInt16BE(value));
    }

    @Override
    public void writeInt32LE(int value) throws IOException
    {
        write(PersistenceDataType.INT32, LE, 4, value,
            () -> innerRef.writeInt32LE(value));
    }

    @Override
    public void writeInt32BE(int value) throws IOException
    {
        write(PersistenceDataType.INT32, BE, 4, value,
            () -> innerRef.writeInt32BE(value));
    }

    @Override
    public void writeInt64LE(long value) throws IOException
    {
        write(PersistenceDataType.INT64, LE, 8, value,
            () -> innerRef.writeInt64LE(value));
    }

    @Override
    public void writeInt64BE(long value) throws IOException
    {
        write(PersistenceDataType.INT64, BE, 8, value,
            () -> innerRef.writeInt64BE(value));
    }

    @Override
    public void writeFloat32LE(float value) throws IOException
    {
        write(PersistenceDataType.FLOAT32, LE, 4, value,
            () -> innerRef.writeFloat32LE(value));
    }

    @Override
    public void writeFloat32BE(float value) throws IOException
    {
        write(PersistenceDataType.FLOAT32, BE, 4, value,
            () -> innerRef.writeFloat32BE(value));
    }

    @Override
    public void writeFloat64LE(double value) throws IOException
    {
        write(PersistenceDataType.FLOAT64, LE, 8, value,
            () -> innerRef.writeFloat64LE(value));
    }

    @Override
    public void writeFloat64BE(double value) throws IOException
    {
        write(PersistenceDataType.FLOAT64, BE, 8, value,
            () -> innerRef.writeFloat64BE(value));
    }

    @Override
    public void writeBoolean(boolean value) throws IOException
    {
        write(PersistenceDataType.BOOLEAN, NA, 1, value,
            () -> innerRef.writeBoolean(value));
    }

    /// BORROW: `bufferRef`: valid during the call.
    @Override
    public void writeBytes(byte[] bufferRef, int offset, int length)
        throws IOException
    {
        write(PersistenceDataType.BYTES, NA, length, null,
            () -> innerRef.writeBytes(bufferRef, offset, length));
    }

    /** The bytes of a text and its end mark. */
    private static long encodedWidth(String text)
    {
        return (text == null ? 0 :
            text.getBytes(StandardCharsets.UTF_8).length) + 1;
    }

    @Override
    public void writeAsciiString(String text) throws IOException
    {
        write(PersistenceDataType.ASCII_STRING, NA, encodedWidth(text), text,
            () -> innerRef.writeAsciiString(text));
    }

    @Override
    public void writeUtf8String(String text) throws IOException
    {
        write(PersistenceDataType.UTF8_STRING, NA, encodedWidth(text), text,
            () -> innerRef.writeUtf8String(text));
    }

    @Override
    public void writeAsciiLine(String text) throws IOException
    {
        write(PersistenceDataType.ASCII_LINE, NA, encodedWidth(text), text,
            () -> innerRef.writeAsciiLine(text));
    }

    @Override
    public void writeUtf8Line(String text) throws IOException
    {
        write(PersistenceDataType.UTF8_LINE, NA, encodedWidth(text), text,
            () -> innerRef.writeUtf8Line(text));
    }

    @Override
    public void flush() throws IOException
    {
        innerRef.flush();
    }

    //= Labels ===============================================================

    /// BORROW (return): label owned by this element, or the shared `NONE`; valid until `endLabel`.
    @Override
    public PersistenceLabel startLabel(String typeName, String name)
    {
        /// OWN: handed to `label`, returned to the caller.
        PersistenceLabel label = new PersistenceLabel(this, nextLabelId++,
            typeName, name);

        sinkRef.accept(new PersistenceEvent(nextSequence++,
            PersistenceOperation.LABEL_START, PersistenceDataType.NONE, NA,
            currentPosition, 0, -1, null, label.getId(), parentLabelId(),
            typeName, name, callSite(), null));
        openLabels.push(new OpenLabel(label,
            innerRef.startLabel(typeName, name), currentPosition));
        return label;
    }

    /// BORROW: `openRef`: valid during the call.
    private void reportLabelEnd(OpenLabel openRef, String error)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = openRef.label();

        sinkRef.accept(new PersistenceEvent(nextSequence++,
            PersistenceOperation.LABEL_END, PersistenceDataType.NONE, NA,
            openRef.start(), currentPosition - openRef.start(), -1, labelRef.getText(),
            labelRef.getId(), parentLabelId(), labelRef.getTypeName(),
            labelRef.getName(), null, error));
    }

    /**
    Ends the label and the ones started after it. Labels that are not open
    in this element, such as `PersistenceLabel.NONE`, are ignored.
    The `LABEL_END` event gives the range of the whole label, and its text
    as the value.
    */
    /// BORROW: `labelRef`: valid during the call.
    @Override
    public void endLabel(PersistenceLabel labelRef)
    {
        boolean open = openLabels.stream()
            .anyMatch(o -> o.label() == labelRef);
        if ( !open ) {
            return;
        }
        while ( true ) {
            /// OWN: entry taken out of the stack `openLabels`; released in this loop with its
            /// label.
            OpenLabel top = openLabels.pop();
            if ( top.label() == labelRef ) {
                reportLabelEnd(top, null);
                innerRef.endLabel(top.inner());
                return;
            }
            reportLabelEnd(top, IMPLICITLY_CLOSED);
        }
    }

    @Override
    public void close() throws IOException
    {
        long start = currentPosition;
        PersistenceCallSite site = callSite();

        while ( !openLabels.isEmpty() ) {
            /// OWN: entry taken out of the stack `openLabels`; released in this loop with its
            /// label.
            OpenLabel top = openLabels.pop();
            reportLabelEnd(top, IMPLICITLY_CLOSED);
            innerRef.endLabel(top.inner());
        }
        try {
            innerRef.close();
        }
        catch ( IOException | RuntimeException e ) {
            reportFailure(PersistenceDataType.NONE, NA, start, site, e);
            throw e;
        }
        report(PersistenceOperation.CLOSE, PersistenceDataType.NONE, NA,
            start, 0, -1, null, site, null);
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
