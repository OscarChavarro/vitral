package vsdk.toolkit.io.geometry.max3ds;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceEvent;
import vsdk.toolkit.io.PersistenceOperation;
import vsdk.toolkit.media.image.Image;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;
import vsdk.toolkit.io.geometry.EnvironmentPersistence;

class Reader3dsTest
{
    private static final double EPSILON = 1.0e-6;
    private static final String GEOMETRY_FOLDER =
        vitralRepositoryRoot() + "/etc/geometry";

    @Test
    void given_boxFile_when_importing_then_addsOneMeshWithTwelveTriangles()
        throws Exception
    {
        // 1. Arrange
        SimpleScene scene = new SimpleScene();
        File file = new File(GEOMETRY_FOLDER, "box.3ds");

        // Action
        EnvironmentPersistence.importEnvironment(file, scene);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        TriangleMesh mesh = meshOf(scene, 0);
        assertThat(mesh.getNumVertices()).isEqualTo(26);
        assertThat(mesh.getNumTriangles()).isEqualTo(12);
        assertThat(mesh.getMaterials()).isNull();
        double[] minMax = mesh.getMinMax();
        assertThat(minMax[0]).isCloseTo(-11.053442, within(1.0e-5));
        assertThat(minMax[5]).isCloseTo(8.076481, within(1.0e-5));
        assertThat(mesh.getVertexUvs()[0]).isEqualTo(1.0);
    }

    @Test
    void given_meshWithMaterials_when_importing_then_ordersTrianglesByMaterial()
        throws Exception
    {
        // 1. Arrange
        byte[] file = main(mesh(
            material("red", "TRIVIAL.JPG"),
            objectBlock("quad", vertices(4), uvs(4),
                triangles(new int[] {0, 1, 2, 0, 2, 3},
                    mapping("ghost", 0), mapping("red", 1)))));
        SimpleScene scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(file),
            GEOMETRY_FOLDER, "quad.3ds", scene);

        // Assert
        TriangleMesh mesh = meshOf(scene, 0);
        assertThat(mesh.getTriangleIndexes())
            .containsExactly(0, 1, 2, 0, 2, 3);
        assertThat(mesh.getVertexUvs()).containsExactly(
            0, 0.5, 1, 1.5, 2, 2.5, 3, 3.5);
        assertThat(mesh.getMaterialRanges())
            .isEqualTo(new int[][] {{1, 0}, {2, 1}});
        assertThat(mesh.getTextureRanges())
            .isEqualTo(new int[][] {{1, 0}, {2, 2}});

        SimpleMaterial ghost = mesh.getMaterials()[0];
        assertThat(ghost.getDiffuse().g()).isCloseTo(0.9, within(EPSILON));

        SimpleMaterial red = mesh.getMaterials()[1];
        assertThat(red.getName()).isEqualTo("red");
        assertThat(red.getAmbient().r()).isCloseTo(1.0, within(EPSILON));
        assertThat(red.getAmbient().g()).isCloseTo(0.0, within(EPSILON));
        assertThat(red.getDiffuse().b()).isCloseTo(0.25, within(EPSILON));
        assertThat(red.getSpecular().r()).isCloseTo(0.0, within(EPSILON));
        assertThat(red.getPhongExponent()).isEqualTo(40.0);
        assertThat(red.getOpacity()).isCloseTo(0.0, within(EPSILON));
        assertThat(red.isDoubleSided()).isTrue();

