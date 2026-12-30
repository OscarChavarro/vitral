package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.PhongMaterial;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Unit tests of the MGF reader against the MGF specification
(doc/references/mgfFileFormatSpecs/). They cover what the specification
defines, also what RenderPark's scenes, where the reader comes from, do not
use: prism, cct, cspec, cmix, td, ts, ir, sides, ies, the vertex and
material templates, xf -mx/-mz/-i, includes and the face rules. Each test
checks the rule of one entity page, not the reader's exact numbers:
RenderPark's trace gate (rpkCpp doc/mgfPlan.md) pins those.
*/
class MgfReaderSpecificationTest
{
    private static final double PI = 3.14159265358979323846;

    private static final String TRIANGLE =
        "v a =\n p 0 0 0\n" +
        "v b =\n p 1 0 0\n" +
        "v c =\n p 0 1 0\n";

    // A light and a reflector
    private static final String LAMP = "m lamp =\n c\n ed 100\n";
    private static final String WHITE = "m white =\n c\n rd .5\n";

    private static MgfSceneRecord read(String text)
    {
        return MgfReaderTestSupport.read(text);
    }

    private static void expectPoint(Vector3Dd p, double x, double y, double z)
    {
        expectNear(x, p.x(), 1e-9);
        expectNear(y, p.y(), 1e-9);
        expectNear(z, p.z(), 1e-9);
    }

    private static Vector3Dd centroid(MgfSceneRecord scene, MgfFaceRecord face)
    {
        ArrayList<Vector3Dd> p = scene.facePoints(face);
        Vector3Dd sum = new Vector3Dd(0.0, 0.0, 0.0);
        for ( int i = 0; i < p.size(); i++ ) {
            sum = sum.add(p.get(i));
        }
        return sum.multiply(1.0 / (double)p.size());
    }

    /** Counts the faces whose normal points away from (outward, [0]) or
    towards (inward, [1]) the center */
    private static int[] countOrientation(MgfSceneRecord scene, Vector3Dd center)
    {
        int[] count = {0, 0};
        for ( int i = 0; i < scene.faces.size(); i++ ) {
            double side = scene.faceNormal(scene.faces.get(i)).dotProduct(centroid(scene, scene.faces.get(i)).subtract(center));
            if ( side > 0.0 ) {
                count[0]++;
            }
            else if ( side < 0.0 ) {
                count[1]++;
            }
        }
        return count;
    }

    /** The tessellated area is below the exact area and not far from it */
    private static void expectTessellatedArea(MgfSceneRecord scene, double exactArea)
    {
        double area = scene.totalArea();
        assertThat(area).isLessThanOrEqualTo(exactArea * (1.0 + 1e-9));
        assertThat(area).isGreaterThan(exactArea * 0.85);
    }

    /** A material named m on one triangle */
    private static String materialOnTriangle(String materialLines)
    {
        return TRIANGLE + "m m =\n" + materialLines + "f a b c\n";
    }

    private static double whiteEfficacyInLumensPerWatt()
    {
        Cie colorSpace = new Cie();
        return colorSpace.getEfficacyInLumensPerWatt();
    }

    // f: right hand rule
    @Test
    void faceNormalFollowsTheRightHandRule()
    {
        MgfSceneRecord scene = read(TRIANGLE + "f a b c\nf a c b\n");
        assertThat(scene.faces.size()).isEqualTo(2);
        expectPoint(scene.faceNormal(scene.faces.get(0)), 0.0, 0.0, 1.0);
        expectPoint(scene.faceNormal(scene.faces.get(1)), 0.0, 0.0, -1.0);
    }

    // f: N vertices, possibly concave
    @Test
    void concavePolygonKeepsItsArea()
    {
        MgfSceneRecord scene = read(
            "v v1 =\n p 0 0 0\nv v2 =\n p 2 0 0\nv v3 =\n p 2 1 0\n" +
            "v v4 =\n p 1 1 0\nv v5 =\n p 1 2 0\nv v6 =\n p 0 2 0\n" +
            "f v1 v2 v3 v4 v5 v6\n");
        assertThat(scene.faces).isNotEmpty();
        expectNear(3.0, scene.totalArea(), 1e-9);
        for ( int i = 0; i < scene.faces.size(); i++ ) {
            expectPoint(scene.faceNormal(scene.faces.get(i)), 0.0, 0.0, 1.0);
        }
    }

    // fh is not an MGF entity: like any unknown entity, it is ignored
    @Test
    void unknownEntitiesAreIgnored()
    {
        MgfSceneRecord scene = read(TRIANGLE + "fh a b c - a b c\nunknown 1 2 3\nf a b c\n");
        assertThat(scene.faces.size()).isEqualTo(1);
    }

    // Comments and backslash continuation (MGF basics)
    @Test
    void commentsAndContinuedLines()
    {
        MgfSceneRecord scene = read(
            "# a comment\n" +
            "v a =\n p 0 \\\n 0 0\n" +
            "v b =\n p 1 0 0\nv c =\n p 0 1 0\n" +
            "f a \\\n b c\n");
        assertThat(scene.faces.size()).isEqualTo(1);
        expectPoint(scene.faces.get(0).points.get(1), 1.0, 0.0, 0.0);
    }

    // A line has any length: here a comment and a face of more than 4 096 characters
    @Test
    void longLines()
    {
        String padding = " ".repeat(5000);
        MgfSceneRecord scene = read(
            "#" + padding + "comment\n" + TRIANGLE + "f a" + padding + "b \\\n" + padding + "c\n");
        assertThat(scene.faces.size()).isEqualTo(1);
        expectPoint(scene.faces.get(0).points.get(2), 0.0, 1.0, 0.0);
    }

