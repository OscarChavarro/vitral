package vsdk.toolkit.io.geometry;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;

class ReaderBinNeedForSpeedTest
{
    private static final long FILL = 0x11111111L;
    private static final long FILE_START = 0x00134002L;
    private static final long PART_TABLE = 0x00134003L;
    private static final long SECOND_TABLE = 0x00134004L;
    private static final long PART = 0x00134011L;
    private static final long PART_START = 0x0012F800L;
    private static final long TEXTURES = 0x00134012L;
    private static final long MESH_SIZES = 0x00134900L;
    private static final long VERTICES = 0x00134B01L;
    private static final long BIT_MASKS = 0x00134B02L;
    private static final long TRIANGLES = 0x00134B03L;
    private static final long UNKNOWN_4 = 0x00134017L;
    private static final long YELLOW_TEXTURE = 0xA2BF8E18L;
    private static final String HEADLIGHT = "PEUGOT_KIT00_HEADLIGHT_A";

    /** Little endian words, floats, shorts and names. */
    static final class NfsFile
    {
        private final ByteArrayOutputStream bytes =
            new ByteArrayOutputStream();

        NfsFile words(long... values)
        {
            for ( long value : values ) {
                for ( int i = 0; i < 4; i++ ) {
                    bytes.write((int)(value >> (8 * i)));
                }
            }
            return this;
        }

        NfsFile floats(double... values)
        {
            for ( double value : values ) {
                words(Float.floatToIntBits((float)value) & 0xFFFFFFFFL);
            }
            return this;
        }

        NfsFile shorts(int... values)
        {
            for ( int value : values ) {
                bytes.write(value);
                bytes.write(value >> 8);
            }
            return this;
        }

        /** A 28-byte field and its separator. */
        NfsFile name(String name)
        {
            byte[] field = new byte[29];
            System.arraycopy(name.getBytes(), 0, field, 0, name.length());
            bytes.write(field, 0, field.length);
            return this;
        }

        static NfsFile header(long numParts, long tableSize)
        {
            NfsFile file = new NfsFile().words(0x80134000L, 4096, 1, 2, 3, 4,
                FILE_START, 128, 5, 6, 7, numParts, 0xABCD, PART_TABLE,
                8 * tableSize);
            for ( long i = 0; i < tableSize; i++ ) {
                file.words(100 + i, i == 1 ? 9 : 0);
            }
            return file.words(SECOND_TABLE, 16, 1, 2, 3, 4);
        }

        /** The part up to its vertices. */
        NfsFile partStart(String name, long numVertices, long numTriangles,
            long... textures)
        {
            words(PART, 77, PART_START, 5, PART_START, 0).name(name);
            words(TEXTURES, 8L * textures.length);
            for ( long texture : textures ) {
                words(texture, 0);
            }
            return words(0xDEAD, MESH_SIZES, 40, FILL, FILL, 1, 2, 3, 4, 5, 6,
                7, 8, 9, numTriangles, 0, 0, 0, numVertices, 0, 0);
        }

        /** A part whose vertices i are at (i, 2i, 3i), with normal z. */
        NfsFile part(String name, int numVertices, int[] triangles,
            long... textures)
        {
            partStart(name, numVertices, triangles.length / 3, textures);
            words(VERTICES, 36L * numVertices, FILL);
            for ( int i = 0; i < numVertices; i++ ) {
                floats(i, 2 * i, 3 * i, 0, 0, 1).words(0x00FF00FFL)
                    .floats(0.25, 0.75);
            }
            words(BIT_MASKS, 30L * textures.length, FILL);
            for ( int i = 0; i < Math.max(15 * textures.length, 1); i++ ) {
                words(i);
            }
            words(0x1234, TRIANGLES, 2L * triangles.length, FILL).shorts(
                triangles);
            if ( triangles.length % 2 != 0 ) {
                shorts(0);
            }
            return words(UNKNOWN_4, 12, FILL, 1, 2, 3, 0x99);
        }

        byte[] toBytes()
        {
            return bytes.toByteArray();
        }
    }