        Image[] textures = mesh.getTextures();
        assertThat(textures[0]).isNull();
        assertThat(textures[1].getXSize()).isGreaterThan(0);
    }

    @Test
    void given_textureThatIsMissing_when_importing_then_usesATestPattern()
        throws Exception
    {
        // 1. Arrange
        byte[] file = main(mesh(
            material("stone", "MISSING.DDS"),
            objectBlock("triangle", vertices(3), uvs(3),
                triangles(new int[] {0, 1, 2}, mapping("stone", 0)))));
        SimpleScene scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(file),
            GEOMETRY_FOLDER, "stone.3ds", scene);

        // Assert
        Image texture = meshOf(scene, 0).getTextures()[0];
        assertThat(texture.getXSize()).isEqualTo(64);
        assertThat(texture.getYSize()).isEqualTo(64);
    }

    @Test
    void given_twoFiles_when_theSecondHasNoUvs_then_itsUvsAreZero()
        throws Exception
    {
        // 1. Arrange
        byte[] withUvs = main(mesh(objectBlock("a", vertices(3), uvs(3),
            triangles(new int[] {0, 1, 2}))));
        byte[] withoutUvs = main(mesh(objectBlock("b", vertices(3),
            triangles(new int[] {0, 1, 2}))));
        SimpleScene scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(withUvs),
            GEOMETRY_FOLDER, "a.3ds", scene);
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(withoutUvs),
            GEOMETRY_FOLDER, "b.3ds", scene);

        // Assert
        assertThat(meshOf(scene, 0).getVertexUvs()[2]).isEqualTo(1.0);
        assertThat(meshOf(scene, 1).getVertexUvs())
            .containsOnly(0.0).hasSize(6);
    }

    @Test
    void given_chunksThatAreNotGeometry_when_importing_then_skipsThem()
        throws Exception
    {
        // 1. Arrange
        byte[] file = main(
            chunk(0x0002, word(3)),
            mesh(chunk(0x2100, chunk(0x0011, new byte[] {1, 2, 3})),
                objectBlockOf("light", chunk(0x4600, floats(1, 2, 3))),
                objectBlock("quad", chunk(0x4111, word(0)), vertices(3),
                    triangles(new int[] {0, 1, 2}, chunk(0x4150, word(1))))),
            chunk(0xB000, new byte[10]));
        SimpleScene scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(file),
            GEOMETRY_FOLDER, "other.3ds", scene);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
        assertThat(meshOf(scene, 0).getNumTriangles()).isEqualTo(1);
    }

    @Test
    void given_fileShorterThanItsLength_when_importing_then_readsWhatItHas()
        throws Exception
    {
        // 1. Arrange
        byte[] file = main(mesh(objectBlock("a", vertices(3),
            triangles(new int[] {0, 1, 2}))));
        ByteBuffer.wrap(file).order(ByteOrder.LITTLE_ENDIAN)
            .putInt(2, file.length + 100);
        SimpleScene scene = new SimpleScene();

        // Action
        Reader3ds.importEnvironment(FilePersistenceElement.ofBytes(file),
            GEOMETRY_FOLDER, "short.3ds", scene);

        // Assert
        assertThat(scene.getSimpleBodies()).hasSize(1);
    }

    @Test
    void given_otherFormat_when_importing_then_throws()
    {
        // 1. Arrange
        byte[] file = chunk(0x1234, word(0));

        // Action / Assert
        assertThatThrownBy(() -> Reader3ds.importEnvironment(
            FilePersistenceElement.ofBytes(file), GEOMETRY_FOLDER, "other.bin",
            new SimpleScene()))
            .isInstanceOf(IOException.class)
            .hasMessageContaining("other.bin");
    }

    @Test
    void given_mappingOfAMissingTriangle_when_importing_then_throws()
    {
        // 1. Arrange
        byte[] file = main(mesh(objectBlock("a", vertices(3),
            triangles(new int[] {0, 1, 2}, mapping("red", 0, 5)))));

        // Action / Assert
        assertThatThrownBy(() -> Reader3ds.importEnvironment(
            FilePersistenceElement.ofBytes(file), GEOMETRY_FOLDER, "bad.3ds",
            new SimpleScene()))
            .isInstanceOf(IOException.class)
            .hasMessageContaining("triangle 5");
    }

    @Test
    void given_sampleFile_when_importingASequentialElement_then_matchesTheFile()
        throws Exception
    {
        // 1. Arrange
        File file = new File(GEOMETRY_FOLDER, "f17.3ds");
        SimpleScene fromFile = new SimpleScene();
        SimpleScene fromStream = new SimpleScene();

        // Action
        EnvironmentPersistence.importEnvironment(file, fromFile);
        try ( FilePersistenceElement sequential = new FilePersistenceElement(
            new ByteArrayInputStream(Files.readAllBytes(file.toPath()))) ) {
            assertThat(sequential.isSeekable()).isFalse();
            Reader3ds.importEnvironment(sequential, GEOMETRY_FOLDER,
                "f17.3ds", fromStream);
        }

        // Assert
        assertThat(meshOf(fromStream, 0).getVertexPositions())
            .containsExactly(meshOf(fromFile, 0).getVertexPositions());
        assertThat(meshOf(fromStream, 0).getNumTriangles()).isEqualTo(76);
    }

    @Test
    void given_sampleFile_when_readingMonitored_then_labelsEachElement()
        throws Exception
    {
        // 1. Arrange
        List<PersistenceEvent> events = new ArrayList<>();
        SimpleScene scene = new SimpleScene();

        // Action
        try ( MonitoredPersistenceElement source =
            new MonitoredPersistenceElement(new FilePersistenceElement(
                new File(GEOMETRY_FOLDER, "cow.3ds")), events::add) ) {
            Reader3ds.read(source, "cow.3ds", null, scene);
        }

        // Assert
        Map<String, Integer> labels = new TreeMap<>();
        for ( PersistenceEvent e : events ) {
            if ( e.operation() == PersistenceOperation.LABEL_START ) {
                labels.merge(e.labelName(), 1, Integer::sum);
            }
        }
        assertThat(scene.getSimpleBodies()).hasSize(6);
        assertThat(scene.getSimpleBodies()).extracting(SimpleBody::getName)
            .containsExactly("objhide", "objutter", "objhoofs", "objface",
                "objhorns", "objtail");
        assertThat(labels).containsEntry("scene", 1)
            .containsEntry("editor", 1).containsEntry("material", 7)
            .containsEntry("object", 6).containsEntry("triangleMesh", 6)
            .containsEntry("vertices", 6).containsEntry("vertex", 3100)
            .containsEntry("faces", 6).containsEntry("face", 5804)
            .containsEntry("materialMapping", 7)
            .doesNotContainKey("texCoords");
        assertThat(events).anyMatch(e ->
            e.operation() == PersistenceOperation.SKIP);
        assertThat(events).noneMatch(e -> e.error() != null);
        PersistenceEvent last = events.get(events.size() - 1);
        assertThat(last.operation()).isEqualTo(PersistenceOperation.CLOSE);
        assertThat(last.offset()).isEqualTo(121492);
    }

    @Test
    void given_smallFile_when_readingMonitored_then_labelsNestEachChunk()
        throws Exception
    {
        // 1. Arrange
        List<String> labels = new ArrayList<>();
        Map<Integer, Integer> depths = new HashMap<>();
        byte[] file = main(mesh(
            chunk(0x2100, word(1)),
            objectBlock("a", vertices(1), triangles(new int[] {0, 0, 0},
                mapping("red", 0)))));
        MonitoredPersistenceElement source = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(file), e -> {
                if ( e.operation() == PersistenceOperation.LABEL_START ) {
                    int depth = e.parentLabelId() < 0 ? 0 :
                        depths.get(e.parentLabelId()) + 1;
                    depths.put(e.labelId(), depth);
                    String type = e.labelType();
                    labels.add("  ".repeat(depth) + e.labelName() + ":" +
                        type.substring(type.lastIndexOf('.') + 1) + "@" +
                        e.offset());
                }
            });

        // Action
        Reader3ds.read(source, "small.3ds", null, new SimpleScene());

        // Assert
        assertThat(labels).containsExactly(
            "chunk:_Reader3dsChunk@0",
            "  header:_Reader3dsChunk@0",
            "  scene:SimpleScene@6",
            "    chunk:_Reader3dsChunk@6",
            "      header:_Reader3dsChunk@6",
            "      editor:SimpleScene@12",
            "        chunk:_Reader3dsChunk@12",
            "          header:_Reader3dsChunk@12",
            "        chunk:_Reader3dsChunk@20",
            "          header:_Reader3dsChunk@20",
            "          object:SimpleBody@26",
            "            chunk:_Reader3dsChunk@28",
            "              header:_Reader3dsChunk@28",
            "              triangleMesh:TriangleMesh@34",
            "                chunk:_Reader3dsChunk@34",
            "                  header:_Reader3dsChunk@34",
            "                  vertices:Vector3Dd[]@40",
            "                    vertex:Vector3Dd@42",
            "                chunk:_Reader3dsChunk@54",
            "                  header:_Reader3dsChunk@54",
            "                  faces:int[][]@60",
            "                    face:int[]@62",
            "                    chunk:_Reader3dsChunk@70",
            "                      header:_Reader3dsChunk@70",
            "                      materialMapping:" +
                "_Reader3dsMaterialMapping@76");
    }

    //= 3DS file building =================================================

    private static TriangleMesh meshOf(SimpleScene scene, int body)
    {
        return (TriangleMesh)scene.getSimpleBodies().get(body).getGeometry();
    }

    private static byte[] chunk(int id, byte[]... parts)
    {
        ByteArrayOutputStream content = new ByteArrayOutputStream();
        for ( byte[] part : parts ) {
            content.writeBytes(part);
        }
        ByteBuffer chunk = ByteBuffer.allocate(6 + content.size())
            .order(ByteOrder.LITTLE_ENDIAN);
        chunk.putShort((short)id).putInt(6 + content.size())
            .put(content.toByteArray());
        return chunk.array();
    }

    private static byte[] word(int value)
    {
        return ByteBuffer.allocate(2).order(ByteOrder.LITTLE_ENDIAN)
            .putShort((short)value).array();
    }

    private static byte[] floats(double... values)
    {
        ByteBuffer buffer = ByteBuffer.allocate(4 * values.length)
            .order(ByteOrder.LITTLE_ENDIAN);
        for ( double value : values ) {
            buffer.putFloat((float)value);
        }
        return buffer.array();
    }

    private static byte[] string(String text)
    {
        return (text + "\0").getBytes(StandardCharsets.US_ASCII);
    }

    private static byte[] main(byte[]... chunks)
    {
        return chunk(0x4D4D, chunks);
    }

    private static byte[] mesh(byte[]... chunks)
    {
        return chunk(0x3D3D, chunks);
    }

    /** An object block with a triangle mesh made of the chunks. */
    private static byte[] objectBlock(String name, byte[]... chunks)
    {
        return chunk(0x4000, string(name), chunk(0x4100, chunks));
    }

    private static byte[] objectBlockOf(String name, byte[] chunk)
    {
        return chunk(0x4000, string(name), chunk);
    }

    /** Vertex i is at (i, 2i, 0). */
    private static byte[] vertices(int count)
    {
        double[] values = new double[3 * count];
        for ( int i = 0; i < count; i++ ) {
            values[3 * i] = i;
            values[3 * i + 1] = 2 * i;
        }
        return chunk(0x4110, word(count), floats(values));
    }

    /** Vertex i has the coordinates (i, i + 0.5). */
    private static byte[] uvs(int count)
    {
        double[] values = new double[2 * count];
        for ( int i = 0; i < count; i++ ) {
            values[2 * i] = i;
            values[2 * i + 1] = i + 0.5;
        }
        return chunk(0x4140, word(count), floats(values));
    }

    private static byte[] triangles(int[] indexes, byte[]... subChunks)
    {
        ByteArrayOutputStream faces = new ByteArrayOutputStream();
        faces.writeBytes(word(indexes.length / 3));
        for ( int i = 0; i < indexes.length; i += 3 ) {
            faces.writeBytes(word(indexes[i]));
            faces.writeBytes(word(indexes[i + 1]));
            faces.writeBytes(word(indexes[i + 2]));
            faces.writeBytes(word(7));
        }
        ByteArrayOutputStream all = new ByteArrayOutputStream();
        all.writeBytes(faces.toByteArray());
        for ( byte[] subChunk : subChunks ) {
            all.writeBytes(subChunk);
        }
        return chunk(0x4120, all.toByteArray());
    }

    private static byte[] mapping(String material, int... triangles)
    {
        ByteArrayOutputStream content = new ByteArrayOutputStream();
        content.writeBytes(string(material));
        content.writeBytes(word(triangles.length));
        for ( int triangle : triangles ) {
            content.writeBytes(word(triangle));
        }
        return chunk(0x4130, content.toByteArray());
    }

    private static byte[] percentage(int id, int value)
    {
        return chunk(id, chunk(0x0030, word(value)));
    }

    /**
    Ambient as bytes, diffuse as floats, specular without a color, shininess
    40, transparency over 100 %, two sided, a texture map, a bump map and a
    second texture map.
    */
    private static byte[] material(String name, String texture)
    {
        return chunk(0xAFFF,
            chunk(0xA000, string(name)),
            chunk(0xA010, chunk(0x0011, new byte[] {(byte)255, 0, 0})),
            chunk(0xA020, chunk(0x0010, floats(0.5, 0.5, 0.25))),
            chunk(0xA030),
            percentage(0xA040, 40),
            percentage(0xA050, 150),
            chunk(0xA081),
            chunk(0xA200, chunk(0x0030, word(100)),
                chunk(0xA300, string(texture))),
            chunk(0xA230, chunk(0xA300, string("BUMP.JPG"))),
            chunk(0xA33A, chunk(0xA300, string("SECOND.JPG"))),
            chunk(0xA087, floats(1)));
    }
}