    // CRLF line ends read as LF ones, a backslash before CRLF included
    @Test
    void crlfLineEnds()
    {
        MgfSceneRecord scene = read(
            "v a =\r\n p 0 \\\r\n 0 0\r\n" +
            "v b =\r\n p 1 0 0\r\nv c =\r\n p 0 1 0\r\n" +
            "f a \\\r\n b c\r\n");
        assertThat(scene.faces.size()).isEqualTo(1);
        expectPoint(scene.faces.get(0).points.get(1), 1.0, 0.0, 0.0);
    }

    // v id = template; v id re-establishes; the position is taken when used
    @Test
    void vertexTemplateAndPositionAtUse()
    {
        MgfSceneRecord scene = read(
            "v a =\n p 1 2 3\n n 0 0 1\n" +
            "v b = a\n p 4 5 6\n" +
            "v c =\n p 0 9 0\n" +
            "f a b c\n" +
            "v a\n p 7 8 9\n" +
            "f a b c\n");
        assertThat(scene.faces.size()).isEqualTo(2);
        MgfFaceRecord first = scene.faces.get(0);
        expectPoint(first.points.get(0), 1.0, 2.0, 3.0);
        expectPoint(first.points.get(1), 4.0, 5.0, 6.0);
        // The template's normal is copied with its position
        assertThat(first.hasNormal.get(0)).isTrue();
        assertThat(first.hasNormal.get(1)).isTrue();
        expectPoint(first.normals.get(1), 0.0, 0.0, 1.0);
        assertThat(first.hasNormal.get(2)).isFalse();
        expectPoint(scene.faces.get(1).points.get(0), 7.0, 8.0, 9.0);
    }

    // n: the normal is normalized
    @Test
    void vertexNormalIsNormalized()
    {
        MgfSceneRecord scene = read(
            "v a =\n p 0 0 0\n n 0 0 5\nv b =\n p 1 0 0\n n 0 0 5\nv c =\n p 0 1 0\n n 0 0 5\nf a b c\n");
        assertThat(scene.faces.size()).isEqualTo(1);
        expectPoint(scene.faces.get(0).normals.get(0), 0.0, 0.0, 1.0);
    }

    // xf -t, -rz, -s
    @Test
    void transformTranslateRotateScale()
    {
        MgfSceneRecord scene = read(TRIANGLE + "xf -s 2 -rz 90 -t 0 0 1\nf a b c\nxf\nf a b c\n");
        assertThat(scene.faces.size()).isEqualTo(2);
        // (1, 0, 0) scaled by 2, turned 90 degrees about Z, then lifted
        expectPoint(scene.faces.get(0).points.get(1), 0.0, 2.0, 1.0);
        // xf by itself pops the transform
        expectPoint(scene.faces.get(1).points.get(1), 1.0, 0.0, 0.0);
    }

    // xf -mx / -mz: mirrored points, and the face keeps its true orientation
    @Test
    void transformMirrors()
    {
        MgfSceneRecord scene = read(TRIANGLE + "xf -mx\nf a b c\nxf\nxf -mz\nf a b c\nxf\n");
        assertThat(scene.faces.size()).isEqualTo(2);
        expectPoint(scene.faces.get(0).points.get(1), -1.0, 0.0, 0.0);
        assertThat(scene.faces.get(0).reversed).isTrue();
        // Mirror of the normal (0, 0, 1) about the Y-Z plane
        expectPoint(scene.faceNormal(scene.faces.get(0)), 0.0, 0.0, 1.0);
        assertThat(scene.faces.get(1).reversed).isTrue();
        // Mirror of the normal (0, 0, 1) about the X-Y plane
        expectPoint(scene.faceNormal(scene.faces.get(1)), 0.0, 0.0, -1.0);
    }

    // xf -i N repeats the following arguments
    @Test
    void transformIteration()
    {
        MgfSceneRecord scene = read(TRIANGLE + "xf -i 3 -t 1 0 0\nf a b c\nxf\n");
        assertThat(scene.faces.size()).isEqualTo(1);
        expectPoint(scene.faces.get(0).points.get(0), 3.0, 0.0, 0.0);
    }

    // xf -a N makes N instances, each one moved by the following arguments once more
    @Test
    void transformArray()
    {
        MgfSceneRecord scene = read(TRIANGLE + "xf -a 3 -t 2 0 0\nf a b c\nxf\n");
        assertThat(scene.faces.size()).isEqualTo(3);
        expectPoint(scene.faces.get(0).points.get(0), 0.0, 0.0, 0.0);
        expectPoint(scene.faces.get(1).points.get(0), 2.0, 0.0, 0.0);
        expectPoint(scene.faces.get(2).points.get(0), 4.0, 0.0, 0.0);
    }

    // i: path relative to the including file, with a transform
    @Test
    void includeWithTransform()
    {
        String[][] files = {
            {"scene.mgf", "i part.mgf -t 0 0 2\ni part.mgf\n"},
            {"part.mgf", TRIANGLE + "f a b c\n"}
        };
        MgfSceneRecord scene = MgfReaderTestSupport.read(files);
        assertThat(scene.faces.size()).isEqualTo(2);
        expectPoint(scene.faces.get(0).points.get(1), 1.0, 0.0, 2.0);
        expectPoint(scene.faces.get(1).points.get(1), 1.0, 0.0, 0.0);
    }

    // o: nested object contexts
    @Test
    void nestedObjects()
    {
        MgfSceneRecord scene = read(TRIANGLE + "o body\no arm\nf a b c\no\nf a b c\no\n");
        assertThat(scene.openedObjects).isEqualTo(2);
        assertThat(scene.closedObjects).isEqualTo(2);
        assertThat(scene.faces.size()).isEqualTo(2);
    }

    // o: the object name is the entity's argument, also on a continued line or
    // after several blanks
    @Test
    void objectNameIsTheArgument()
    {
        MgfSceneRecord scene = read(TRIANGLE + "o \\\nbody\nf a b c\no\no  \tarm  \nf a b c\no\n");
        assertThat(scene.keptSurfaceNames.size()).isEqualTo(2);
        assertThat(scene.keptSurfaceNames.get(0)).isEqualTo("body");
        assertThat(scene.keptSurfaceNames.get(1)).isEqualTo("arm");
    }