    private static int[] fan(int numTriangles)
    {
        int[] triangles = new int[3 * numTriangles];

        for ( int i = 0; i < numTriangles; i++ ) {
            triangles[3 * i + 1] = i + 1;
            triangles[3 * i + 2] = i + 2;
        }
        return triangles;
    }

    /** A body with one texture, and the headlight with three. */
    static byte[] carFile()
    {
        return NfsFile.header(3, 3)
            .part("BODY", 4, new int[] {0, 1, 2, 0, 2, 3}, YELLOW_TEXTURE)
            .part(HEADLIGHT, 287, fan(285), 7, 8, 0x5DD503ADL)
            .toBytes();
    }

    private static SimpleScene importBytes(byte[] bytes) throws Exception
    {
        String path = tempDir() + "reader_nfs_" +
            Thread.currentThread().getId() + ".bin";
        SimpleScene scene = new SimpleScene();

        try ( FileOutputStream out = new FileOutputStream(path) ) {
            out.write(bytes);
        }
        try {
            EnvironmentPersistence.importEnvironment(new File(path), scene);
        }
        finally {
            removeFile(path);
        }
        return scene;
    }

    private static RGBAPixel pixel(SimpleBody body, int texture)
    {
        return ((RGBAImageUncompressed)((TriangleMesh)body.getGeometry())
            .getTextures()[texture])
            .getPixel(1, 1);
    }

    @Test
    void given_carWithTwoParts_when_importing_then_readsTheirMeshes()
        throws Exception
    {
        // 1. Arrange
        RGBAImageUncompressed given = new RGBAImageUncompressed();
        given.init(2, 2);
        ArrayList<RGBAImageUncompressed> images =
            new ArrayList<>(List.of(given));
        ArrayList<Long> ids = new ArrayList<>(List.of(8L));
        ReaderBinNeedForSpeed.setTextures(images, ids, null);
        SimpleScene scene;

        // Action
        try {
            scene = importBytes(carFile());
        }
        finally {
            ReaderBinNeedForSpeed.setTextures(null, null, null);
        }

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(2);
        SimpleBody body = scene.getSimpleBodies().get(0);
        TriangleMesh mesh = (TriangleMesh)body.getGeometry();
        assertThat(body.getName()).isEqualTo("BODY");
        assertThat(body.getMaterial().getDiffuse().g()).isEqualTo(0.9);
        assertThat(body.getMaterial().isDoubleSided()).isTrue();
        assertThat(mesh.getVertexPositions()).containsExactly(
            0, 0, 0, 1, 2, 3, 2, 4, 6, 3, 6, 9);
        assertThat(mesh.getVertexNormals()[5]).isEqualTo(1.0);
        assertThat(mesh.getVertexUvs()).startsWith(0.25, 0.25);
        assertThat(mesh.getTriangleIndexes()).containsExactly(
            0, 1, 2, 0, 2, 3);
        assertThat(mesh.getTextureRanges()).isDeepEqualTo(
            new int[][] {{2, 1}});
        assertThat(mesh.getMaterialRanges()).isDeepEqualTo(
            new int[][] {{2, 0}});
        RGBAPixel yellow = pixel(body, 0);
        assertThat(new byte[] {yellow.getR(), yellow.getG(), yellow.getB()})
            .containsExactly(-1, -1, 0);

        SimpleBody headlight = scene.getSimpleBodies().get(1);
        TriangleMesh lights = (TriangleMesh)headlight.getGeometry();
        assertThat(headlight.getName()).isEqualTo(HEADLIGHT);
        assertThat(lights.getTriangleIndexes()).hasSize(3 * 285)
            .endsWith(0, 285, 286);
        assertThat(lights.getTextureRanges()).isDeepEqualTo(
            new int[][] {{1, 2}, {143, 1}, {285, 3}});
        assertThat(lights.getTextures()[1]).isSameAs(given);
        assertThat(pixel(headlight, 2).getG()).isEqualTo((byte)-1);
        assertThat(pixel(headlight, 2).getR()).isEqualTo((byte)0);
    }

