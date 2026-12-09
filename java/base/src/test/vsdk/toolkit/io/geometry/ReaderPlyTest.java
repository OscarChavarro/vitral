package vsdk.toolkit.io.geometry;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.geometry.ply.ReaderPly;
import vsdk.toolkit.io.geometry.ply.ReaderPlyResult;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

class ReaderPlyTest
{
    private static ReaderPlyResult read(byte[] bytes) throws Exception
    {
        return ReaderPly.importGeometry(new ByteArrayInputStream(bytes));
    }

    private static byte[] ascii(String... lines)
    {
        return (String.join("\n", lines) + "\n")
            .getBytes(StandardCharsets.US_ASCII);
    }

    /** The point as the file has it: the reader turns (x, y, z) into (x, -z, y). */
    private static void assertPoint(Vector3Dd point, double x, double y,
        double z)
    {
        assertThat(point.x()).isCloseTo(x, within(1e-12));
        assertThat(point.y()).isCloseTo(-z, within(1e-12));
        assertThat(point.z()).isCloseTo(y, within(1e-12));
    }

    /**
    Five vertices with a scalar of each type before x, y and z and a list
    to skip, an element to skip, and three faces between two scalars.
    */
    private static byte[] binary(ByteOrder order)
    {
        String header = String.join("\n", "ply",
            "format binary_" + (order == ByteOrder.BIG_ENDIAN ? "big" : "little") +
                "_endian 1.0",
            "element vertex 5",
            "property char a", "property uchar b", "property short c",
            "property ushort d", "property int e", "property uint f",
            "property float x", "property double y", "property float32 z",
            "property list uint8 int16 skipme",
            "element edge 2",
            "property int32 v1", "property int32 v2",
            "property list ushort float64 w",
            "element face 3",
            "property int8 g",
            "property list uchar int32 vertex_indices",
            "property uint16 h",
            "end_header") + "\n";
        ByteBuffer data = ByteBuffer.allocate(2048).order(order);
        data.put(header.getBytes(StandardCharsets.US_ASCII));
        for ( int i = 0; i < 5; i++ ) {
            data.put((byte)-5).put((byte)250).putShort((short)-300)
                .putShort((short)60000).putInt(-70000).putInt((int)4000000000L)
                .putFloat(i).putDouble(i * 0.5).putFloat(-i * 0.25f);
            data.put((byte)2).putShort((short)-1).putShort((short)2);
        }
        for ( int i = 0; i < 2; i++ ) {
            data.putInt(i).putInt(i + 1).putShort((short)1).putDouble(3.5);
        }
        for ( int[] face : new int[][] {{0, 1, 2}, {0, 2, 3, 4}, {1, 2, 7}} ) {
            data.put((byte)-1).put((byte)face.length);
            for ( int index : face ) {
                data.putInt(index);
            }
            data.putShort((short)65535);
        }
        return Arrays.copyOf(data.array(), data.position());
    }

    @Test
    void given_polygons_when_reading_then_makesFansAndDropsOutOfRangeIndices()
        throws Exception
    {
        // 1. Arrange
        byte[] source = ascii("ply", "format ascii 1.0", "element vertex 4",
            "property float x", "property float y", "property float z",
            "element face 2", "property list uchar int vertex_indices",
            "end_header", "0 0 0", "1 0 0", "1 1 0", "0 1 0",
            "4 0 1 2 3", "3 0 1 -1");

        // Action
        ReaderPlyResult result = read(source);

        // Assert
        assertThat(result.pointCloud).hasSize(4);
        assertThat(result.pointCloud.get(2).z()).isEqualTo(1.0);
        assertThat(result.triangleMesh.getTriangleIndexes())
            .containsExactly(0, 1, 2, 0, 2, 3);
    }

    @Test
    void given_asciiWithOtherProperties_when_reading_then_usesOnlyPositionsAndIndices()
        throws Exception
    {
        // 1. Arrange
        byte[] source = ("ply\r\nFORMAT ascii 1.0\r\ncomment by hand\r\n" +
            "obj_info none\r\nelement vertex 4\r\nproperty float x\r\n" +
            "property float y\r\nproperty float z\r\nproperty uchar red\r\n" +
            "property list uchar int extra\r\nelement material 1\r\n" +
            "property list uchar float data\r\nelement face 3\r\n" +
            "property uchar flags\r\nproperty list uchar int vertex_index\r\n" +
            "property list uchar float texcoord\r\nEND_HEADER\r\n" +
            "0 0 0 255 2 7 8\r\n1 0 0 1 0\r\n1 1 0 2 1 9\r\n0 1\r\n" +
            "2 0.5 0.25\r\n" +
            "1 4 0 1 2 3 2 0.1 0.2\r\n7 3 0 1 9\r\n1 2 2 3\r\n")
            .getBytes(StandardCharsets.US_ASCII);

        // Action
        ReaderPlyResult result = read(source);

        // Assert
        assertThat(result.pointCloud).hasSize(4);
        assertPoint(result.pointCloud.get(2), 1, 1, 0);
        assertPoint(result.pointCloud.get(3), 0, 1, 0);
        TriangleMesh mesh = result.triangleMesh;
        assertThat(mesh.getTriangleIndexes()).containsExactly(0, 1, 2, 0, 2, 3);
        assertThat(mesh.getName()).isEqualTo("PLY mesh");
        assertThat(mesh.getVertexNormals()).hasSize(12);
        assertThat(mesh.getMaterialRanges()).isDeepEqualTo(new int[][] {{0, 0}});
    }