    // m: default material is a perfect black absorber, and templates
    @Test
    void materialTemplateAndReselection()
    {
        MgfSceneRecord scene = read(TRIANGLE +
            "m a =\n c\n rd .5\nf a b c\n" +
            "m b = a\nf a b c\n" +
            "m a\nf a b c\n" +
            "m\nf a b c\n");
        assertThat(scene.faces.size()).isEqualTo(4);
        MgfMaterialRecord a = scene.materials.get(scene.faces.get(0).material);
        MgfMaterialRecord b = scene.materials.get(scene.faces.get(1).material);
        assertThat(a.name).isEqualTo("a");
        assertThat(b.name).isEqualTo("b");
        expectNear(0.5, MgfReaderTestSupport.gray(b.reflectionDiffuse), 1e-6);
        assertThat(scene.faces.get(2).material).isEqualTo(scene.faces.get(0).material);
        MgfMaterialRecord unnamed = scene.materials.get(scene.faces.get(3).material);
        assertThat(unnamed.hasReflection).isFalse();
        assertThat(unnamed.hasTransmission).isFalse();
        assertThat(unnamed.hasEmission).isFalse();
    }

    // rd, rs: photometric reflectances; roughness to Phong exponent (0.6/alpha)^2
    @Test
    void reflectances()
    {
        MgfSceneRecord scene = read(materialOnTriangle(" c\n rd .3\n rs .2 .05\n"));
        assertThat(scene.materials.size()).isEqualTo(1);
        MgfMaterialRecord m = scene.materials.get(0);
        expectNear(0.3, MgfReaderTestSupport.gray(m.reflectionDiffuse), 1e-6);
        expectNear(0.2, MgfReaderTestSupport.gray(m.reflectionSpecular), 1e-6);
        expectNear(144.0, m.reflectionExponent, 1e-9);
    }

    // td, ts, ir
    @Test
    void transmittances()
    {
        MgfSceneRecord scene = read(materialOnTriangle(" ir 1.4 0\n c\n td .3\n ts .4 .05\n"));
        assertThat(scene.materials.size()).isEqualTo(1);
        MgfMaterialRecord m = scene.materials.get(0);
        assertThat(m.hasTransmission).isTrue();
        expectNear(0.3, MgfReaderTestSupport.gray(m.transmissionDiffuse), 1e-6);
        expectNear(0.4, MgfReaderTestSupport.gray(m.transmissionSpecular), 1e-6);
        expectNear(144.0, m.transmissionExponent, 1e-9);
        expectDoubleEq(1.4, m.refractionIndexReal);
        expectDoubleEq(0.0, m.refractionIndexImaginary);
    }

    // ir: complex index of refraction
    @Test
    void complexRefractionIndex()
    {
        MgfSceneRecord scene = read(materialOnTriangle(" ir .770058 6.08351\n c\n ts .5 0\n"));
        assertThat(scene.materials.size()).isEqualTo(1);
        expectDoubleEq(0.770058, scene.materials.get(0).refractionIndexReal);
        expectDoubleEq(6.08351, scene.materials.get(0).refractionIndexImaginary);
    }

    // ed: emittance in lumen per square meter, in watts through the efficacy of
    // its color
    @Test
    void emittance()
    {
        MgfSceneRecord scene = read(materialOnTriangle(" c\n ed 100\n"));
        assertThat(scene.materials.size()).isEqualTo(1);
        assertThat(scene.materials.get(0).hasEmission).isTrue();
        double colorEfficacyInLumensPerWatt = scene.materials.get(0).mgf.getDiffuseEmission().getColor()
            .withRepresentation(MgfColor.EFFICACY_IS_SET).getEfficacyInLumensPerWatt();
        expectNear(100.0, MgfReaderTestSupport.gray(scene.materials.get(0).emissionDiffuse) * colorEfficacyInLumensPerWatt, 1e-6);
    }

    // sides: two-sided by default, one-sided surfaces have no back face
    @Test
    void sides()
    {
        MgfSceneRecord scene = read(TRIANGLE +
            "m two =\n c\n rd .5\nf a b c\n" +
            "m one =\n sides 1\n c\n rd .5\nf a b c\n");
        assertThat(scene.faces.size()).isEqualTo(2);
        assertThat(scene.faces.get(0).withBackFace).isTrue();
        assertThat(scene.materials.get(scene.faces.get(0).material).sided).isFalse();
        assertThat(scene.faces.get(1).withBackFace).isFalse();
        assertThat(scene.materials.get(scene.faces.get(1).material).sided).isTrue();
    }

    // c, cxy: named colors and templates
    @Test
    void namedColorAndTemplate()
    {
        MgfSceneRecord scene = read(TRIANGLE +
            "c red =\n cxy .64 .33\n" +
            "c alias = red\n" +
            "m m1 =\n c red\n rd .2\nf a b c\n" +
            "m m2 =\n c alias\n rd .2\nf a b c\n" +
            "m m3 =\n c\n rd .2\nf a b c\n");
        assertThat(scene.materials.size()).isEqualTo(3);
        double[] red = scene.materials.get(0).reflectionDiffuse;
        double[] alias = scene.materials.get(1).reflectionDiffuse;
        double[] grey = scene.materials.get(2).reflectionDiffuse;
        assertThat(red[0]).isGreaterThan(red[1]);
        assertThat(red[0]).isGreaterThan(red[2]);
        for ( int i = 0; i < 3; i++ ) {
            expectDoubleEq(red[i], alias[i]);
        }
        // The unnamed color is neutral grey, with the same luminance
        expectNear(0.2, MgfReaderTestSupport.gray(grey), 1e-6);
        expectNear(MgfReaderTestSupport.gray(grey), MgfReaderTestSupport.gray(red), 1e-6);
    }

