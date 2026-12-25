package vsdk.toolkit.io.metadata;

import java.io.OutputStream;
import java.io.InputStream;
import java.util.ArrayList;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.shapeDescriptor.GeometryMetadata;
import vsdk.toolkit.media.shapeDescriptor.ShapeDescriptor;
import vsdk.toolkit.media.shapeDescriptor.FourierShapeDescriptor;
import vsdk.toolkit.media.shapeDescriptor.PrimitiveCountShapeDescriptor;

/**
Binary persistence of the `GeometryMetadata` of a model: its id (4 bytes, big
endian), a `TYPE_STRING` byte and its file name (a string ended by a null
character), then its descriptors and a `TYPE_ENDING` byte. Each descriptor is
its type byte, its label, the number of bytes of its feature vector (2 bytes,
big endian) and the vector, as 4-byte floats. Descriptors of other types are
skipped when read, and the ones of a class without type are not written.
*/
public class ShapeDescriptorPersistence extends FilePersistenceElement
{
    private static final byte TYPE_ENDING                    = 0x01;
    private static final byte TYPE_STRING                    = 0x02;
    private static final byte TYPE_FOURIER_DESCRIPTOR        = 0x03;
    private static final byte TYPE_PRIMITIVECOUNT_DESCRIPTOR = 0x04;

    /// BORROW: `mRef`: valid during the call.
    public static void
    exportGeometryMetadata(OutputStream writer, GeometryMetadata mRef)
        throws Exception
    {
        writeLongBE(writer, mRef.getId());
        writeByte(writer, TYPE_STRING);
        writeAsciiString(writer, mRef.getFilename());
        exportDescriptors(writer, mRef.getDescriptors());
        writeByte(writer, TYPE_ENDING);
    }

    /**
    @return the metadata, or null if the stream does not start one
    @throws java.io.EOFException if the stream ends before the metadata
    */
    /// OWN (return): new object; the caller holds it.
    public static GeometryMetadata
    importGeometryMetadata(InputStream reader) throws Exception
    {
        long metadataId = readLongBE(reader);
        int chunkId = readByteInt(reader);
        if ( chunkId != TYPE_STRING ) {
            System.err.println("ERROR importing database (wrong format " +
                chunkId + ")!");
            return null;
        }

        /// OWN: returned to the caller.
        GeometryMetadata m = new GeometryMetadata();
        m.setId(metadataId);
        m.setFilename(readAsciiString(reader));
        int type = readByteInt(reader);
        while ( type != TYPE_ENDING ) {
            /// OWN: handed to the list of `m`; null for an unknown type.
            ShapeDescriptor descriptor = null;
            if ( type == TYPE_FOURIER_DESCRIPTOR ) {
                descriptor = new FourierShapeDescriptor(readAsciiString(reader));
            }
            else if ( type == TYPE_PRIMITIVECOUNT_DESCRIPTOR ) {
                descriptor = new PrimitiveCountShapeDescriptor(
                    readAsciiString(reader));
            }
            int vectorBytes = readSignedShortBE(reader);
            if ( descriptor == null ) {
                readBytes(reader, new byte[vectorBytes]);
            }
            else {
                double[] vector = new double[vectorBytes / 4];
                for ( int i = 0; i < vector.length; i++ ) {
                    vector[i] = readFloatBE(reader);
                }
                readBytes(reader, new byte[vectorBytes - vector.length * 4]);
                descriptor.setFeatureVector(vector);
                m.getDescriptors().add(descriptor);
            }
            type = readByteInt(reader);
        }
        return m;
    }

    private static void
    exportDescriptors(OutputStream writer,
                      ArrayList<ShapeDescriptor> descriptors)
        throws Exception
    {
        /// BORROW: element of `descriptors`; valid in this loop.
        for ( ShapeDescriptor sRef : descriptors ) {
            if ( sRef instanceof FourierShapeDescriptor ) {
                writeByte(writer, TYPE_FOURIER_DESCRIPTOR);
            }
            else if ( sRef instanceof PrimitiveCountShapeDescriptor ) {
                writeByte(writer, TYPE_PRIMITIVECOUNT_DESCRIPTOR);
            }
            else {
                continue;
            }
            writeAsciiString(writer, sRef.getLabel());
            double[] featureVector = sRef.getFeatureVector();
            writeSignedShortBE(writer, featureVector.length * 4);
            for ( double value : featureVector ) {
                writeFloatBE(writer, (float)value);
            }
        }
    }
}
