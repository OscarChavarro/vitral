package vsdk.toolkit.io;

import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.Arrays;
import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

/**
`GzipPersistenceElement` over `etc/geometry/vrml/earth.wrl.gz`, made by `gzip`
from `etc/geometry/vrml/earth.wrl`.
Java port note: the element inflates with the JDK's `GZIPInputStream`, so
the C++ test of a build without zlib has no Java counterpart.
*/
class GzipPersistenceElementTest
{
    private static final String PLAIN = vitralRepositoryRoot() + "/etc/geometry/vrml/earth.wrl";

    private static final String COMPRESSED = vitralRepositoryRoot() + "/etc/geometry/vrml/earth.wrl.gz";

    private static byte[] fileBytes(String path)
    {
        try {
            return Files.readAllBytes(Paths.get(path));
        }
        catch ( IOException e ) {
            return new byte[0];
        }
    }

    private static PersistenceElement elementOf(byte[] bytes)
    {
        return FilePersistenceElement.ofBytes(bytes);
    }

    /**
    Every byte the element gives, up to its end
    */
    private static byte[] readAll(PersistenceElement element) throws IOException
    {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try {
            while ( true ) {
                bytes.write(element.readUInt8());
            }
        }
        catch ( EOFException e ) {
            // The end of the bytes
        }
        return bytes.toByteArray();
    }

    private static byte[] concatenated(byte[] a, byte[] b)
    {
        byte[] both = Arrays.copyOf(a, a.length + b.length);
        System.arraycopy(b, 0, both, a.length, b.length);
        return both;
    }

    @Test
    void given_elements_when_checkingTheMagicNumber_then_findsGzipAndKeepsThePosition()
        throws IOException
    {
        // 1. Arrange
        byte[] compressed = fileBytes(COMPRESSED);
        byte[] plain = fileBytes(PLAIN);
        assertThat(compressed.length).isGreaterThan(2);
        PersistenceElement gzip = elementOf(compressed);
        PersistenceElement text = elementOf(plain);

        // Action and assert
        assertThat(GzipPersistenceElement.startsWithGzipMagic(gzip)).isTrue();
        assertThat(GzipPersistenceElement.startsWithGzipMagic(text)).isFalse();
        assertThat(gzip.position()).isEqualTo(0);
        assertThat(gzip.readUInt8()).isEqualTo(0x1f);
        assertThat(GzipPersistenceElement.startsWithGzipMagic(null)).isFalse();
    }

    @Test
    void given_gzipFile_when_reading_then_givesTheBytesOfTheOriginal()
        throws IOException
    {
        // 1. Arrange
        byte[] compressed = fileBytes(COMPRESSED);
        byte[] plain = fileBytes(PLAIN);
        assertThat(plain.length).isGreaterThan(0);
        GzipPersistenceElement element = GzipPersistenceElement.of(elementOf(compressed));
        assertThat(element).isNotNull();

        // Action
        byte[] inflated = readAll(element);

        // Assert
        assertThat(GzipPersistenceElement.isAvailable()).isTrue();
        assertThat(inflated).isEqualTo(plain);
        assertThat(element.getProblem()).isEmpty();
        assertThat(element.isSeekable()).isFalse();
    }

    @Test
    void given_twoGzipMembers_when_reading_then_givesBothOneAfterTheOther()
        throws IOException
    {
        // 1. Arrange: RFC 1952, 2.2: a gzip file is a series of members
        byte[] compressed = fileBytes(COMPRESSED);
        byte[] plain = fileBytes(PLAIN);
        GzipPersistenceElement element = GzipPersistenceElement.of(
            elementOf(concatenated(compressed, compressed)));

        // Action
        byte[] inflated = readAll(element);

        // Assert
        assertThat(inflated).isEqualTo(concatenated(plain, plain));
        assertThat(element.getProblem()).isEmpty();
    }

    @Test
    void given_zeroPaddingAfterTheLastMember_when_reading_then_ignoresIt()
        throws IOException
    {
        // 1. Arrange: as Java's GZIPInputStream, bytes after the last member
        // that do not start another one are not data
        byte[] compressed = fileBytes(COMPRESSED);
        byte[] plain = fileBytes(PLAIN);
        GzipPersistenceElement element = GzipPersistenceElement.of(
            elementOf(concatenated(compressed, new byte[16])));

        // Action
        byte[] inflated = readAll(element);

        // Assert
        assertThat(inflated).isEqualTo(plain);
        assertThat(element.getProblem()).isEmpty();
    }

    @Test
    void given_truncatedGzipFile_when_reading_then_endsAndTellsTheProblem()
        throws IOException
    {
        // 1. Arrange
        byte[] compressed = fileBytes(COMPRESSED);
        byte[] plain = fileBytes(PLAIN);
        byte[] half = Arrays.copyOf(compressed, compressed.length / 2);
        GzipPersistenceElement element = GzipPersistenceElement.of(elementOf(half));

        // Action
        byte[] inflated = readAll(element);

        // Assert
        assertThat(inflated.length).isLessThan(plain.length);
        assertThat(inflated).isEqualTo(Arrays.copyOf(plain, inflated.length));
        assertThat(element.getProblem()).isNotEmpty();
    }

    @Test
    void given_corruptGzipFile_when_reading_then_endsAndTellsTheProblem()
        throws IOException
    {
        // 1. Arrange: a changed byte of the deflated data breaks its codes or
        // its CRC-32
        byte[] compressed = fileBytes(COMPRESSED);
        compressed[compressed.length / 2] = (byte)(compressed[compressed.length / 2] ^ 0x5a);
        GzipPersistenceElement element = GzipPersistenceElement.of(elementOf(compressed));

        // Action
        readAll(element);

        // Assert
        assertThat(element.getProblem()).isNotEmpty();
    }
}