    // cxy: x, y "must fit within the curve of the visible spectrum"
    @Test
    void spectralLocus()
    {
        // Spectral colors (CIE 1931: 450, 515.5 between two samples, 520, 600
        // and 700 nm), the middle of the line of purples and white are inside
        assertThat(MgfColor.isInsideSpectralLocus(0.15664, 0.01771)).isTrue();
        assertThat(MgfColor.isInsideSpectralLocus((0.03885 + 0.04533) / 2.0, (0.81202 + 0.81939) / 2.0)).isTrue();
        assertThat(MgfColor.isInsideSpectralLocus(0.07430, 0.83380)).isTrue();
        assertThat(MgfColor.isInsideSpectralLocus(0.62704, 0.37249)).isTrue();
        assertThat(MgfColor.isInsideSpectralLocus(0.73469, 0.26531)).isTrue();
        assertThat(MgfColor.isInsideSpectralLocus((0.17556 + 0.73469) / 2.0, (0.00529 + 0.26531) / 2.0)).isTrue();
        assertThat(MgfColor.isInsideSpectralLocus(1.0 / 3.0, 1.0 / 3.0)).isTrue();
        // Just outside: 0.001 beyond 520 nm, and yellow 0.5 0.5
        assertThat(MgfColor.isInsideSpectralLocus(0.07430, 0.83480)).isFalse();
        assertThat(MgfColor.isInsideSpectralLocus(0.5, 0.5)).isFalse();
        // Inside the triangle x, y >= 0, x + y <= 1, outside the locus
        assertThat(MgfColor.isInsideSpectralLocus(0.0, 0.38)).isFalse();
        assertThat(MgfColor.isInsideSpectralLocus(0.75, 0.1)).isFalse();
        assertThat(MgfColor.isInsideSpectralLocus(0.4, 0.0)).isFalse();
        assertThat(MgfColor.isInsideSpectralLocus(0.0, 1.0)).isFalse();
        assertThat(MgfColor.isInsideSpectralLocus(0.0, 0.0)).isFalse();
    }

    // cxy outside the locus: a warning that keeps the color, as other readers
    // accept it; an error in strict mode, which leaves the color unchanged
    @Test
    void cxyOutsideTheLocus()
    {
        String scene = TRIANGLE +
            "c named =\n cxy .3 .3\n" +
            "m m1 =\n c named\n rd .5\nf a b c\n" +
            "c named\n cxy 0 .38\n" +
            "m m2 =\n c named\n rd .5\nf a b c\n";
        MgfSceneRecord lenient = read(scene);
        assertThat(lenient.materials.size()).isEqualTo(2);
        assertThat(lenient.materials.get(1).mgf.getDiffuseReflection().getColor().getChromaticityX()).isEqualTo(0.0);
        assertThat(lenient.materials.get(1).mgf.getDiffuseReflection().getColor().getChromaticityY()).isEqualTo(0.38);

        MgfReaderConfiguration configuration = new MgfReaderConfiguration();
        configuration.setStrict(true);
        MgfSceneRecord strict = MgfReaderTestSupport.read(scene, configuration);
        assertThat(strict.materials.size()).isEqualTo(1);
        assertThat(strict.faces.size()).isEqualTo(1);
        assertThat(strict.materials.get(0).mgf.getDiffuseReflection().getColor().getChromaticityX()).isEqualTo(0.3);
    }

    // cxy outside the triangle is an error and leaves the color unchanged
    @Test
    void cxyOutsideTheTriangle()
    {
        MgfColor color = new MgfColor();
        assertThat(color.setChromaticity(0.3, 0.3)).isEqualTo(MgfError.MGF_OK);
        assertThat(color.setChromaticity(0.8, 0.8)).isEqualTo(MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE);
        assertThat(color.setChromaticity(-0.1, 0.3)).isEqualTo(MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE);
        assertThat(color.getChromaticityX()).isEqualTo(0.3);
        assertThat(color.getChromaticityY()).isEqualTo(0.3);
    }

    // cspec: a flat spectrum is equal-energy grey; a long wave spectrum is red
    @Test
    void spectralColor()
    {
        MgfSceneRecord scene = read(TRIANGLE +
            "m grey =\n c\n rd .4\nf a b c\n" +
            "m flat =\n c\n cspec 380 780 1 1 1 1 1 1 1 1 1\n rd .4\nf a b c\n" +
            "m red =\n c\n cspec 600 700 1 1 1\n rd .4\nf a b c\n");
        assertThat(scene.materials.size()).isEqualTo(3);
        double[] grey = scene.materials.get(0).reflectionDiffuse;
        double[] flat = scene.materials.get(1).reflectionDiffuse;
        double[] red = scene.materials.get(2).reflectionDiffuse;
        for ( int i = 0; i < 3; i++ ) {
            expectNear(grey[i], flat[i], 2e-3);
        }
        assertThat(red[0]).isGreaterThan(red[1]);
        assertThat(red[0]).isGreaterThan(red[2]);
    }

    // cct: black body color; a cool body is red, a hot one blue
    @Test
    void colorTemperature()
    {
        MgfSceneRecord scene = read(TRIANGLE +
            "m warm =\n c\n cct 2000\n rd .4\nf a b c\n" +
            "m cold =\n c\n cct 20000\n rd .4\nf a b c\n");
        assertThat(scene.materials.size()).isEqualTo(2);
        double[] warm = scene.materials.get(0).reflectionDiffuse;
        double[] cold = scene.materials.get(1).reflectionDiffuse;
        assertThat(warm[0]).isGreaterThan(warm[2]);
        assertThat(cold[2]).isGreaterThan(cold[0]);
        expectNear(0.4, MgfReaderTestSupport.gray(warm), 1e-3);
        expectNear(0.4, MgfReaderTestSupport.gray(cold), 1e-3);
    }