    @Test
    void given_missingTextureIds_when_classifyingTheirColor_then_choosesKnownColors()
    {
        // 1. Arrange
        long[] ids = {0x5DD503ADL, 0x96D34D66L, 0x18E440E0L, 0x71ABC1B9L,
            YELLOW_TEXTURE, 1};
        int[][] colors = {{0, 255, 0}, {0, 0, 255}, {255, 255, 0},
            {0, 255, 255}, {255, 255, 0}, {255, 255, 255}};

        for ( int i = 0; i < ids.length; i++ ) {
            // Action
            RGBAPixel p = ReaderBinNeedForSpeed.classifyTextureColor(ids[i]);

            // Assert
            assertThat(new int[] {p.getR() & 0xFF, p.getG() & 0xFF, p.getB() & 0xFF, p.getA() & 0xFF})
                .as("id %d", i).containsExactly(colors[i][0], colors[i][1],
                    colors[i][2], 255);
        }
    }

    @Test
    void given_fileThatEndsBeforeItsParts_when_importing_then_readsTheParts()
        throws Exception
    {
        // 1. Arrange
        byte[] file = NfsFile.header(2, 2).part("WHEEL", 3,
            new int[] {0, 1, 2}).toBytes();
        byte[] withoutTail = Arrays.copyOf(file, file.length - 4);

        // Action
        SimpleScene scene = importBytes(withoutTail);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        TriangleMesh mesh = (TriangleMesh)scene.getSimpleBodies().get(0)
            .getGeometry();
        assertThat(mesh.getTextures()).isNull();
        assertThat(mesh.getTriangleIndexes()).containsExactly(0, 1, 2);
    }

    @Test
    void given_wrongFiles_when_importing_then_throws()
    {
        // 1. Arrange
        int[] one = {0, 1, 2};
        byte[][] files = {
            new NfsFile().words(1, 2, 3, 4, 5, 6, 7, 128).toBytes(),
            new NfsFile().words(1, 2, 3, 4, 5, 6, FILE_START, 64).toBytes(),
            NfsFile.header(2, 1).toBytes(),
            new NfsFile().words(1, 2, 3, 4, 5, 6, FILE_START, 128, 5, 6, 7, 1,
                PART_TABLE, 8, 1, 0, 77).toBytes(),
            NfsFile.header(1, 1).words(PART, PART_START, PART_START).toBytes(),
            NfsFile.header(1, 1).words(PART, PART_START, PART_START, 0)
                .name("A").words(1).toBytes(),
            NfsFile.header(1, 1).words(PART, PART_START, PART_START, 0)
                .name("B").words(TEXTURES, 8, 1, 2).toBytes(),
            NfsFile.header(1, 1).words(PART, PART_START, PART_START, 0)
                .name("C").words(TEXTURES, 0).toBytes(),
            NfsFile.header(1, 1).partStart("D", 0, 1).words(VERTICES)
                .toBytes(),
            NfsFile.header(1, 1).partStart("E", 1, 1).words(VERTICES, 36)
                .floats(0, 0, 0, 0, 0, 1, 0, 0, 0).words(5).toBytes(),
            NfsFile.header(1, 1).partStart("F", 1, 1).words(VERTICES, 36)
                .floats(0, 0, 0, 0, 0, 1, 0, 0, 0).words(BIT_MASKS, 0, 1)
                .toBytes(),
            NfsFile.header(1, 1).part("G", 3, new int[0]).toBytes(),
            Arrays.copyOf(NfsFile.header(1, 1).part("H", 3, one).toBytes(),
                300)
        };
        String[] problems = {"bad header", "bad header",
            "does not match the header", "misses its second table",
            "part without start", "part A misses its texture list",
            "part B has a bad texture entry", "part C has no mesh",
            "part D has no vertices", "part E misses its bit masks",
            "part F has no triangles", "part G has no triangles",
            "ends inside a value"};

        for ( int i = 0; i < files.length; i++ ) {
            final byte[] file = files[i];

            // Action / Assert
            assertThatThrownBy(() -> importBytes(file)).as("case %d", i)
                .isInstanceOf(IOException.class)
                .hasMessageContaining(problems[i]);
        }
    }
}
