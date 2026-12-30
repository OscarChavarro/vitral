package vsdk.toolkit.io.geometry;

import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.EnumMap;
import java.util.List;
import java.util.Map;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceDataType;
import vsdk.toolkit.io.PersistenceEvent;
import vsdk.toolkit.io.PersistenceOperation;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

class Md2PersistenceTest
{
    private static final String MD2_FOLDER = vitralRepositoryRoot() +
        "/etc/md2/";

    /**
    A model of one skin of 32x32, two texture coordinates, one triangle, one
    frame of two vertices, a triangle strip and a fan.
    */
    static byte[] smallModel(int numSkins)
    {
        ByteBuffer data = ByteBuffer.allocate(256)
            .order(ByteOrder.LITTLE_ENDIAN);
        int skins = 68;
        int texCoords = skins + 64 * numSkins;
        int triangles = texCoords + 8;
        int frames = triangles + 12;
        int commands = frames + 48;

        data.putInt(844121161).putInt(8).putInt(32).putInt(32).putInt(48)
            .putInt(numSkins).putInt(2).putInt(2).putInt(1).putInt(9)
            .putInt(1).putInt(skins).putInt(texCoords).putInt(triangles)
            .putInt(frames).putInt(commands).putInt(256);
        for ( int i = 0; i < numSkins; i++ ) {
            data.put(Arrays.copyOf(
                "models/skin.pcx".getBytes(StandardCharsets.US_ASCII), 64));
        }
        data.putShort((short)-8).putShort((short)16)
            .putShort((short)32).putShort((short)64);
        data.putShort((short)0).putShort((short)1).putShort((short)65535)
            .putShort((short)1).putShort((short)0).putShort((short)1);
        data.putFloat(1).putFloat(2).putFloat(0.5f)
            .putFloat(10).putFloat(0).putFloat(-1)
            .put(Arrays.copyOf(
                "stand01".getBytes(StandardCharsets.US_ASCII), 16))
            .put(new byte[] {1, 2, (byte)255, 7, 0, 0, 0, (byte)161});
        data.putInt(2).putFloat(0.25f).putFloat(0.5f).putInt(0)
            .putFloat(0.75f).putFloat(1).putInt(1);
        data.putInt(-1).putFloat(0).putFloat(0).putInt(1);
        data.putInt(0);
        return Arrays.copyOf(data.array(), data.position());
    }

    private static final int HEADER_SIZE = 68;
    private static final int FRAME_SIZE = 12 + 12 + 16 + 3 * 4;

    /**
    An MD2 file of three vertices and one frame, without skins, texture
    coordinates or triangles, whose OpenGL commands are a fan, then a strip,
    then the count of zero that ends them.
    */
    static byte[] fanThenStripModel()
    {
        int glCommandsSize = 4 + 3 * 12 + 4 + 3 * 12 + 4;
        int size = HEADER_SIZE + FRAME_SIZE + glCommandsSize;
        ByteBuffer data = ByteBuffer.allocate(size)
            .order(ByteOrder.LITTLE_ENDIAN);
        int[] header = {
            844121161,
            8,
            64,
            64,
            FRAME_SIZE,
            0,
            3,
            0,
            0,
            glCommandsSize / 4,
            1,
            HEADER_SIZE,
            HEADER_SIZE,
            HEADER_SIZE,
            HEADER_SIZE,
            HEADER_SIZE + FRAME_SIZE,
            size
        };
        for ( int value : header ) {
            data.putInt(value);
        }
        for ( int k = 0; k < 3; k++ ) {
            data.putFloat(HEADER_SIZE + 4 * k, 1);
        }
        data.position(HEADER_SIZE + FRAME_SIZE);
        for ( int count : new int[] {-3, 3, 0} ) {
            data.putInt(count);
            for ( int i = 0; i < Math.abs(count); i++ ) {
                data.putFloat(0).putFloat(0).putInt(i);
            }
        }
        return data.array();
    }

    private static Md2Mesh read(byte[] model, String texture)
        throws IOException
    {
        String path = tempDir() + "md2_" + Thread.currentThread().getId() +
            ".md2";
        Md2Mesh mesh = new Md2Mesh();

        try ( FileOutputStream out = new FileOutputStream(path) ) {
            out.write(model);
        }
        try {
            assertThat(new Md2Persistence().read(path, texture, mesh))
                .isTrue();
        }
        finally {
            removeFile(path);
        }
        return mesh;
    }