    // cmix: the mix of a color with itself is that color, for CIE and spectral colors;
    // a mix of red and blue lies between them
    @Test
    void colorMix()
    {
        MgfSceneRecord scene = read(TRIANGLE +
            "c red =\n cxy .64 .33\n" +
            "c blue =\n cxy .15 .06\n" +
            "c redTwice =\n cmix 1 red 3 red\n" +
            "c purple =\n cmix 1 red 1 blue\n" +
            "c long =\n cspec 600 700 1 1 1\n" +
            "c longTwice =\n cmix 2 long 1 long\n" +
            "m m1 =\n c red\n rd .2\nf a b c\n" +
            "m m2 =\n c redTwice\n rd .2\nf a b c\n" +
            "m m3 =\n c purple\n rd .2\nf a b c\n" +
            "m m4 =\n c long\n rd .2\nf a b c\n" +
            "m m5 =\n c longTwice\n rd .2\nf a b c\n");
        assertThat(scene.materials.size()).isEqualTo(5);
        double[] red = scene.materials.get(0).reflectionDiffuse;
        double[] redTwice = scene.materials.get(1).reflectionDiffuse;
        double[] purple = scene.materials.get(2).reflectionDiffuse;
        double[] longWave = scene.materials.get(3).reflectionDiffuse;
        double[] longTwice = scene.materials.get(4).reflectionDiffuse;
        for ( int i = 0; i < 3; i++ ) {
            expectNear(red[i], redTwice[i], 1e-9);
            expectNear(longWave[i], longTwice[i], 1e-3);
        }
        assertThat(purple[0]).isGreaterThan(purple[1]);
        assertThat(purple[2]).isGreaterThan(purple[1]);
    }

    // ies: a light distribution file, which the reader skips with a warning; the rest of the scene is read
    @Test
    void iesIsSkipped()
    {
        MgfSceneRecord scene = read(TRIANGLE + "ies lamp.ies -m .5\nf a b c\n");
        assertThat(scene.faces.size()).isEqualTo(1);
    }

    // prism: the specification's unit cube; closed, outward, or inward for a negative length
    @Test
    void prism()
    {
        String base =
            "v cv0 =\n p 0 0 0\nv cv1 =\n p 0 1 0\nv cv2 =\n p 1 1 0\nv cv3 =\n p 1 0 0\n";

        MgfSceneRecord cube = read(base + "prism cv0 cv1 cv2 cv3 1\n");
        assertThat(cube.faces).isNotEmpty();
        expectNear(6.0, cube.totalArea(), 1e-9);
        int[] count = countOrientation(cube, new Vector3Dd(0.5, 0.5, 0.5));
        assertThat(count[1]).isEqualTo(0);
        assertThat(count[0]).isEqualTo(cube.faces.size());

        MgfSceneRecord inverted = read(base + "prism cv0 cv1 cv2 cv3 -1\n");
        assertThat(inverted.faces).isNotEmpty();
        expectNear(6.0, inverted.totalArea(), 1e-9);
        count = countOrientation(inverted, new Vector3Dd(0.5, 0.5, -0.5));
        assertThat(count[0]).isEqualTo(0);
        assertThat(count[1]).isEqualTo(inverted.faces.size());
    }

    // sph: outward, or inward for a negative radius
    @Test
    void sphere()
    {
        MgfSceneRecord sphere = read("v c =\n p 1 2 3\nsph c 2\n");
        expectTessellatedArea(sphere, 4.0 * PI * 4.0);
        int[] count = countOrientation(sphere, new Vector3Dd(1.0, 2.0, 3.0));
        assertThat(count[1]).isEqualTo(0);

        MgfSceneRecord inverted = read("v c =\n p 1 2 3\nsph c -2\n");
        count = countOrientation(inverted, new Vector3Dd(1.0, 2.0, 3.0));
        assertThat(count[0]).isEqualTo(0);
        assertThat(count[1]).isGreaterThan(0);
    }

    // cyl: open, outward, or inward for a negative radius
    @Test
    void cylinder()
    {
        String ends = "v v1 =\n p 0 0 0\nv v2 =\n p 0 0 3\n";
        MgfSceneRecord cylinder = read(ends + "cyl v1 1 v2\n");
        expectTessellatedArea(cylinder, 2.0 * PI * 1.0 * 3.0);
        int[] count = countOrientation(cylinder, new Vector3Dd(0.0, 0.0, 1.5));
        assertThat(count[1]).isEqualTo(0);

        MgfSceneRecord inverted = read(ends + "cyl v1 -1 v2\n");
        count = countOrientation(inverted, new Vector3Dd(0.0, 0.0, 1.5));
        assertThat(count[0]).isEqualTo(0);
        assertThat(count[1]).isGreaterThan(0);
    }

    // cone: open, one radius may be zero
    @Test
    void cone()
    {
        MgfSceneRecord cone = read("v v1 =\n p 0 0 0\nv v2 =\n p 0 0 4\ncone v1 3 v2 0\n");
        // Lateral area pi r s, slant s = 5
        expectTessellatedArea(cone, PI * 3.0 * 5.0);
        int[] count = countOrientation(cone, new Vector3Dd(0.0, 0.0, 1.0));
        assertThat(count[1]).isEqualTo(0);
    }

    // ring: faces along the center's normal
    @Test
    void ring()
    {
        MgfSceneRecord ring = read("v c =\n p 0 0 1\n n 0 0 1\nring c 1 2\n");
        expectTessellatedArea(ring, PI * (4.0 - 1.0));
        for ( int i = 0; i < ring.faces.size(); i++ ) {
            expectPoint(ring.faceNormal(ring.faces.get(i)), 0.0, 0.0, 1.0);
        }
        MgfSceneRecord disk = read("v c =\n p 0 0 1\n n 0 0 -1\nring c 0 2\n");
        expectTessellatedArea(disk, PI * 4.0);
        for ( int i = 0; i < disk.faces.size(); i++ ) {
            expectPoint(disk.faceNormal(disk.faces.get(i)), 0.0, 0.0, -1.0);
        }
    }

