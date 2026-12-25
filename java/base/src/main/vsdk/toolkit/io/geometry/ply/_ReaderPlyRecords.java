package vsdk.toolkit.io.geometry.ply;

import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.List;

/**
The values of the element records of a PLY file, which are the same for its
three formats once read: an ASCII record is a line of numbers, and a binary
record is a run of scalars of the types of the header.
*/
abstract class _ReaderPlyRecords
{
    /// OWN (return): new object; the caller holds it.
    static _ReaderPlyRecords of(_ReaderPlyHeader header, InputStream in)
    {
        if ( header.getFormat() == _ReaderPlyHeader.ASCII ) {
            return new Ascii(in);
        }
        return new Binary(in,
            header.getFormat() == _ReaderPlyHeader.BINARY_BIG_ENDIAN);
    }

    /**
    Starts the next record.
    @throws IOException when the stream ends before the record
    */
    abstract void begin() throws IOException;

    /** False when an ASCII record has no values left. */
    abstract boolean hasMore();

    abstract double readDouble(String type) throws IOException;

    abstract int readInt(String type) throws IOException;

    abstract void skip(String type) throws IOException;

    /** Skips what is left of the record. */
    abstract void skipRest(_ReaderPlyHeader.Element element)
        throws IOException;

    /** Skips a list property, with as many values as the record has. */
    final void skipList(_ReaderPlyHeader.Property property) throws IOException
    {
        int count = readInt(property.getCountType());
        for ( int i = 0; i < count && hasMore(); i++ ) {
            skip(property.getType());
        }
    }

    private static final class Ascii extends _ReaderPlyRecords
    {
        private final InputStream input;
        private List<String> values = List.of();
        private int next = 0;

        Ascii(InputStream input)
        {
            this.input = input;
        }

        @Override
        void begin() throws IOException
        {
            String line = _ReaderPlyHeader.readLine(input);
            if ( line == null ) {
                throw new IOException("PLY file ends before its data");
            }
            values = _ReaderPlyHeader.splitWhitespace(line);
            next = 0;
        }

        @Override
        boolean hasMore()
        {
            return next < values.size();
        }

        @Override
        double readDouble(String type)
        {
            return Double.parseDouble(values.get(next++));
        }

        @Override
        int readInt(String type)
        {
            return Integer.parseInt(values.get(next++));
        }

        @Override
        void skip(String type)
        {
            next++;
        }

        /** The line of the record is already read. */
        @Override
        void skipRest(_ReaderPlyHeader.Element element)
        {
        }
    }

    private static final class Binary extends _ReaderPlyRecords
    {
        private final InputStream input;
        private final ByteOrder order;

        Binary(InputStream input, boolean bigEndian)
        {
            this.input = input;
            this.order = bigEndian ?
                ByteOrder.BIG_ENDIAN : ByteOrder.LITTLE_ENDIAN;
        }

        @Override
        void begin()
        {
        }

        @Override
        boolean hasMore()
        {
            return true;
        }

        private static int size(String type) throws IOException
        {
            switch ( type ) {
                case "char": case "int8": case "uchar": case "uint8":
                    return 1;
                case "short": case "int16": case "ushort": case "uint16":
                    return 2;
                case "int": case "int32": case "uint": case "uint32":
                case "float": case "float32":
                    return 4;
                case "double": case "float64":
                    return 8;
                default:
                    throw new IOException("PLY type \"" + type +
                        "\" is not supported");
            }
        }

        private ByteBuffer read(String type) throws IOException
        {
            int size = size(type);
            byte[] bytes = input.readNBytes(size);
            if ( bytes.length < size ) {
                throw new EOFException("PLY file ends before its data");
            }
            return ByteBuffer.wrap(bytes).order(order);
        }

        @Override
        double readDouble(String type) throws IOException
        {
            ByteBuffer value = read(type);
            switch ( type ) {
                case "char": case "int8":
                    return value.get();
                case "uchar": case "uint8":
                    return Byte.toUnsignedInt(value.get());
                case "short": case "int16":
                    return value.getShort();
                case "ushort": case "uint16":
                    return Short.toUnsignedInt(value.getShort());
                case "int": case "int32":
                    return value.getInt();
                case "uint": case "uint32":
                    return Integer.toUnsignedLong(value.getInt());
                case "float": case "float32":
                    return value.getFloat();
                default:
                    return value.getDouble();
            }
        }

        @Override
        int readInt(String type) throws IOException
        {
            return (int)readDouble(type);
        }

        @Override
        void skip(String type) throws IOException
        {
            read(type);
        }

        @Override
        void skipRest(_ReaderPlyHeader.Element element) throws IOException
        {
            for ( _ReaderPlyHeader.Property property : element.getProperties() ) {
                if ( property.isList() ) {
                    skipList(property);
                }
                else {
                    skip(property.getType());
                }
            }
        }
    }
}