    @Test
    void given_sampleModel_when_reading_then_hasItsFramesAndCommands()
        throws Exception
    {
        // 1. Arrange
        Md2Mesh mesh = new Md2Mesh();

        // Action
        boolean read = new Md2Persistence().read(MD2_FOLDER + "samourai.md2",
            MD2_FOLDER + "samourai.jpg", mesh, 2.0);

        // Assert
        assertThat(read).isTrue();
        assertThat(mesh.getNumVertices()).isEqualTo(365);
        assertThat(mesh.getTexCoords()).hasSize(2 * 307);
        assertThat(mesh.getTriangles()).hasNumberOfRows(2 * 634);
        assertThat(mesh.getFrameVertices()).hasSize(198);
        assertThat(mesh.getFrameNames()).hasSize(198);
        assertThat(mesh.getGlCmdVertIndexStrip()).hasSize(32);
        assertThat(mesh.getGlCmdTexCoordsFan()).hasSize(208);
        assertThat(mesh.getSkins()).hasSize(1);
        assertThat(mesh.getSkins()[0]).isNotNull();
    }

    private static int verticesOf(List<int[]> commands)
    {
        return commands.stream().mapToInt(c -> c.length).sum();
    }

    @Test
    void given_sampleModel_when_readingMonitored_then_reportsEachFieldOnce()
        throws Exception
    {
        // 1. Arrange
        List<PersistenceEvent> events = new ArrayList<>();
        Md2Mesh mesh = new Md2Mesh();

        // Action
        try ( MonitoredPersistenceElement source =
            new MonitoredPersistenceElement(new FilePersistenceElement(
                new java.io.File(MD2_FOLDER + "samourai.md2")), events::add) ) {
            assertThat(new Md2Persistence().read(source, null, mesh))
                .isTrue();
        }

        // Assert
        Map<PersistenceDataType, Integer> reads =
            new EnumMap<>(PersistenceDataType.class);
        Map<String, Integer> labels = new java.util.TreeMap<>();
        for ( PersistenceEvent e : events ) {
            if ( e.operation() == PersistenceOperation.READ ) {
                reads.merge(e.dataType(), 1, Integer::sum);
            }
            else if ( e.operation() == PersistenceOperation.LABEL_START ) {
                labels.merge(e.labelName(), 1, Integer::sum);
            }
        }
        int commands = mesh.getGlCmdVertIndexStrip().size() +
            mesh.getGlCmdVertIndexFan().size();
        int commandVertices = verticesOf(mesh.getGlCmdVertIndexStrip()) +
            verticesOf(mesh.getGlCmdVertIndexFan());
        assertThat(commands + 3 * commandVertices + 1).isEqualTo(3583);
        assertThat(reads).containsExactlyInAnyOrderEntriesOf(Map.of(
            PersistenceDataType.INT32, 17 + commands + 1 + commandVertices,
            PersistenceDataType.INT16, 2 * 307,
            PersistenceDataType.UINT16, 2 * 634 * 3,
            PersistenceDataType.FLOAT32, 198 * 6 + 2 * commandVertices,
            PersistenceDataType.FIXED_ASCII_STRING, 198,
            PersistenceDataType.UINT8, 198 * 365 * 4));
        assertThat(labels).containsExactlyInAnyOrderEntriesOf(Map.ofEntries(
            Map.entry("header", 1), Map.entry("skinNames", 1),
            Map.entry("texCoords", 1), Map.entry("texCoord", 307),
            Map.entry("triangles", 1), Map.entry("triangle", 634),
            Map.entry("vertexIndices", 634),
            Map.entry("texCoordIndices", 634),
            Map.entry("frames", 1), Map.entry("frame", 198),
            Map.entry("scale", 198), Map.entry("translate", 198),
            Map.entry("name", 198), Map.entry("vertices", 198),
            Map.entry("vertex", 198 * 365), Map.entry("glCommands", 1),
            Map.entry("glCommand", commands + 1)));
        assertThat(events).filteredOn(e ->
            e.operation() == PersistenceOperation.SEEK).hasSize(6);
        assertThat(events).noneMatch(e -> e.error() != null ||
            e.operation() == PersistenceOperation.SKIP);
        PersistenceEvent last = events.get(events.size() - 1);
        assertThat(last.operation()).isEqualTo(PersistenceOperation.CLOSE);
        assertThat(last.offset()).isEqualTo(320236);
    }

    @Test
    void given_smallModel_when_readingMonitored_then_labelsNestEachPart()
        throws Exception
    {
        // 1. Arrange
        List<String> labels = new ArrayList<>();
        Map<Integer, Integer> depths = new java.util.HashMap<>();
        MonitoredPersistenceElement source = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(smallModel(1)), e -> {
                if ( e.operation() == PersistenceOperation.LABEL_START ) {
                    int depth = e.parentLabelId() < 0 ? 0 :
                        depths.get(e.parentLabelId()) + 1;
                    depths.put(e.labelId(), depth);
                    labels.add("  ".repeat(depth) + e.labelName() + ":" +
                        e.labelType() + "@" + e.offset());
                }
            });

        // Action
        new Md2Persistence().read(source, null, new Md2Mesh());