    // torus: outward, or inward for negative radii
    @Test
    void torus()
    {
        MgfSceneRecord torus = read("v c =\n p 0 0 0\n n 0 0 1\ntorus c 1 3\n");
        // Tube radius 1 around a circle of radius 2
        expectTessellatedArea(torus, 4.0 * PI * PI * 2.0 * 1.0);
        assertThat(torus.faces).isNotEmpty();
        int outward = 0;
        int inward = 0;
        for ( int i = 0; i < torus.faces.size(); i++ ) {
            // Away from the tube's center line
            Vector3Dd p = centroid(torus, torus.faces.get(i));
            double radial = Math.sqrt(p.x() * p.x() + p.y() * p.y());
            Vector3Dd tubeCenter = new Vector3Dd(2.0 * p.x() / radial, 2.0 * p.y() / radial, 0.0);
            double side = torus.faceNormal(torus.faces.get(i)).dotProduct(p.subtract(tubeCenter));
            if ( side > 0.0 ) {
                outward++;
            }
            else {
                inward++;
            }
        }
        assertThat(inward).isEqualTo(0);

        MgfSceneRecord inverted = read("v c =\n p 0 0 0\n n 0 0 1\ntorus c -1 -3\n");
        assertThat(inverted.faces.size()).isEqualTo(torus.faces.size());
        for ( int i = 0; i < inverted.faces.size(); i++ ) {
            Vector3Dd p = centroid(inverted, inverted.faces.get(i));
            double radial = Math.sqrt(p.x() * p.x() + p.y() * p.y());
            Vector3Dd tubeCenter = new Vector3Dd(2.0 * p.x() / radial, 2.0 * p.y() / radial, 0.0);
            assertThat(inverted.faceNormal(inverted.faces.get(i)).dotProduct(p.subtract(tubeCenter))).isLessThan(0.0);
        }
    }

    /** Emitted power (in the builder's units) and number of the faces whose material emits */
    private static double emittedPower(MgfSceneRecord scene, int[] emittingFaces)
    {
        double power = 0.0;
        emittingFaces[0] = 0;
        for ( int i = 0; i < scene.faces.size(); i++ ) {
            MgfMaterialRecord material = scene.materials.get(scene.faces.get(i).material);
            if ( material.hasEmission ) {
                power += scene.faceArea(scene.faces.get(i)) * MgfReaderTestSupport.gray(material.emissionDiffuse);
                emittingFaces[0]++;
            }
        }
        return power;
    }

    private static MgfReaderConfiguration divisions(int lights, int reflectors)
    {
        MgfReaderConfiguration configuration = new MgfReaderConfiguration();
        configuration.setLightQuarterCircleDivs(lights);
        configuration.setReflectorQuarterCircleDivs(reflectors);
        return configuration;
    }

    // Lights (emitting materials) and reflectors take their own quarter circle
    // divisions: a sphere has 4n x 2n faces for n divisions
    @Test
    void lightsAndReflectorsTakeTheirOwnDivisions()
    {
        String scene = LAMP + "v c =\n p 0 0 0\nsph c 1\n"
            + WHITE + "v d =\n p 5 0 0\nsph d 1\n";
        MgfSceneRecord classic = MgfReaderTestSupport.read(scene, divisions(4, 4));
        MgfSceneRecord coarse = MgfReaderTestSupport.read(scene, divisions(1, 4));
        int[] lightFaces = {0};
        emittedPower(classic, lightFaces);
        assertThat(lightFaces[0]).isEqualTo(16 * 8);
        assertThat(classic.faces.size()).isEqualTo(2 * 16 * 8);
        emittedPower(coarse, lightFaces);
        assertThat(lightFaces[0]).isEqualTo(4 * 2);
        assertThat(coarse.faces.size()).isEqualTo(4 * 2 + 16 * 8);

        MgfSceneRecord fine = MgfReaderTestSupport.read(scene, divisions(4, 2));
        emittedPower(fine, lightFaces);
        assertThat(lightFaces[0]).isEqualTo(16 * 8);
        assertThat(fine.faces.size()).isEqualTo(16 * 8 + 8 * 4);
    }

    // A light tessellated with other divisions than the reflectors keeps the
    // power it has with theirs, on every curved primitive; with equal divisions
    // its material is the one written
    @Test
    void tessellatedLightKeepsItsPower()
    {
        String[] primitives = {
            "v c =\n p 0 0 0\nsph c 1\n",
            "v v1 =\n p 0 0 0\nv v2 =\n p 0 0 3\ncyl v1 1 v2\n",
            "v v1 =\n p 0 0 0\nv v2 =\n p 0 0 4\ncone v1 3 v2 1\n",
            "v c =\n p 0 0 1\n n 0 0 1\nring c 1 2\n",
            "v c =\n p 0 0 0\n n 0 0 1\ntorus c 1 3\n"
        };
        for ( int k = 0; k < primitives.length; k++ ) {
            String scene = LAMP + primitives[k];
            MgfSceneRecord classic = MgfReaderTestSupport.read(scene, divisions(4, 4));
            int[] classicFaces = {0};
            double classicPower = emittedPower(classic, classicFaces);
            assertThat(classicPower).as(primitives[k]).isGreaterThan(0.0);
            assertThat(classic.materials.get(classic.faces.get(0).material).name).isEqualTo("lamp");
            for ( int lights = 1; lights <= 3; lights++ ) {
                MgfSceneRecord coarse = MgfReaderTestSupport.read(scene, divisions(lights, 4));
                int[] coarseFaces = {0};
                double coarsePower = emittedPower(coarse, coarseFaces);
                assertThat(coarseFaces[0]).as(primitives[k]).isLessThan(classicFaces[0]);
                assertThat(coarse.totalArea()).as(primitives[k]).isLessThan(classic.totalArea());
                expectNear(classicPower, coarsePower, 1e-12 * classicPower, primitives[k]);
                assertThat(coarse.materials.get(coarse.faces.get(0).material).name).isEqualTo("lamp (tessellated light)");
            }
        }
    }