    @Test
    void given_binaryFiles_when_reading_then_decodesEachTypeInBothByteOrders()
        throws Exception
    {
        for ( ByteOrder order :
                  new ByteOrder[] {ByteOrder.LITTLE_ENDIAN, ByteOrder.BIG_ENDIAN} ) {
            // 1. Arrange
            byte[] source = binary(order);

            // Action
            ReaderPlyResult result = read(source);

            // Assert
            assertThat(result.pointCloud).as(order.toString()).hasSize(5);
            for ( int i = 0; i < 5; i++ ) {
                assertPoint(result.pointCloud.get(i), i, i * 0.5, -i * 0.25);
            }
            assertThat(result.triangleMesh.getTriangleIndexes())
                .containsExactly(0, 1, 2, 0, 2, 3, 0, 3, 4);
        }
    }

    @Test
    void given_noUsableFaces_when_reading_then_hasOnlyThePointCloud()
        throws Exception
    {
        // 1. Arrange
        byte[] points = ascii("ply", "format ascii 1.0", "element vertex 2",
            "property float x", "property float y", "property float z",
            "end_header", "1 2 3", "4 5 6");
        byte[] outOfRange = ascii("ply", "format ascii 1.0",
            "element vertex 3", "property float x", "property float y",
            "property float z", "element face 1",
            "property list uchar int vertex_indices", "end_header",
            "0 0 0", "1 0 0", "0 1 0", "3 0 1 5");

        // Action
        ReaderPlyResult pointsResult = read(points);
        ReaderPlyResult outOfRangeResult = read(outOfRange);

        // Assert
        assertThat(pointsResult.pointCloud).hasSize(2);
        assertPoint(pointsResult.pointCloud.get(1), 4, 5, 6);
        assertThat(pointsResult.triangleMesh).isNull();
        assertThat(outOfRangeResult.pointCloud).hasSize(3);
        assertThat(outOfRangeResult.triangleMesh).isNull();
    }

    @Test
    void given_sampleFile_when_importingTheEnvironment_then_addsItsMesh()
        throws Exception
    {
        // 1. Arrange
        File file = new File(vitralRepositoryRoot() + "/etc/geometry/mug.ply");
        SimpleScene scene = new SimpleScene();

        // Action
        ReaderPly.importEnvironment(file, scene);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        TriangleMesh mesh =
            (TriangleMesh)scene.getSimpleBodies().get(0).getGeometry();
        assertThat(mesh.getNumVertices()).isEqualTo(1725);
        assertThat(mesh.getNumTriangles()).isEqualTo(3450);
        assertThat(scene.getSimpleBodies().get(0).getMaterial()
            .isDoubleSided()).isFalse();
    }

    @Test
    void given_fileWithoutFaces_when_importingTheEnvironment_then_addsNoBody()
        throws Exception
    {
        // 1. Arrange
        File file = File.createTempFile("points", ".ply");
        file.deleteOnExit();
        java.nio.file.Files.write(file.toPath(), ascii("ply",
            "format ascii 1.0", "element vertex 1", "property float x",
            "end_header", "1"));
        SimpleScene scene = new SimpleScene();

        // Action
        ReaderPly.importEnvironment(file, scene);

        // Assert
        assertThat(scene.getSimpleBodies()).isEmpty();
        assertThat(file.delete()).isTrue();
    }

    @Test
    void given_brokenStreams_when_reading_then_throws()
    {
        // 1. Arrange
        byte[] binary = binary(ByteOrder.LITTLE_ENDIAN);
        byte[][] streams = {
            ascii("solid"),
            new byte[0],
            ascii("ply", "format utf8 1.0", "end_header"),
            ascii("ply", "format ascii 1.0", "element vertex 1"),
            ascii("ply", "format"),
            ascii("ply", "element vertex"),
            ascii("ply", "element vertex 1", "property float"),
            ascii("ply", "element face 1", "property list uchar vertex_indices"),
            ascii("ply", "format ascii 1.0", "element vertex 2",
                "property float x", "end_header", "1"),
            Arrays.copyOf(binary, binary.length - 1),
            ascii("ply", "format binary_little_endian 1.0",
                "element vertex 1", "property half x", "end_header", "12")
        };
        Class<?>[] types = {IllegalArgumentException.class,
            IllegalArgumentException.class, IllegalArgumentException.class,
            IOException.class, IOException.class, IOException.class,
            IOException.class, IOException.class, IOException.class,
            IOException.class, IOException.class};
        String[] problems = {"not a PLY", "not a PLY", "unsupported PLY format",
            "before end_header", "malformed", "malformed", "malformed",
            "malformed", "ends before its data", "ends before its data",
            "\"half\" is not supported"};

        for ( int i = 0; i < streams.length; i++ ) {
            final byte[] stream = streams[i];

            // Action / Assert
            assertThatThrownBy(() -> read(stream)).as(problems[i])
                .isInstanceOf(types[i]).hasMessageContaining(problems[i]);
        }
    }
}