        // Assert
        assertThat(labels).containsExactly(
            "header:vsdk.toolkit.environment.geometry.surface.Md2Mesh@0",
            "skinNames:java.lang.String[]@68",
            "  skinName:java.lang.String@68",
            "texCoords:vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd[]@132",
            "  texCoord:vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd@132",
            "  texCoord:vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd@136",
            "triangles:int[][]@140",
            "  triangle:int[][]@140",
            "    vertexIndices:int[]@140",
            "    texCoordIndices:int[]@146",
            "frames:Md2Frame[]@152",
            "  frame:Md2Frame@152",
            "    scale:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd@152",
            "    translate:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd@164",
            "    name:java.lang.String@176",
            "    vertices:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd[]@192",
            "      vertex:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd@192",
            "      vertex:vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd@196",
            "glCommands:Md2GlCommand[]@200",
            "  glCommand:Md2GlCommand@200",
            "  glCommand:Md2GlCommand@228",
            "  glCommand:Md2GlCommand@244");
    }

    @Test
    void given_smallModel_when_reading_then_decodesEachPart()
        throws Exception
    {
        // 1. Arrange
        byte[] model = smallModel(1);

        // Action
        Md2Mesh mesh = read(model, "");

        // Assert
        assertThat(mesh.getSkinNames()).containsExactly("models/skin.pcx");
        assertThat(mesh.getTexCoords()).containsExactly(-0.25f, 0.5f, 1, 2);
        assertThat(mesh.getTriangles()).isDeepEqualTo(
            new int[][] {{0, 1, 65535}, {1, 0, 1}});
        assertThat(mesh.getFrameNames()).containsExactly("stand01");
        assertThat(mesh.getFrameVertices().get(0)).containsExactly(
            11, 4, 126.5f, 10, 0, -1);
        assertThat(mesh.getFrameNormalIndices().get(0))
            .containsExactly((short)7, (short)161);
        assertThat(mesh.getGlCmdTexCoordsStrip().get(0))
            .containsExactly(0.25f, 0.5f, 0.75f, 1);
        assertThat(mesh.getGlCmdVertIndexStrip().get(0)).containsExactly(0, 1);
        assertThat(mesh.getGlCmdVertIndexFan().get(0)).containsExactly(1);
        assertThat(mesh.getSkins()).hasSize(1);
        assertThat(mesh.getSkins()[0]).isNull();
    }

    @Test
    void given_modelWithoutSkins_when_readingAMissingTexture_then_usesATestPattern()
        throws Exception
    {
        // 1. Arrange
        byte[] model = smallModel(0);

        // Action
        Md2Mesh mesh = read(model, MD2_FOLDER + "missing.dds");

        // Assert
        assertThat(mesh.getSkinNames()).isEmpty();
        assertThat(mesh.getSkins()).hasSize(1);
        assertThat(mesh.getSkins()[0].getXSize()).isEqualTo(64);
    }

    @Test
    void given_otherFiles_when_reading_then_answersFalse() throws Exception
    {
        // 1. Arrange
        byte[] otherIdent = smallModel(1);
        otherIdent[0] = 'X';
        byte[] otherVersion = smallModel(1);
        otherVersion[4] = 7;
        String path = tempDir() + "md2_other_" +
            Thread.currentThread().getId() + ".md2";

        for ( byte[] model : new byte[][] {otherIdent, otherVersion} ) {
            try ( FileOutputStream out = new FileOutputStream(path) ) {
                out.write(model);
            }

            // Action
            boolean read;
            try {
                read = new Md2Persistence().read(path, "", new Md2Mesh(),
                    2.0);
            }
            finally {
                removeFile(path);
            }

            // Assert
            assertThat(read).isFalse();
        }
    }

    @Test
    void given_truncatedOrMissingFile_when_reading_then_throws()
    {
        // 1. Arrange
        byte[] model = smallModel(1);
        byte[] truncated = Arrays.copyOf(model, model.length - 6);

        // Action / Assert
        assertThatThrownBy(() -> read(truncated, ""))
            .isInstanceOf(IOException.class)
            .hasMessageContaining("ends before its data");
        assertThatThrownBy(() -> new Md2Persistence().read(
            MD2_FOLDER + "missing.md2", "", new Md2Mesh()))
            .isInstanceOf(IOException.class);
    }

    @Test
    void given_aFanThenAStrip_when_read_then_theOrderOfTheCommandsIsKept()
        throws Exception
    {
        // 1. Arrange
        Md2Mesh mesh = new Md2Mesh();

        // Action
        boolean read = new Md2Persistence().read(
            FilePersistenceElement.ofBytes(fanThenStripModel()), null, mesh);

        // Assert
        assertThat(read).isTrue();
        assertThat(mesh.getGlCmdIsStrip()).containsExactly(false, true);
        assertThat(mesh.getGlCmdVertIndexFan()).hasSize(1);
        assertThat(mesh.getGlCmdVertIndexStrip()).hasSize(1);
        assertThat(mesh.getGlCmdVertIndexStrip().get(0)).containsExactly(0, 1, 2);
    }
}