    // After a tessellated light, the faces of its material and of the others
    // have the materials written: the scaled one is never found by its name
    @Test
    void tessellatedLightLeavesTheMaterialsAsWritten()
    {
        String scene = TRIANGLE + LAMP + "f a b c\n"
            + "v s =\n p 0 0 5\nsph s 1\n"
            + "f a b c\n"
            + WHITE + "f a b c\n"
            + "m lamp\nf a b c\n"
            + "sph s 1\n"
            + "m lamp\n ed 50\nsph s 1\nf a b c\n";
        MgfSceneRecord classic = MgfReaderTestSupport.read(scene, divisions(4, 4));
        MgfSceneRecord coarse = MgfReaderTestSupport.read(scene, divisions(1, 4));
        // The triangles, in order, and their emission
        ArrayList<Double> classicTriangles = new ArrayList<Double>();
        ArrayList<Double> coarseTriangles = new ArrayList<Double>();
        ArrayList<String> coarseNames = new ArrayList<String>();
        for ( int i = 0; i < classic.faces.size(); i++ ) {
            if ( classic.faces.get(i).points.size() == 3 && Math.abs(classic.faceArea(classic.faces.get(i)) - 0.5) < 1e-12 ) {
                classicTriangles.add(MgfReaderTestSupport.gray(classic.materials.get(classic.faces.get(i).material).emissionDiffuse));
            }
        }
        for ( int i = 0; i < coarse.faces.size(); i++ ) {
            if ( coarse.faces.get(i).points.size() == 3 && Math.abs(coarse.faceArea(coarse.faces.get(i)) - 0.5) < 1e-12 ) {
                MgfMaterialRecord material = coarse.materials.get(coarse.faces.get(i).material);
                coarseTriangles.add(MgfReaderTestSupport.gray(material.emissionDiffuse));
                coarseNames.add(material.name);
            }
        }
        assertThat(classicTriangles.size()).isEqualTo(5);
        assertThat(coarseTriangles.size()).isEqualTo(5);
        for ( int i = 0; i < classicTriangles.size(); i++ ) {
            expectDoubleEq(classicTriangles.get(i), coarseTriangles.get(i), String.valueOf(i));
        }
        assertThat(coarseNames.get(0)).isEqualTo("lamp");
        assertThat(coarseNames.get(1)).isEqualTo("lamp");
        assertThat(coarseNames.get(2)).isEqualTo("white");
        assertThat(coarseNames.get(3)).isEqualTo("lamp");
        assertThat(coarseNames.get(4)).isEqualTo("lamp");
        assertThat(classicTriangles.get(4)).isLessThan(classicTriangles.get(0));
        // Sums over hundreds of faces: rounding of 1e-12 relative
        int[] lightFaces = {0};
        expectNear(emittedPower(classic, lightFaces), emittedPower(coarse, lightFaces),
            1e-10 * emittedPower(classic, lightFaces));
    }

    // The MGF material reaches the scene builder as written: the spectrum of a
    // component's color, its luminous efficacy, and a complex index of
    // refraction, also on an opaque material

    // cspec: the spectrum is kept, cut to 380-780 nm
    @Test
    void spectrumReachesTheBuilder()
    {
        MgfSceneRecord scene = read(materialOnTriangle(
            " c\n cspec 360 800 1 1 1 1 1 1 1 1 1 1 1 1 0 0 0 0 0 0 0 0 0 0 0\n rd .5\n"));
        assertThat(scene.materials.size()).isEqualTo(1);
        MgfColor color = scene.materials.get(0).mgf.getDiffuseReflection().getColor();
        assertThat(color.getFlags() & MgfColor.DEFINED_WITH_SPECTRUM).isNotEqualTo(0);
        int nominal = MgfColor.NOMINAL_MAXIMUM_SAMPLE_VALUE;
        assertThat((double)color.getSample(0)).isGreaterThan(0.99 * nominal); // 380 nm
        assertThat((double)color.getSample(MgfColor.NUMBER_OF_SPECTRAL_SAMPLES - 1)).isLessThan(0.01 * nominal); // 780 nm
        expectDoubleEq(0.5, scene.materials.get(0).mgf.getDiffuseReflection().getValue());
    }

    // cct: a black body of 3000 K is red, its spectrum rises with the wavelength
    @Test
    void blackBodySpectrumReachesTheBuilder()
    {
        MgfSceneRecord scene = read(materialOnTriangle(" c\n cct 3000\n ed 10\n"));
        assertThat(scene.materials.size()).isEqualTo(1);
        MgfColor color = scene.materials.get(0).mgf.getDiffuseEmission().getColor();
        assertThat(color.getSample(0)).isLessThan(color.getSample(20));
        assertThat(color.getSample(20)).isLessThan(color.getSample(MgfColor.NUMBER_OF_SPECTRAL_SAMPLES - 1));
    }

    // The efficacy of a color: the default (equal energy) white has 178.006 lm/W,
    // a pure 555 nm green is the most efficient color
    @Test
    void efficacyReachesTheBuilder()
    {
        MgfSceneRecord scene = read(TRIANGLE +
            "m white =\n c\n ed 1\nf a b c\n" +
            "m green =\n c\n cspec 550 560 1 1\n ed 1\nf a b c\n");
        assertThat(scene.materials.size()).isEqualTo(2);
        int all = MgfColor.XY_IS_SET | MgfColor.SPECTRUM_IS_SET | MgfColor.EFFICACY_IS_SET;
        MgfColor white = scene.materials.get(0).mgf.getDiffuseEmission().getColor().withRepresentation(all);
        MgfColor green = scene.materials.get(1).mgf.getDiffuseEmission().getColor().withRepresentation(all);
        expectDoubleEq(178.006, white.getEfficacyInLumensPerWatt());
        assertThat(green.getEfficacyInLumensPerWatt()).isGreaterThan(600.0);
        assertThat(green.getEfficacyInLumensPerWatt()).isLessThanOrEqualTo(683.0);
    }

