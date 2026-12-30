package vsdk.toolkit.io.geometry.mgf;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

/**
What the MGF reader does with wrong input, and the entity forms that the
specification tests (MgfReaderSpecificationTest) do not use: the status of
each wrong line, faces that are skipped, contexts without a name, rotations,
nested mirrors, objects left open and included files.
*/
class MgfReaderErrorsTest
{
    // Named contexts for the wrong lines: three vertices of a triangle, one that
    // makes a crossed quadrilateral, two with and without normal, a color, a material
    private static final String CONTEXTS =
        "v a =\n p 0 0 0\nv b =\n p 1 0 0\nv c =\n p 0 1 0\nv d =\n p 2 3 0\n" +
        "v z =\n p 0 0 0\n n 0 0 1\nv y =\n p 0 0 1\n" +
        "c r =\n cxy .6 .3\nm m =\n";

    private static final int[][] PLANES = { { 0, 1 }, { 1, 2 }, { 2, 0 } };

    private static class FilesInMemory extends MgfIncludeResolver
    {
        @Override
        public PersistenceElement open(String name)
        {
            String text = name.equals("good.mgf") ? "f a b c\n" : (name.equals("bad.mgf") ? "p 1\n" :
                (name.equals("close.mgf") ? "xf\n" : null));
            return text == null ? null : ofText(text);
        }
    }

    private static PersistenceElement ofText(String text)
    {
        return FilePersistenceElement.ofBytes(text.getBytes(StandardCharsets.ISO_8859_1));
    }

    private static int statusOf(String text, MgfSceneRecord record, MgfReaderConfiguration configuration)
    {
        return MgfReader.read(ofText(text), "scene.mgf", new FilesInMemory(), configuration, record);
    }

    private static int statusOf(String text, MgfSceneRecord record)
    {
        return statusOf(text, record, new MgfReaderConfiguration());
    }

    private static MgfSceneRecord read(String text)
    {
        MgfSceneRecord scene = new MgfSceneRecord();
        assertThat(statusOf(text, scene)).isEqualTo(MgfError.MGF_OK);
        return scene;
    }

    private static void expectPoint(Vector3Dd p, double x, double y, double z)
    {
        assertThat(p.x()).isCloseTo(x, within(1e-9));
        assertThat(p.y()).isCloseTo(y, within(1e-9));
        assertThat(p.z()).isCloseTo(z, within(1e-9));
    }

    /** A face with the given corners on the plane of two axes (0: x, 1: y, 2: z), right handed */
    private static String polygonOn(int first, int second, double[][] corners)
    {
        StringBuilder text = new StringBuilder();
        StringBuilder face = new StringBuilder("f");
        for ( int i = 0; i < corners.length; i++ ) {
            double[] p = { 1.0, 1.0, 1.0 };
            p[first] = corners[i][0];
            p[second] = corners[i][1];
            text.append("v q" + i + " =\n p " + p[0] + " " + p[1] + " " + p[2] + "\n");
            face.append(" q" + i);
        }
        return text.toString() + face + "\n";
    }

    // Each wrong line stops the reading with its error
    @Test
    void WrongLinesGiveTheirError()
    {
        Object[][] cases = {
            { "c c1 = c2 c3", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "cxy .3", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "cspec 400 700 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "cct", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "cmix 1 r", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "cmix 1 r 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "c r x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "cxy a .3", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "cspec a 700 1 2", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "cspec 400 700 1 x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "cct x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "cmix x r 1 r", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "cmix 1 r x r", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "c 1a", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "cspec 700 400 1 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "cspec 400 700 0 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "cct 10", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "cmix 0 r 0 r", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "c nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "c r = nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "cmix 1 nope 1 r", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "cmix 1 r 1 nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "m m1 = m2 m3", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "rd", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "td .1 .2", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "rs .5", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "ir 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "sides", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "m m x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "ed x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "rs x 0", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "rs .1 x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "ir x 0", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "sides x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "m 1a", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "rd 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "ed -1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "rs 2 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "rs .1 -1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "ir 0 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "sides 3", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "m nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "m m = nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "v v1 = v2 v3", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "p 1 2", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "n 0 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "v a x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "p 1 2 x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "n x 0 1", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "v 1a", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "v nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "v a = nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "f a b nope", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "sph z", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "cyl z 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "cone z 1 y", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "torus z 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "ring z 1", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "prism a b c", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "sph z x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "cone z x y 1", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "torus z x 2", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "ring z x 2", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "prism a b c x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "sph z 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "cone z 0 y 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "cone z 1 y -1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "cone z 1 z 1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "torus y 1 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "torus z 2 1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "ring y 1 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "ring z -1 2", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "prism a b c 0", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "prism a a a 1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "prism a b c d 1", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "sph nope 1", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "cone z 1 nope 1", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "torus nope 1 2", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "ring nope 1 2", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "prism a b nope 1", MgfError.MGF_ERROR_UNDEFINED_REFERENCE },
            { "o x y", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "xf -t 1 0 0 -a", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "i", MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
            { "o 1a", MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
            { "o", MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE },
            { "xf", MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE },
            { "i close.mgf -t 1 0 0", MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE },
            { "xf -a 2 -a 2 -a 2 -a 2 -a 2 -a 2 -a 2 -a 2 -a 2", MgfError.MGF_ERROR_OUT_OF_MEMORY },
            { "xf t", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -t 1 0", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -t 1 0 x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -rx", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -ry a", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -rz", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -rq 1", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -s", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -s 0", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -mxx", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -myy", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -mzz", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -mq", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -i x", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "xf -q", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "i good.mgf -q", MgfError.MGF_ERROR_ARGUMENT_TYPE },
            { "i nope.mgf", MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE },
            { "i bad.mgf", MgfError.MGF_ERROR_IN_INCLUDED_FILE },
            { "xf -a 2 -t 1 0 0\ni close.mgf", MgfError.MGF_ERROR_IN_INCLUDED_FILE }
        };
        assertThat(statusOf(CONTEXTS, new MgfSceneRecord())).isEqualTo(MgfError.MGF_OK);
        for ( Object[] each : cases ) {
            assertThat(statusOf(CONTEXTS + each[0] + "\nf a b c\n", new MgfSceneRecord())).as(each[0].toString())
                .isEqualTo(each[1]);
        }
    }

    @Test
    void SourceThatCanNotBeOpened()
    {
        MgfSceneRecord scene = new MgfSceneRecord();
        assertThat(MgfReader.read(null, "missing.mgf", null, new MgfReaderConfiguration(), scene))
            .isEqualTo(MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE);
        // An include without a resolver
        assertThat(MgfReader.read(ofText("i good.mgf\n"), "scene.mgf", null, new MgfReaderConfiguration(), scene))
            .isEqualTo(MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE);
    }

    // Faces that can not be made are left out and the reading goes on
    @Test
    void UnusableFacesAreSkipped()
    {
        String many = "f" + " a".repeat(101);
        MgfSceneRecord scene = read(CONTEXTS + "v e =\n p 2 0 0\n" +
            "f a b\n" + many + "\nf a b e\nf a b c\n");
        assertThat(scene.faces).hasSize(1);
        expectPoint(scene.faces.get(0).points.get(2), 0.0, 1.0, 0.0);
    }

    // A convex quadrilateral stays whole on any plane; a concave one is split
    @Test
    void Quadrilaterals()
    {
        double[][] square = { { 0, 0 }, { 2, 0 }, { 2, 1 }, { 0, 1 } };
        double[][] arrow = { { 0, 0 }, { 2, 0 }, { 0.5, 0.5 }, { 0, 2 } };
        for ( int[] plane : PLANES ) {
            int up = 3 - plane[0] - plane[1];
            MgfSceneRecord convex = read(polygonOn(plane[0], plane[1], square));
            assertThat(convex.faces).hasSize(1);
            assertThat(convex.faces.get(0).points).hasSize(4);
            assertThat(convex.totalArea()).isCloseTo(2.0, within(1e-9));
            MgfSceneRecord concave = read(polygonOn(plane[0], plane[1], arrow));
            assertThat(concave.faces).hasSize(2);
            assertThat(concave.totalArea()).isCloseTo(1.0, within(1e-9));
            for ( MgfFaceRecord face : concave.faces ) {
                assertThat(face.points).hasSize(3);
                expectPoint(concave.faceNormal(face), up == 0 ? 1.0 : 0.0, up == 1 ? 1.0 : 0.0, up == 2 ? 1.0 : 0.0);
            }
        }
    }

    // A comb: its notches must stay out of the triangles
    @Test
    void PolygonWithNotchesKeepsItsArea()
    {
        double[][] comb = { { 0, 0 }, { 5, 0 }, { 5, 3 }, { 4, 3 }, { 4, 1 }, { 3, 1 }, { 3, 3 },
            { 2, 3 }, { 2, 1 }, { 1, 1 }, { 1, 3 }, { 0, 3 } };
        double[][] star = { { 0, 0 }, { 3, 1 }, { 6, -1 }, { 4, 2 }, { 7, 5 }, { 3, 4 }, { 1, 7 }, { 1.5, 3 } };
        for ( int[] plane : PLANES ) {
            assertThat(read(polygonOn(plane[0], plane[1], comb)).totalArea()).isCloseTo(11.0, within(1e-9));
            double twice = 0.0;
            for ( int i = 0; i < star.length; i++ ) {
                double[] next = star[(i + 1) % star.length];
                twice += star[i][0] * next[1] - next[0] * star[i][1];
            }
            assertThat(read(polygonOn(plane[0], plane[1], star)).totalArea()).isCloseTo(0.5 * twice, within(1e-9));
        }
    }

    // v, c and m without a name select contexts of their own: the named ones keep their values
    @Test
    void ContextsWithoutAName()
    {
        MgfSceneRecord scene = read(CONTEXTS +
            "v c\nv\n p 7 8 9\n" +
            "c\nm m\n rd .3\nm\n rd .9\nm m\nf a b c\n");
        assertThat(scene.faces).hasSize(1);
        expectPoint(scene.faces.get(0).points.get(2), 0.0, 1.0, 0.0);
        assertThat(scene.materials).isNotEmpty();
        assertThat(MgfReaderTestSupport.gray(scene.materials.get(scene.materials.size() - 1).reflectionDiffuse))
            .isCloseTo(0.3, within(1e-3));
    }

    // xf -rx -ry: rotations by the right hand rule, -my, and a mirror inside another one
    @Test
    void RotationsAndMirrors()
    {
        MgfSceneRecord scene = read(CONTEXTS +
            "xf -rx 90\nf a b c\nxf\n" +
            "xf -ry 90\nf a b c\nxf\n" +
            "xf -my\nf a b c\nxf\n" +
            "xf -my\nxf -mx -t 5 0 0\nf a b c\nxf\nxf\n");
        assertThat(scene.faces).hasSize(4);
        expectPoint(scene.faces.get(0).points.get(1), 1.0, 0.0, 0.0);
        expectPoint(scene.faces.get(0).points.get(2), 0.0, 0.0, 1.0);
        expectPoint(scene.faces.get(1).points.get(1), 0.0, 0.0, -1.0);
        expectPoint(scene.faces.get(1).points.get(2), 0.0, 1.0, 0.0);
        expectPoint(scene.faces.get(2).points.get(2), 0.0, -1.0, 0.0);
        assertThat(scene.faces.get(2).reversed).isTrue();
        // Two mirrors give back the orientation
        expectPoint(scene.faces.get(3).points.get(1), 4.0, 0.0, 0.0);
        expectPoint(scene.faces.get(3).points.get(2), 5.0, -1.0, 0.0);
        assertThat(scene.faces.get(3).reversed).isFalse();
    }

    // Objects deeper than the builder accepts are reported; the faces are read
    @Test
    void ObjectsNestedTooDeep()
    {
        MgfSceneRecord scene = read(CONTEXTS + "o deep\n".repeat(101) + "f a b c\n" + "o\n".repeat(101));
        assertThat(scene.openedObjects).isEqualTo(101);
        assertThat(scene.closedObjects).isEqualTo(101);
        assertThat(scene.faces).hasSize(1);
    }

    @Test
    void ObjectsLeftOpenAreClosedAtTheEnd()
    {
        MgfSceneRecord scene = read(CONTEXTS + "o outer\no inner\nf a b c\n");
        assertThat(scene.openedObjects).isEqualTo(2);
        assertThat(scene.closedObjects).isEqualTo(2);
        assertThat(scene.keptSurfaces).isEqualTo(1);
    }

    // The walls of a prism take the normals of the vertices of its base, also when it is turned inwards
    @Test
    void PrismWithNormals()
    {
        String base =
            "v p0 =\n p 0 0 0\n n -1 -1 0\nv p1 =\n p 1 0 0\n n 1 -1 0\n" +
            "v p2 =\n p 1 1 0\n n 1 1 0\nv p3 =\n p 0 1 0\n n -1 1 0\n";
        String[] lengths = { "1", "-1" };
        for ( String length : lengths ) {
            MgfSceneRecord scene = read(base + "prism p0 p1 p2 p3 " + length + "\n");
            assertThat(scene.totalArea()).isCloseTo(6.0, within(1e-9));
            int walls = 0;
            for ( MgfFaceRecord face : scene.faces ) {
                if ( Math.abs(scene.faceNormal(face).z()) > 0.5 ) {
                    continue;
                }
                walls++;
                for ( int k = 0; k < face.points.size(); k++ ) {
                    assertThat(face.hasNormal.get(k)).isTrue();
                    expectPoint(face.normals.get(k), (face.points.get(k).x() > 0.5 ? 1.0 : -1.0) / Math.sqrt(2.0),
                        (face.points.get(k).y() > 0.5 ? 1.0 : -1.0) / Math.sqrt(2.0), 0.0);
                }
            }
            assertThat(walls).isEqualTo(4);
        }
    }

    // cspec with samples closer than the ones the color keeps: they are averaged
    @Test
    void FineSpectrumIsFiltered()
    {
        StringBuilder samples = new StringBuilder(" cspec 380 780");
        for ( int i = 0; i <= 100; i++ ) {
            samples.append(i % 2 == 0 ? " .5" : " 1.5");
        }
        MgfSceneRecord scene = read(CONTEXTS +
            "m fine =\n c\n" + samples + "\n rd .4\nf a b c\n" +
            "m flat =\n c\n cspec 380 780 1 1\n rd .4\nf a b c\n");
        assertThat(scene.materials).hasSize(2);
        for ( int i = 0; i < 3; i++ ) {
            assertThat(scene.materials.get(0).reflectionDiffuse[i])
                .isCloseTo(scene.materials.get(1).reflectionDiffuse[i], within(1e-2));
        }
    }

    // cmix of a chromaticity with a spectrum: the chromaticity needs a spectrum first
    @Test
    void ChromaticityMixedWithASpectrum()
    {
        MgfSceneRecord scene = read(CONTEXTS +
            "c green =\n cxy .3 .5\n" +
            "c flat =\n cspec 380 780 1 1\n" +
            "m only =\n c\n cmix 1 green 0 flat\n rd .4\nf a b c\n" +
            "m half =\n c\n cmix .5 green .5 flat\n rd .4\nf a b c\n" +
            "m none =\n c flat\n rd .4\nf a b c\n");
        assertThat(scene.materials).hasSize(3);
        double[] only = scene.materials.get(0).reflectionDiffuse;
        double[] half = scene.materials.get(1).reflectionDiffuse;
        double[] none = scene.materials.get(2).reflectionDiffuse;
        assertThat(only[1]).isGreaterThan(only[0]);
        assertThat(only[1]).isGreaterThan(only[2]);
        // The green of the mix is between the ones of its colors
        assertThat(half[1]).isLessThan(only[1]);
        assertThat(half[1]).isGreaterThan(none[1]);
    }

    @Test
    void SampleSumOfASpectrum()
    {
        MgfColor color = new MgfColor();
        assertThat(color.setBlackBodyTemperatureInKelvin(3000.0)).isEqualTo(MgfError.MGF_OK);
        long sum = 0;
        for ( int i = 0; i < MgfColor.NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
            sum += color.getSample(i);
        }
        assertThat(color.getSampleSum()).isEqualTo(sum);
    }

    // The transmittance is scaled below 1, as the reflectance is
    @Test
    void ConverterCorrectsWhatIsNotPhysical()
    {
        MgfSceneRecord scene = read(CONTEXTS +
            "m glass =\n c\n td .9\n ts .3 0\nf a b c\n" +
            "m dark =\n c\n cxy 1 0\n rd .5\nf a b c\n");
        assertThat(scene.materials).hasSize(2);
        MgfMaterialConverter converter = new MgfMaterialConverter();
        StringBuilder warnings = new StringBuilder();
        PhongMaterial material = converter.convert(
            new MgfMaterialDefinition("glass", scene.materials.get(0).mgf, false),
            message -> warnings.append(message).append("\n"));
        assertThat(warnings.toString()).isEqualTo("invalid material specification: total transmittance shall be < 1\n");
        ColorRgb diffuse = material.getTransmission().getDiffuse();
        ColorRgb specular = material.getTransmission().getNonDiffuse();
        assertThat(diffuse.g() + specular.g()).isCloseTo(1.0, within(1e-3));
        assertThat(diffuse.g()).isCloseTo(3.0 * specular.g(), within(1e-6));

        // A color without luminance can not have the reflectance asked for
        warnings.setLength(0);
        material = converter.convert(new MgfMaterialDefinition("dark", scene.materials.get(1).mgf, false),
            message -> warnings.append(message).append("\n"));
        assertThat(warnings.toString()).contains("invalid color specification (Y<=0) ... setting to black\n");
        assertThat(material.getReflection()).isNull();
    }

    @Test
    void ConfigurationOfTheInitialMaterialAndSides()
    {
        MgfReaderConfiguration configuration = new MgfReaderConfiguration();
        configuration.setInitialMaterial("base", true);
        assertThat(statusOf(CONTEXTS + "m\nf a b c\n", new MgfSceneRecord(), configuration)).isEqualTo(MgfError.MGF_OK);
        assertThat(configuration.getInitialMaterialName()).isEqualTo("base");
        assertThat(configuration.isInitialMaterialSided()).isTrue();

        MgfReaderConfiguration single = new MgfReaderConfiguration();
        single.setSingleSided(true);
        MgfSceneRecord scene = new MgfSceneRecord();
        assertThat(statusOf(CONTEXTS + "m two =\n sides 2\n c\n rd .5\nf a b c\n", scene, single))
            .isEqualTo(MgfError.MGF_OK);
        assertThat(scene.materials).hasSize(1);
        assertThat(scene.materials.get(0).sided).isTrue();
    }

    // Included files are found beside the one that includes them
    @Test
    void IncludesFromFiles(@TempDir Path folder) throws IOException
    {
        Path part = folder.resolve("part.mgf");
        Files.write(part, "v a =\n p 0 0 0\nv b =\n p 1 0 0\nv c =\n p 0 1 0\nf a b c\n"
            .getBytes(StandardCharsets.ISO_8859_1));
        MgfFileIncludeResolver files = new MgfFileIncludeResolver();
        String main = folder + "/main.mgf";
        MgfSceneRecord scene = new MgfSceneRecord();
        int found = MgfReader.read(ofText("i part.mgf\n"), main, files, new MgfReaderConfiguration(), scene);
        Files.delete(part);
        int missing = MgfReader.read(ofText("i part.mgf\n"), main, files, new MgfReaderConfiguration(), new MgfSceneRecord());

        assertThat(found).isEqualTo(MgfError.MGF_OK);
        assertThat(scene.faces).hasSize(1);
        assertThat(missing).isEqualTo(MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE);

        // A gzip file is read inflated
        try ( PersistenceElement compressed =
            files.open(new File(vitralRepositoryRoot() + "/etc/geometry/vrml/earth.wrl.gz").getPath()) ) {
            byte[] first = new byte[1];
            compressed.readBytes(first, 0, first.length);
            assertThat(first[0]).isEqualTo((byte)'#');
        }
    }
}