    // ir with an imaginary part is a metal: the definition keeps it even when the
    // material does not transmit. The default conversion keeps the index of
    // transmitting materials only (C4)
    @Test
    void complexIndexOfAnOpaqueMaterial()
    {
        MgfSceneRecord scene = read(materialOnTriangle(" ir .2 3\n c\n rs .5 .02\n"));
        assertThat(scene.materials.size()).isEqualTo(1);
        expectDoubleEq(0.2, scene.materials.get(0).mgf.getRefractionIndexReal());
        expectDoubleEq(3.0, scene.materials.get(0).mgf.getRefractionIndexImaginary());
        assertThat(scene.materials.get(0).hasTransmission).isFalse();
        expectDoubleEq(0.0, scene.materials.get(0).refractionIndexImaginary);
    }

    // rs, ts: the roughness is kept as written, beside the Phong exponent
    @Test
    void roughnessReachesTheBuilder()
    {
        MgfSceneRecord scene = read(materialOnTriangle(" c\n rs .3 .05\n ts .2 .1\n"));
        assertThat(scene.materials.size()).isEqualTo(1);
        expectDoubleEq(0.05, scene.materials.get(0).mgf.getSpecularReflection().getRoughness());
        expectDoubleEq(0.1, scene.materials.get(0).mgf.getSpecularTransmission().getRoughness());
        expectDoubleEq(0.2, scene.materials.get(0).mgf.getSpecularTransmission().getValue());
    }

    /** The material the converter makes of the record of a material read */
    private static PhongMaterial convert(MgfMaterialConverter converter, MgfMaterialRecord record)
    {
        MgfMaterialDefinition definition = new MgfMaterialDefinition(record.name, record.mgf, record.sided);
        return converter.convert(definition, null);
    }

    // ed: "using the current color to determine the spectral characteristics".
    // By default the lumens become watts through the efficacy of the color (the
    // "ed" page, owner decision D6); with the option off, through the white
    // efficacy of the color space
    @Test
    void emittanceByColorEfficacyOption()
    {
        MgfSceneRecord scene = read(TRIANGLE +
            "c green =\n cxy .3 .6\n" +
            "m lamp =\n c green\n ed 100\nf a b c\n");
        assertThat(scene.materials.size()).isEqualTo(1);
        MgfMaterialRecord lamp = scene.materials.get(0);
        double greenEfficacyInLumensPerWatt = lamp.mgf.getDiffuseEmission().getColor().withRepresentation(MgfColor.EFFICACY_IS_SET).getEfficacyInLumensPerWatt();

        MgfMaterialConverter converter = new MgfMaterialConverter();
        assertThat(converter.isEmittanceByColorEfficacy()).isTrue();
        PhongMaterial byColor = convert(converter, lamp);
        converter.setEmittanceByColorEfficacy(false);
        PhongMaterial byWhite = convert(converter, lamp);
        ColorRgb white = byWhite.getEmission().getDiffuse();
        ColorRgb own = byColor.getEmission().getDiffuse();
        expectNear(white.getG() * whiteEfficacyInLumensPerWatt(), own.getG() * greenEfficacyInLumensPerWatt,
            1e-9 * white.getG() * whiteEfficacyInLumensPerWatt());
        assertThat(own.getG()).isLessThan(white.getG());
    }

    // rs: roughness 0.1 is the Phong exponent (0.6/0.1)^2 = 36 by default, and
    // 2/0.1^2 = 200 with the MGF notes' conversion (MGF application notes)
    @Test
    void mgfNotesPhongExponentOption()
    {
        MgfSceneRecord scene = read(materialOnTriangle(" c\n rs .5 .1\n"));
        assertThat(scene.materials.size()).isEqualTo(1);
        MgfMaterialConverter converter = new MgfMaterialConverter();
        expectNear(36.0, convert(converter, scene.materials.get(0)).getReflection().getExponent(), 1e-9);
        converter.setMgfNotesPhongExponent(true);
        expectNear(200.0, convert(converter, scene.materials.get(0)).getReflection().getExponent(), 1e-9);
    }

    // Monochrome conversion (RenderPark's --monochrome): every lobe becomes the
    // gray of its color in the color space, as RenderPark's original user guide
    // describes the option
    @Test
    void monochromeOption()
    {
        MgfSceneRecord scene = read(TRIANGLE +
            "c green =\n cxy .3 .6\n" +
            "m paint =\n c green\n rd .4\n rs .2 .1\nf a b c\n");
        assertThat(scene.materials.size()).isEqualTo(1);
        MgfMaterialConverter converter = new MgfMaterialConverter();
        assertThat(converter.isMonochrome()).isFalse();
        PhongMaterial colored = convert(converter, scene.materials.get(0));
        converter.setMonochrome(true);
        PhongMaterial gray = convert(converter, scene.materials.get(0));

        ColorRgb coloredDiffuse = colored.getReflection().getDiffuse();
        assertThat(coloredDiffuse.getG() - coloredDiffuse.getR()).isGreaterThan(0.01);
        ColorRgb diffuse = gray.getReflection().getDiffuse();
        ColorRgb specular = gray.getReflection().getNonDiffuse();
        assertThat(diffuse.getR()).isEqualTo(diffuse.getG());
        assertThat(diffuse.getG()).isEqualTo(diffuse.getB());
        assertThat(diffuse.getR()).isGreaterThan(0.0);
        assertThat(specular.getR()).isEqualTo(specular.getG());
        assertThat(specular.getG()).isEqualTo(specular.getB());
        assertThat(specular.getR()).isGreaterThan(0.0);
    }
}
