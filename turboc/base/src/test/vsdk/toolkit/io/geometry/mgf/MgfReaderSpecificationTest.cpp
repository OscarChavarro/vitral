/**
Unit tests of the MGF reader against the MGF specification
(doc/references/mgfFileFormatSpecs/). They cover what the specification
defines, also what RenderPark's scenes, where the reader comes from, do not
use: prism, cct, cspec, cmix, td, ts, ir, sides, ies, the vertex and
material templates, xf -mx/-mz/-i, includes and the face rules. Each test
checks the rule of one entity page, not the reader's exact numbers:
RenderPark's trace gate (rpkCpp doc/mgfPlan.md) pins those.
*/

#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfColor.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfError.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderTestSupport.h"

#ifdef PI
#undef PI
#endif
static const double PI = 3.14159265358979323846;

/**
C++ port note: the std::unique_ptr<MgfSceneRecord> of the cpp port
*/
class SceneRecordPointer {
  private:
    MgfSceneRecord *record;

    // Not copyable: declared, not defined
    SceneRecordPointer(const SceneRecordPointer &);
    SceneRecordPointer &operator=(const SceneRecordPointer &);

  public:
    explicit SceneRecordPointer(MgfSceneRecord *inRecord): record(inRecord) {}
    ~SceneRecordPointer() { delete record; }
    MgfSceneRecord *operator->() const { return record; }
    MgfSceneRecord &operator*() const { return *record; }
};

/**
C++ port note: the std::unique_ptr<PhongMaterial> of the cpp port
*/
class PhongMaterialPointer {
  private:
    PhongMaterial *material;

    // Not copyable: declared, not defined
    PhongMaterialPointer(const PhongMaterialPointer &);
    PhongMaterialPointer &operator=(const PhongMaterialPointer &);

  public:
    explicit PhongMaterialPointer(PhongMaterial *inMaterial): material(inMaterial) {}
    ~PhongMaterialPointer() { delete material; }
    PhongMaterial *operator->() const { return material; }
};

static MgfSceneRecord *
read(const String &text) {
    return MgfReaderTestSupport::read(text);
}

static void
expectPoint(const Vector3Dd &p, double x, double y, double z) {
    EXPECT_NEAR(p.x(), x, 1e-9);
    EXPECT_NEAR(p.y(), y, 1e-9);
    EXPECT_NEAR(p.z(), z, 1e-9);
}

static Vector3Dd
centroid(const MgfSceneRecord &scene, const MgfFaceRecord &face) {
    const ArrayList<Vector3Dd> p = scene.facePoints(face);
    Vector3Dd sum(0.0, 0.0, 0.0);
    long i;
    for ( i = 0; i < p.size(); i++ ) {
        sum = sum.add(p.get(i));
    }
    return sum.multiply(1.0 / (double)(p.size()));
}

/** Counts the faces whose normal points away from (outward) or towards the center */
static void
countOrientation(const MgfSceneRecord &scene, const Vector3Dd &center, int *outward, int *inward) {
    *outward = 0;
    *inward = 0;
    long i;
    for ( i = 0; i < scene.faces.size(); i++ ) {
        const double side = scene.faceNormal(scene.faces.get(i)).dotProduct(centroid(scene, scene.faces.get(i)).subtract(center));
        if ( side > 0.0 ) {
            (*outward)++;
        } else if ( side < 0.0 ) {
            (*inward)++;
        }
    }
}

/** The tessellated area is below the exact area and not far from it */
static void
expectTessellatedArea(const MgfSceneRecord &scene, double exactArea) {
    const double area = scene.totalArea();
    EXPECT_LE(area, exactArea * (1.0 + 1e-9));
    EXPECT_GT(area, exactArea * 0.85);
}

static const char *const TRIANGLE =
    "v a =\n p 0 0 0\n"
    "v b =\n p 1 0 0\n"
    "v c =\n p 0 1 0\n";

/** A material named m on one triangle */
static String
materialOnTriangle(const String &materialLines) {
    return String(TRIANGLE) + "m m =\n" + materialLines + "f a b c\n";
}

static double
whiteEfficacyInLumensPerWatt() {
    const Cie colorSpace;
    return colorSpace.getEfficacyInLumensPerWatt();
}

/**
C++ port note: the std::string(length, ' ') of the cpp port
*/
static String
blanks(int length) {
    StringBuilder text;
    int i;
    for ( i = 0; i < length; i++ ) {
        text.append(' ');
    }
    return text.toString();
}

// f: right hand rule
TEST(MgfReaderSpecification, FaceNormalFollowsTheRightHandRule) {
    SceneRecordPointer scene(read(String(TRIANGLE) + "f a b c\nf a c b\n"));
    ASSERT_EQ(scene->faces.size(), 2);
    expectPoint(scene->faceNormal(scene->faces.get(0)), 0.0, 0.0, 1.0);
    expectPoint(scene->faceNormal(scene->faces.get(1)), 0.0, 0.0, -1.0);
}

// f: N vertices, possibly concave
TEST(MgfReaderSpecification, ConcavePolygonKeepsItsArea) {
    SceneRecordPointer scene(read(
        "v v1 =\n p 0 0 0\nv v2 =\n p 2 0 0\nv v3 =\n p 2 1 0\n"
        "v v4 =\n p 1 1 0\nv v5 =\n p 1 2 0\nv v6 =\n p 0 2 0\n"
        "f v1 v2 v3 v4 v5 v6\n"));
    ASSERT_FALSE(scene->faces.isEmpty());
    EXPECT_NEAR(scene->totalArea(), 3.0, 1e-9);
    for ( long i = 0; i < scene->faces.size(); i++ ) {
        expectPoint(scene->faceNormal(scene->faces.get(i)), 0.0, 0.0, 1.0);
    }
}

// fh is not an MGF entity: like any unknown entity, it is ignored
TEST(MgfReaderSpecification, UnknownEntitiesAreIgnored) {
    SceneRecordPointer scene(read(String(TRIANGLE) + "fh a b c - a b c\nunknown 1 2 3\nf a b c\n"));
    EXPECT_EQ(scene->faces.size(), 1);
}

// Comments and backslash continuation (MGF basics)
TEST(MgfReaderSpecification, CommentsAndContinuedLines) {
    SceneRecordPointer scene(read(
        "# a comment\n"
        "v a =\n p 0 \\\n 0 0\n"
        "v b =\n p 1 0 0\nv c =\n p 0 1 0\n"
        "f a \\\n b c\n"));
    ASSERT_EQ(scene->faces.size(), 1);
    expectPoint(scene->faces.get(0).points.get(1), 1.0, 0.0, 0.0);
}

// A line has any length: here a comment and a face of more than 4 096 characters
TEST(MgfReaderSpecification, LongLines) {
    const String padding = blanks(5000);
    SceneRecordPointer scene(read(
        "#" + padding + "comment\n" + String(TRIANGLE) + "f a" + padding + "b \\\n" + padding + "c\n"));
    ASSERT_EQ(scene->faces.size(), 1);
    expectPoint(scene->faces.get(0).points.get(2), 0.0, 1.0, 0.0);
}

// CRLF line ends read as LF ones, a backslash before CRLF included
TEST(MgfReaderSpecification, CrlfLineEnds) {
    SceneRecordPointer scene(read(
        "v a =\r\n p 0 \\\r\n 0 0\r\n"
        "v b =\r\n p 1 0 0\r\nv c =\r\n p 0 1 0\r\n"
        "f a \\\r\n b c\r\n"));
    ASSERT_EQ(scene->faces.size(), 1);
    expectPoint(scene->faces.get(0).points.get(1), 1.0, 0.0, 0.0);
}

// v id = template; v id re-establishes; the position is taken when used
TEST(MgfReaderSpecification, VertexTemplateAndPositionAtUse) {
    SceneRecordPointer scene(read(
        "v a =\n p 1 2 3\n n 0 0 1\n"
        "v b = a\n p 4 5 6\n"
        "v c =\n p 0 9 0\n"
        "f a b c\n"
        "v a\n p 7 8 9\n"
        "f a b c\n"));
    ASSERT_EQ(scene->faces.size(), 2);
    const MgfFaceRecord &first = scene->faces.get(0);
    expectPoint(first.points.get(0), 1.0, 2.0, 3.0);
    expectPoint(first.points.get(1), 4.0, 5.0, 6.0);
    // The template's normal is copied with its position
    EXPECT_TRUE(first.hasNormal.get(0));
    EXPECT_TRUE(first.hasNormal.get(1));
    expectPoint(first.normals.get(1), 0.0, 0.0, 1.0);
    EXPECT_FALSE(first.hasNormal.get(2));
    expectPoint(scene->faces.get(1).points.get(0), 7.0, 8.0, 9.0);
}

// n: the normal is normalized
TEST(MgfReaderSpecification, VertexNormalIsNormalized) {
    SceneRecordPointer scene(read(
        "v a =\n p 0 0 0\n n 0 0 5\nv b =\n p 1 0 0\n n 0 0 5\nv c =\n p 0 1 0\n n 0 0 5\nf a b c\n"));
    ASSERT_EQ(scene->faces.size(), 1);
    expectPoint(scene->faces.get(0).normals.get(0), 0.0, 0.0, 1.0);
}

// xf -t, -rz, -s
TEST(MgfReaderSpecification, TransformTranslateRotateScale) {
    SceneRecordPointer scene(read(String(TRIANGLE) + "xf -s 2 -rz 90 -t 0 0 1\nf a b c\nxf\nf a b c\n"));
    ASSERT_EQ(scene->faces.size(), 2);
    // (1, 0, 0) scaled by 2, turned 90 degrees about Z, then lifted
    expectPoint(scene->faces.get(0).points.get(1), 0.0, 2.0, 1.0);
    // xf by itself pops the transform
    expectPoint(scene->faces.get(1).points.get(1), 1.0, 0.0, 0.0);
}

// xf -mx / -mz: mirrored points, and the face keeps its true orientation
TEST(MgfReaderSpecification, TransformMirrors) {
    SceneRecordPointer scene(read(String(TRIANGLE) + "xf -mx\nf a b c\nxf\nxf -mz\nf a b c\nxf\n"));
    ASSERT_EQ(scene->faces.size(), 2);
    expectPoint(scene->faces.get(0).points.get(1), -1.0, 0.0, 0.0);
    EXPECT_TRUE(scene->faces.get(0).reversed);
    // Mirror of the normal (0, 0, 1) about the Y-Z plane
    expectPoint(scene->faceNormal(scene->faces.get(0)), 0.0, 0.0, 1.0);
    EXPECT_TRUE(scene->faces.get(1).reversed);
    // Mirror of the normal (0, 0, 1) about the X-Y plane
    expectPoint(scene->faceNormal(scene->faces.get(1)), 0.0, 0.0, -1.0);
}

// xf -i N repeats the following arguments
TEST(MgfReaderSpecification, TransformIteration) {
    SceneRecordPointer scene(read(String(TRIANGLE) + "xf -i 3 -t 1 0 0\nf a b c\nxf\n"));
    ASSERT_EQ(scene->faces.size(), 1);
    expectPoint(scene->faces.get(0).points.get(0), 3.0, 0.0, 0.0);
}

// xf -a N makes N instances, each one moved by the following arguments once more
TEST(MgfReaderSpecification, TransformArray) {
    SceneRecordPointer scene(read(String(TRIANGLE) + "xf -a 3 -t 2 0 0\nf a b c\nxf\n"));
    ASSERT_EQ(scene->faces.size(), 3);
    expectPoint(scene->faces.get(0).points.get(0), 0.0, 0.0, 0.0);
    expectPoint(scene->faces.get(1).points.get(0), 2.0, 0.0, 0.0);
    expectPoint(scene->faces.get(2).points.get(0), 4.0, 0.0, 0.0);
}

// i: path relative to the including file, with a transform
TEST(MgfReaderSpecification, IncludeWithTransform) {
    ArrayList<MgfTestFile> files;
    files.add(MgfTestFile(String("scene.mgf"), String("i part.mgf -t 0 0 2\ni part.mgf\n")));
    files.add(MgfTestFile(String("part.mgf"), String(TRIANGLE) + "f a b c\n"));
    SceneRecordPointer scene(MgfReaderTestSupport::read(files));
    ASSERT_EQ(scene->faces.size(), 2);
    expectPoint(scene->faces.get(0).points.get(1), 1.0, 0.0, 2.0);
    expectPoint(scene->faces.get(1).points.get(1), 1.0, 0.0, 0.0);
}

// o: nested object contexts
TEST(MgfReaderSpecification, NestedObjects) {
    SceneRecordPointer scene(read(String(TRIANGLE) + "o body\no arm\nf a b c\no\nf a b c\no\n"));
    EXPECT_EQ(scene->openedObjects, 2);
    EXPECT_EQ(scene->closedObjects, 2);
    EXPECT_EQ(scene->faces.size(), 2);
}

// o: the object name is the entity's argument, also on a continued line or
// after several blanks
TEST(MgfReaderSpecification, ObjectNameIsTheArgument) {
    SceneRecordPointer scene(read(String(TRIANGLE) + "o \\\nbody\nf a b c\no\no  \tarm  \nf a b c\no\n"));
    ASSERT_EQ(scene->keptSurfaceNames.size(), 2);
    EXPECT_STREQ(scene->keptSurfaceNames.get(0).c_str(), "body");
    EXPECT_STREQ(scene->keptSurfaceNames.get(1).c_str(), "arm");
}

// m: default material is a perfect black absorber, and templates
TEST(MgfReaderSpecification, MaterialTemplateAndReselection) {
    SceneRecordPointer scene(read(String(TRIANGLE) +
        "m a =\n c\n rd .5\nf a b c\n"
        "m b = a\nf a b c\n"
        "m a\nf a b c\n"
        "m\nf a b c\n"));
    ASSERT_EQ(scene->faces.size(), 4);
    const MgfMaterialRecord &a = scene->materials.get(scene->faces.get(0).material);
    const MgfMaterialRecord &b = scene->materials.get(scene->faces.get(1).material);
    EXPECT_STREQ(a.name.c_str(), "a");
    EXPECT_STREQ(b.name.c_str(), "b");
    EXPECT_NEAR(MgfReaderTestSupport::gray(b.reflectionDiffuse), 0.5, 1e-6);
    EXPECT_EQ(scene->faces.get(2).material, scene->faces.get(0).material);
    const MgfMaterialRecord &unnamed = scene->materials.get(scene->faces.get(3).material);
    EXPECT_FALSE(unnamed.hasReflection);
    EXPECT_FALSE(unnamed.hasTransmission);
    EXPECT_FALSE(unnamed.hasEmission);
}

// rd, rs: photometric reflectances; roughness to Phong exponent (0.6/alpha)^2
TEST(MgfReaderSpecification, Reflectances) {
    SceneRecordPointer scene(read(materialOnTriangle(" c\n rd .3\n rs .2 .05\n")));
    ASSERT_EQ(scene->materials.size(), 1);
    const MgfMaterialRecord &m = scene->materials.get(0);
    EXPECT_NEAR(MgfReaderTestSupport::gray(m.reflectionDiffuse), 0.3, 1e-6);
    EXPECT_NEAR(MgfReaderTestSupport::gray(m.reflectionSpecular), 0.2, 1e-6);
    EXPECT_NEAR(m.reflectionExponent, 144.0, 1e-9);
}

// td, ts, ir
TEST(MgfReaderSpecification, Transmittances) {
    SceneRecordPointer scene(read(materialOnTriangle(" ir 1.4 0\n c\n td .3\n ts .4 .05\n")));
    ASSERT_EQ(scene->materials.size(), 1);
    const MgfMaterialRecord &m = scene->materials.get(0);
    ASSERT_TRUE(m.hasTransmission);
    EXPECT_NEAR(MgfReaderTestSupport::gray(m.transmissionDiffuse), 0.3, 1e-6);
    EXPECT_NEAR(MgfReaderTestSupport::gray(m.transmissionSpecular), 0.4, 1e-6);
    EXPECT_NEAR(m.transmissionExponent, 144.0, 1e-9);
    EXPECT_DOUBLE_EQ(m.refractionIndexReal, 1.4);
    EXPECT_DOUBLE_EQ(m.refractionIndexImaginary, 0.0);
}

// ir: complex index of refraction
TEST(MgfReaderSpecification, ComplexRefractionIndex) {
    SceneRecordPointer scene(read(materialOnTriangle(" ir .770058 6.08351\n c\n ts .5 0\n")));
    ASSERT_EQ(scene->materials.size(), 1);
    EXPECT_DOUBLE_EQ(scene->materials.get(0).refractionIndexReal, 0.770058);
    EXPECT_DOUBLE_EQ(scene->materials.get(0).refractionIndexImaginary, 6.08351);
}

// ed: emittance in lumen per square meter, in watts through the efficacy of
// its color
TEST(MgfReaderSpecification, Emittance) {
    SceneRecordPointer scene(read(materialOnTriangle(" c\n ed 100\n")));
    ASSERT_EQ(scene->materials.size(), 1);
    ASSERT_TRUE(scene->materials.get(0).hasEmission);
    const double colorEfficacyInLumensPerWatt = scene->materials.get(0).mgf.getDiffuseEmission().getColor()
        .withRepresentation(MgfColor::EFFICACY_IS_SET).getEfficacyInLumensPerWatt();
    EXPECT_NEAR(MgfReaderTestSupport::gray(scene->materials.get(0).emissionDiffuse) * colorEfficacyInLumensPerWatt, 100.0, 1e-6);
}

// sides: two-sided by default, one-sided surfaces have no back face
TEST(MgfReaderSpecification, Sides) {
    SceneRecordPointer scene(read(String(TRIANGLE) +
        "m two =\n c\n rd .5\nf a b c\n"
        "m one =\n sides 1\n c\n rd .5\nf a b c\n"));
    ASSERT_EQ(scene->faces.size(), 2);
    EXPECT_TRUE(scene->faces.get(0).withBackFace);
    EXPECT_FALSE(scene->materials.get(scene->faces.get(0).material).sided);
    EXPECT_FALSE(scene->faces.get(1).withBackFace);
    EXPECT_TRUE(scene->materials.get(scene->faces.get(1).material).sided);
}

// c, cxy: named colors and templates
TEST(MgfReaderSpecification, NamedColorAndTemplate) {
    SceneRecordPointer scene(read(String(TRIANGLE) +
        "c red =\n cxy .64 .33\n"
        "c alias = red\n"
        "m m1 =\n c red\n rd .2\nf a b c\n"
        "m m2 =\n c alias\n rd .2\nf a b c\n"
        "m m3 =\n c\n rd .2\nf a b c\n"));
    ASSERT_EQ(scene->materials.size(), 3);
    const double *red = scene->materials.get(0).reflectionDiffuse;
    const double *alias = scene->materials.get(1).reflectionDiffuse;
    const double *grey = scene->materials.get(2).reflectionDiffuse;
    EXPECT_GT(red[0], red[1]);
    EXPECT_GT(red[0], red[2]);
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_DOUBLE_EQ(alias[i], red[i]);
    }
    // The unnamed color is neutral grey, with the same luminance
    EXPECT_NEAR(MgfReaderTestSupport::gray(grey), 0.2, 1e-6);
    EXPECT_NEAR(MgfReaderTestSupport::gray(red), MgfReaderTestSupport::gray(grey), 1e-6);
}

// cxy: x, y "must fit within the curve of the visible spectrum"
TEST(MgfReaderSpecification, SpectralLocus) {
    // Spectral colors (CIE 1931: 450, 515.5 between two samples, 520, 600
    // and 700 nm), the middle of the line of purples and white are inside
    EXPECT_TRUE(MgfColor::isInsideSpectralLocus(0.15664, 0.01771));
    EXPECT_TRUE(MgfColor::isInsideSpectralLocus((0.03885 + 0.04533) / 2.0, (0.81202 + 0.81939) / 2.0));
    EXPECT_TRUE(MgfColor::isInsideSpectralLocus(0.07430, 0.83380));
    EXPECT_TRUE(MgfColor::isInsideSpectralLocus(0.62704, 0.37249));
    EXPECT_TRUE(MgfColor::isInsideSpectralLocus(0.73469, 0.26531));
    EXPECT_TRUE(MgfColor::isInsideSpectralLocus((0.17556 + 0.73469) / 2.0, (0.00529 + 0.26531) / 2.0));
    EXPECT_TRUE(MgfColor::isInsideSpectralLocus(1.0 / 3.0, 1.0 / 3.0));
    // Just outside: 0.001 beyond 520 nm, and yellow 0.5 0.5
    EXPECT_FALSE(MgfColor::isInsideSpectralLocus(0.07430, 0.83480));
    EXPECT_FALSE(MgfColor::isInsideSpectralLocus(0.5, 0.5));
    // Inside the triangle x, y >= 0, x + y <= 1, outside the locus
    EXPECT_FALSE(MgfColor::isInsideSpectralLocus(0.0, 0.38));
    EXPECT_FALSE(MgfColor::isInsideSpectralLocus(0.75, 0.1));
    EXPECT_FALSE(MgfColor::isInsideSpectralLocus(0.4, 0.0));
    EXPECT_FALSE(MgfColor::isInsideSpectralLocus(0.0, 1.0));
    EXPECT_FALSE(MgfColor::isInsideSpectralLocus(0.0, 0.0));
}

// cxy outside the locus: a warning that keeps the color, as other readers
// accept it; an error in strict mode, which leaves the color unchanged
TEST(MgfReaderSpecification, CxyOutsideTheLocus) {
    const String scene = String(TRIANGLE) +
        "c named =\n cxy .3 .3\n"
        "m m1 =\n c named\n rd .5\nf a b c\n"
        "c named\n cxy 0 .38\n"
        "m m2 =\n c named\n rd .5\nf a b c\n";
    SceneRecordPointer lenient(read(scene));
    ASSERT_EQ(lenient->materials.size(), 2);
    EXPECT_EQ(lenient->materials.get(1).mgf.getDiffuseReflection().getColor().getChromaticityX(), 0.0);
    EXPECT_EQ(lenient->materials.get(1).mgf.getDiffuseReflection().getColor().getChromaticityY(), 0.38);

    MgfReaderConfiguration configuration;
    configuration.setStrict(TRUE);
    SceneRecordPointer strict(MgfReaderTestSupport::read(scene, configuration));
    ASSERT_EQ(strict->materials.size(), 1);
    EXPECT_EQ(strict->faces.size(), 1);
    EXPECT_EQ(strict->materials.get(0).mgf.getDiffuseReflection().getColor().getChromaticityX(), 0.3);
}

// cxy outside the triangle is an error and leaves the color unchanged
TEST(MgfReaderSpecification, CxyOutsideTheTriangle) {
    MgfColor color;
    ASSERT_EQ(color.setChromaticity(0.3, 0.3), (int)(MgfError::MGF_OK));
    EXPECT_EQ(color.setChromaticity(0.8, 0.8), (int)(MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL));
    EXPECT_EQ(color.setChromaticity(-0.1, 0.3), (int)(MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL));
    EXPECT_EQ(color.getChromaticityX(), 0.3);
    EXPECT_EQ(color.getChromaticityY(), 0.3);
}

// cspec: a flat spectrum is equal-energy grey; a long wave spectrum is red
TEST(MgfReaderSpecification, SpectralColor) {
    SceneRecordPointer scene(read(String(TRIANGLE) +
        "m grey =\n c\n rd .4\nf a b c\n"
        "m flat =\n c\n cspec 380 780 1 1 1 1 1 1 1 1 1\n rd .4\nf a b c\n"
        "m red =\n c\n cspec 600 700 1 1 1\n rd .4\nf a b c\n"));
    ASSERT_EQ(scene->materials.size(), 3);
    const double *grey = scene->materials.get(0).reflectionDiffuse;
    const double *flat = scene->materials.get(1).reflectionDiffuse;
    const double *red = scene->materials.get(2).reflectionDiffuse;
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_NEAR(flat[i], grey[i], 2e-3);
    }
    EXPECT_GT(red[0], red[1]);
    EXPECT_GT(red[0], red[2]);
}

// cct: black body color; a cool body is red, a hot one blue
TEST(MgfReaderSpecification, ColorTemperature) {
    SceneRecordPointer scene(read(String(TRIANGLE) +
        "m warm =\n c\n cct 2000\n rd .4\nf a b c\n"
        "m cold =\n c\n cct 20000\n rd .4\nf a b c\n"));
    ASSERT_EQ(scene->materials.size(), 2);
    const double *warm = scene->materials.get(0).reflectionDiffuse;
    const double *cold = scene->materials.get(1).reflectionDiffuse;
    EXPECT_GT(warm[0], warm[2]);
    EXPECT_GT(cold[2], cold[0]);
    EXPECT_NEAR(MgfReaderTestSupport::gray(warm), 0.4, 1e-3);
    EXPECT_NEAR(MgfReaderTestSupport::gray(cold), 0.4, 1e-3);
}

// cmix: the mix of a color with itself is that color, for CIE and spectral colors;
// a mix of red and blue lies between them
TEST(MgfReaderSpecification, ColorMix) {
    SceneRecordPointer scene(read(String(TRIANGLE) +
        "c red =\n cxy .64 .33\n"
        "c blue =\n cxy .15 .06\n"
        "c redTwice =\n cmix 1 red 3 red\n"
        "c purple =\n cmix 1 red 1 blue\n"
        "c long =\n cspec 600 700 1 1 1\n"
        "c longTwice =\n cmix 2 long 1 long\n"
        "m m1 =\n c red\n rd .2\nf a b c\n"
        "m m2 =\n c redTwice\n rd .2\nf a b c\n"
        "m m3 =\n c purple\n rd .2\nf a b c\n"
        "m m4 =\n c long\n rd .2\nf a b c\n"
        "m m5 =\n c longTwice\n rd .2\nf a b c\n"));
    ASSERT_EQ(scene->materials.size(), 5);
    const double *red = scene->materials.get(0).reflectionDiffuse;
    const double *redTwice = scene->materials.get(1).reflectionDiffuse;
    const double *purple = scene->materials.get(2).reflectionDiffuse;
    const double *longWave = scene->materials.get(3).reflectionDiffuse;
    const double *longTwice = scene->materials.get(4).reflectionDiffuse;
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_NEAR(redTwice[i], red[i], 1e-9);
        EXPECT_NEAR(longTwice[i], longWave[i], 1e-3);
    }
    EXPECT_GT(purple[0], purple[1]);
    EXPECT_GT(purple[2], purple[1]);
}

// ies: a light distribution file, which the reader skips with a warning; the rest of the scene is read
TEST(MgfReaderSpecification, IesIsSkipped) {
    SceneRecordPointer scene(read(String(TRIANGLE) + "ies lamp.ies -m .5\nf a b c\n"));
    EXPECT_EQ(scene->faces.size(), 1);
}

// prism: the specification's unit cube; closed, outward, or inward for a negative length
TEST(MgfReaderSpecification, Prism) {
    const String base =
        "v cv0 =\n p 0 0 0\nv cv1 =\n p 0 1 0\nv cv2 =\n p 1 1 0\nv cv3 =\n p 1 0 0\n";
    int outward;
    int inward;

    SceneRecordPointer cube(read(base + "prism cv0 cv1 cv2 cv3 1\n"));
    ASSERT_FALSE(cube->faces.isEmpty());
    EXPECT_NEAR(cube->totalArea(), 6.0, 1e-9);
    countOrientation(*cube, Vector3Dd(0.5, 0.5, 0.5), &outward, &inward);
    EXPECT_EQ(inward, 0);
    EXPECT_EQ(outward, (int)(cube->faces.size()));

    SceneRecordPointer inverted(read(base + "prism cv0 cv1 cv2 cv3 -1\n"));
    ASSERT_FALSE(inverted->faces.isEmpty());
    EXPECT_NEAR(inverted->totalArea(), 6.0, 1e-9);
    countOrientation(*inverted, Vector3Dd(0.5, 0.5, -0.5), &outward, &inward);
    EXPECT_EQ(outward, 0);
    EXPECT_EQ(inward, (int)(inverted->faces.size()));
}

// sph: outward, or inward for a negative radius
TEST(MgfReaderSpecification, Sphere) {
    int outward;
    int inward;
    SceneRecordPointer sphere(read("v c =\n p 1 2 3\nsph c 2\n"));
    expectTessellatedArea(*sphere, 4.0 * PI * 4.0);
    countOrientation(*sphere, Vector3Dd(1.0, 2.0, 3.0), &outward, &inward);
    EXPECT_EQ(inward, 0);

    SceneRecordPointer inverted(read("v c =\n p 1 2 3\nsph c -2\n"));
    countOrientation(*inverted, Vector3Dd(1.0, 2.0, 3.0), &outward, &inward);
    EXPECT_EQ(outward, 0);
    EXPECT_GT(inward, 0);
}

// cyl: open, outward, or inward for a negative radius
TEST(MgfReaderSpecification, Cylinder) {
    int outward;
    int inward;
    const String ends = "v v1 =\n p 0 0 0\nv v2 =\n p 0 0 3\n";
    SceneRecordPointer cylinder(read(ends + "cyl v1 1 v2\n"));
    expectTessellatedArea(*cylinder, 2.0 * PI * 1.0 * 3.0);
    countOrientation(*cylinder, Vector3Dd(0.0, 0.0, 1.5), &outward, &inward);
    EXPECT_EQ(inward, 0);

    SceneRecordPointer inverted(read(ends + "cyl v1 -1 v2\n"));
    countOrientation(*inverted, Vector3Dd(0.0, 0.0, 1.5), &outward, &inward);
    EXPECT_EQ(outward, 0);
    EXPECT_GT(inward, 0);
}

// cone: open, one radius may be zero
TEST(MgfReaderSpecification, Cone) {
    int outward;
    int inward;
    SceneRecordPointer cone(read("v v1 =\n p 0 0 0\nv v2 =\n p 0 0 4\ncone v1 3 v2 0\n"));
    // Lateral area pi r s, slant s = 5
    expectTessellatedArea(*cone, PI * 3.0 * 5.0);
    countOrientation(*cone, Vector3Dd(0.0, 0.0, 1.0), &outward, &inward);
    EXPECT_EQ(inward, 0);
}

// ring: faces along the center's normal
TEST(MgfReaderSpecification, Ring) {
    long i;
    SceneRecordPointer ring(read("v c =\n p 0 0 1\n n 0 0 1\nring c 1 2\n"));
    expectTessellatedArea(*ring, PI * (4.0 - 1.0));
    for ( i = 0; i < ring->faces.size(); i++ ) {
        expectPoint(ring->faceNormal(ring->faces.get(i)), 0.0, 0.0, 1.0);
    }
    SceneRecordPointer disk(read("v c =\n p 0 0 1\n n 0 0 -1\nring c 0 2\n"));
    expectTessellatedArea(*disk, PI * 4.0);
    for ( i = 0; i < disk->faces.size(); i++ ) {
        expectPoint(disk->faceNormal(disk->faces.get(i)), 0.0, 0.0, -1.0);
    }
}

// torus: outward, or inward for negative radii
TEST(MgfReaderSpecification, Torus) {
    long i;
    int outward;
    int inward;
    SceneRecordPointer torus(read("v c =\n p 0 0 0\n n 0 0 1\ntorus c 1 3\n"));
    // Tube radius 1 around a circle of radius 2
    expectTessellatedArea(*torus, 4.0 * PI * PI * 2.0 * 1.0);
    ASSERT_FALSE(torus->faces.isEmpty());
    outward = 0;
    inward = 0;
    for ( i = 0; i < torus->faces.size(); i++ ) {
        // Away from the tube's center line
        const Vector3Dd p = centroid(*torus, torus->faces.get(i));
        const double radial = Math::sqrt(p.x() * p.x() + p.y() * p.y());
        const Vector3Dd tubeCenter(2.0 * p.x() / radial, 2.0 * p.y() / radial, 0.0);
        const double side = torus->faceNormal(torus->faces.get(i)).dotProduct(p.subtract(tubeCenter));
        if ( side > 0.0 ) {
            outward++;
        } else {
            inward++;
        }
    }
    EXPECT_EQ(inward, 0);

    SceneRecordPointer inverted(read("v c =\n p 0 0 0\n n 0 0 1\ntorus c -1 -3\n"));
    EXPECT_EQ(inverted->faces.size(), torus->faces.size());
    for ( i = 0; i < inverted->faces.size(); i++ ) {
        const Vector3Dd p = centroid(*inverted, inverted->faces.get(i));
        const double radial = Math::sqrt(p.x() * p.x() + p.y() * p.y());
        const Vector3Dd tubeCenter(2.0 * p.x() / radial, 2.0 * p.y() / radial, 0.0);
        EXPECT_LT(inverted->faceNormal(inverted->faces.get(i)).dotProduct(p.subtract(tubeCenter)), 0.0);
    }
}

/** Emitted power (in the builder's units) and number of the faces whose material emits */
static double
emittedPower(const MgfSceneRecord &scene, int *emittingFaces) {
    double power = 0.0;
    *emittingFaces = 0;
    for ( long i = 0; i < scene.faces.size(); i++ ) {
        const MgfMaterialRecord &material = scene.materials.get(scene.faces.get(i).material);
        if ( material.hasEmission ) {
            power += scene.faceArea(scene.faces.get(i)) * MgfReaderTestSupport::gray(material.emissionDiffuse);
            (*emittingFaces)++;
        }
    }
    return power;
}

static MgfReaderConfiguration
divisions(int lights, int reflectors) {
    MgfReaderConfiguration configuration;
    configuration.setLightQuarterCircleDivs(lights);
    configuration.setReflectorQuarterCircleDivs(reflectors);
    return configuration;
}

static const char *const LAMP = "m lamp =\n c\n ed 100\n";
static const char *const WHITE = "m white =\n c\n rd .5\n";

// Lights (emitting materials) and reflectors take their own quarter circle
// divisions: a sphere has 4n x 2n faces for n divisions
TEST(MgfReaderSpecification, LightsAndReflectorsTakeTheirOwnDivisions) {
    const String scene = String(LAMP) + "v c =\n p 0 0 0\nsph c 1\n"
        + WHITE + "v d =\n p 5 0 0\nsph d 1\n";
    SceneRecordPointer classic(MgfReaderTestSupport::read(scene, divisions(4, 4)));
    SceneRecordPointer coarse(MgfReaderTestSupport::read(scene, divisions(1, 4)));
    int lightFaces;
    emittedPower(*classic, &lightFaces);
    EXPECT_EQ(lightFaces, 16 * 8);
    EXPECT_EQ(classic->faces.size(), 2 * 16 * 8);
    emittedPower(*coarse, &lightFaces);
    EXPECT_EQ(lightFaces, 4 * 2);
    EXPECT_EQ(coarse->faces.size(), 4 * 2 + 16 * 8);

    SceneRecordPointer fine(MgfReaderTestSupport::read(scene, divisions(4, 2)));
    emittedPower(*fine, &lightFaces);
    EXPECT_EQ(lightFaces, 16 * 8);
    EXPECT_EQ(fine->faces.size(), 16 * 8 + 8 * 4);
}

// A light tessellated with other divisions than the reflectors keeps the
// power it has with theirs, on every curved primitive; with equal divisions
// its material is the one written
TEST(MgfReaderSpecification, TessellatedLightKeepsItsPower) {
    const char *primitives[] = {
        "v c =\n p 0 0 0\nsph c 1\n",
        "v v1 =\n p 0 0 0\nv v2 =\n p 0 0 3\ncyl v1 1 v2\n",
        "v v1 =\n p 0 0 0\nv v2 =\n p 0 0 4\ncone v1 3 v2 1\n",
        "v c =\n p 0 0 1\n n 0 0 1\nring c 1 2\n",
        "v c =\n p 0 0 0\n n 0 0 1\ntorus c 1 3\n"
    };
    for ( long k = 0; k < (long)(sizeof(primitives) / sizeof(primitives[0])); k++ ) {
        const String scene = String(LAMP) + primitives[k];
        SceneRecordPointer classic(MgfReaderTestSupport::read(scene, divisions(4, 4)));
        int classicFaces;
        const double classicPower = emittedPower(*classic, &classicFaces);
        ASSERT_GT(classicPower, 0.0);
        EXPECT_STREQ(classic->materials.get(classic->faces.get(0).material).name.c_str(), "lamp");
        for ( int lights = 1; lights <= 3; lights++ ) {
            SceneRecordPointer coarse(MgfReaderTestSupport::read(scene, divisions(lights, 4)));
            int coarseFaces;
            const double coarsePower = emittedPower(*coarse, &coarseFaces);
            EXPECT_LT(coarseFaces, classicFaces);
            EXPECT_LT(coarse->totalArea(), classic->totalArea());
            EXPECT_NEAR(coarsePower, classicPower, 1e-12 * classicPower);
            EXPECT_STREQ(coarse->materials.get(coarse->faces.get(0).material).name.c_str(), "lamp (tessellated light)");
        }
    }
}

// After a tessellated light, the faces of its material and of the others
// have the materials written: the scaled one is never found by its name
TEST(MgfReaderSpecification, TessellatedLightLeavesTheMaterialsAsWritten) {
    long i;
    const String scene = String(TRIANGLE) + LAMP + "f a b c\n"
        + "v s =\n p 0 0 5\nsph s 1\n"
        + "f a b c\n"
        + WHITE + "f a b c\n"
        + "m lamp\nf a b c\n"
        + "sph s 1\n"
        + "m lamp\n ed 50\nsph s 1\nf a b c\n";
    SceneRecordPointer classic(MgfReaderTestSupport::read(scene, divisions(4, 4)));
    SceneRecordPointer coarse(MgfReaderTestSupport::read(scene, divisions(1, 4)));
    // The triangles, in order, and their emission
    ArrayList<double> classicTriangles;
    ArrayList<double> coarseTriangles;
    ArrayList<String> coarseNames;
    for ( i = 0; i < classic->faces.size(); i++ ) {
        if ( classic->faces.get(i).points.size() == 3 && fabs(classic->faceArea(classic->faces.get(i)) - 0.5) < 1e-12 ) {
            classicTriangles.add(MgfReaderTestSupport::gray(classic->materials.get(classic->faces.get(i).material).emissionDiffuse));
        }
    }
    for ( i = 0; i < coarse->faces.size(); i++ ) {
        if ( coarse->faces.get(i).points.size() == 3 && fabs(coarse->faceArea(coarse->faces.get(i)) - 0.5) < 1e-12 ) {
            const MgfMaterialRecord &material = coarse->materials.get(coarse->faces.get(i).material);
            coarseTriangles.add(MgfReaderTestSupport::gray(material.emissionDiffuse));
            coarseNames.add(material.name);
        }
    }
    ASSERT_EQ(classicTriangles.size(), 5);
    ASSERT_EQ(coarseTriangles.size(), 5);
    for ( i = 0; i < classicTriangles.size(); i++ ) {
        EXPECT_DOUBLE_EQ(coarseTriangles.get(i), classicTriangles.get(i));
    }
    EXPECT_STREQ(coarseNames.get(0).c_str(), "lamp");
    EXPECT_STREQ(coarseNames.get(1).c_str(), "lamp");
    EXPECT_STREQ(coarseNames.get(2).c_str(), "white");
    EXPECT_STREQ(coarseNames.get(3).c_str(), "lamp");
    EXPECT_STREQ(coarseNames.get(4).c_str(), "lamp");
    EXPECT_LT(classicTriangles.get(4), classicTriangles.get(0));
    // Sums over hundreds of faces: rounding of 1e-12 relative
    int lightFaces;
    EXPECT_NEAR(emittedPower(*coarse, &lightFaces), emittedPower(*classic, &lightFaces),
        1e-10 * emittedPower(*classic, &lightFaces));
}

// The MGF material reaches the scene builder as written: the spectrum of a
// component's color, its luminous efficacy, and a complex index of
// refraction, also on an opaque material

// cspec: the spectrum is kept, cut to 380-780 nm
TEST(MgfReaderSpecification, SpectrumReachesTheBuilder) {
    SceneRecordPointer scene(read(materialOnTriangle(
        " c\n cspec 360 800 1 1 1 1 1 1 1 1 1 1 1 1 0 0 0 0 0 0 0 0 0 0 0\n rd .5\n")));
    ASSERT_EQ(scene->materials.size(), 1);
    const MgfColor &color = scene->materials.get(0).mgf.getDiffuseReflection().getColor();
    EXPECT_NE(color.getFlags() & MgfColor::DEFINED_WITH_SPECTRUM, 0);
    const int nominal = MgfColor::NOMINAL_MAXIMUM_SAMPLE_VALUE;
    EXPECT_GT(color.getSample(0), 0.99 * nominal); // 380 nm
    EXPECT_LT(color.getSample(MgfColor::NUMBER_OF_SPECTRAL_SAMPLES - 1), 0.01 * nominal); // 780 nm
    EXPECT_DOUBLE_EQ(scene->materials.get(0).mgf.getDiffuseReflection().getValue(), 0.5);
}

// cct: a black body of 3000 K is red, its spectrum rises with the wavelength
TEST(MgfReaderSpecification, BlackBodySpectrumReachesTheBuilder) {
    SceneRecordPointer scene(read(materialOnTriangle(" c\n cct 3000\n ed 10\n")));
    ASSERT_EQ(scene->materials.size(), 1);
    const MgfColor &color = scene->materials.get(0).mgf.getDiffuseEmission().getColor();
    EXPECT_LT(color.getSample(0), color.getSample(20));
    EXPECT_LT(color.getSample(20), color.getSample(MgfColor::NUMBER_OF_SPECTRAL_SAMPLES - 1));
}

// The efficacy of a color: the default (equal energy) white has 178.006 lm/W,
// a pure 555 nm green is the most efficient color
TEST(MgfReaderSpecification, EfficacyReachesTheBuilder) {
    SceneRecordPointer scene(read(String(TRIANGLE) +
        "m white =\n c\n ed 1\nf a b c\n"
        "m green =\n c\n cspec 550 560 1 1\n ed 1\nf a b c\n"));
    ASSERT_EQ(scene->materials.size(), 2);
    const int all = MgfColor::XY_IS_SET | MgfColor::SPECTRUM_IS_SET | MgfColor::EFFICACY_IS_SET;
    const MgfColor white = scene->materials.get(0).mgf.getDiffuseEmission().getColor().withRepresentation(all);
    const MgfColor green = scene->materials.get(1).mgf.getDiffuseEmission().getColor().withRepresentation(all);
    EXPECT_DOUBLE_EQ(white.getEfficacyInLumensPerWatt(), 178.006);
    EXPECT_GT(green.getEfficacyInLumensPerWatt(), 600.0);
    EXPECT_LE(green.getEfficacyInLumensPerWatt(), 683.0);
}

// ir with an imaginary part is a metal: the definition keeps it even when the
// material does not transmit. The default conversion keeps the index of
// transmitting materials only (C4)
TEST(MgfReaderSpecification, ComplexIndexOfAnOpaqueMaterial) {
    SceneRecordPointer scene(read(materialOnTriangle(" ir .2 3\n c\n rs .5 .02\n")));
    ASSERT_EQ(scene->materials.size(), 1);
    EXPECT_DOUBLE_EQ(scene->materials.get(0).mgf.getRefractionIndexReal(), 0.2);
    EXPECT_DOUBLE_EQ(scene->materials.get(0).mgf.getRefractionIndexImaginary(), 3.0);
    EXPECT_FALSE(scene->materials.get(0).hasTransmission);
    EXPECT_DOUBLE_EQ(scene->materials.get(0).refractionIndexImaginary, 0.0);
}

// rs, ts: the roughness is kept as written, beside the Phong exponent
TEST(MgfReaderSpecification, RoughnessReachesTheBuilder) {
    SceneRecordPointer scene(read(materialOnTriangle(" c\n rs .3 .05\n ts .2 .1\n")));
    ASSERT_EQ(scene->materials.size(), 1);
    EXPECT_DOUBLE_EQ(scene->materials.get(0).mgf.getSpecularReflection().getRoughness(), 0.05);
    EXPECT_DOUBLE_EQ(scene->materials.get(0).mgf.getSpecularTransmission().getRoughness(), 0.1);
    EXPECT_DOUBLE_EQ(scene->materials.get(0).mgf.getSpecularTransmission().getValue(), 0.2);
}

/** The material the converter makes of the record of a material read */
static PhongMaterial *
convert(const MgfMaterialConverter &converter, const MgfMaterialRecord &record) {
    const MgfMaterialDefinition definition(record.name, record.mgf, record.sided);
    return converter.convert(&definition, NULL);
}

// ed: "using the current color to determine the spectral characteristics".
// By default the lumens become watts through the efficacy of the color (the
// "ed" page, owner decision D6); with the option off, through the white
// efficacy of the color space
TEST(MgfReaderSpecification, EmittanceByColorEfficacyOption) {
    SceneRecordPointer scene(read(String(TRIANGLE) +
        "c green =\n cxy .3 .6\n"
        "m lamp =\n c green\n ed 100\nf a b c\n"));
    ASSERT_EQ(scene->materials.size(), 1);
    const MgfMaterialRecord &lamp = scene->materials.get(0);
    const double greenEfficacyInLumensPerWatt = lamp.mgf.getDiffuseEmission().getColor().withRepresentation(MgfColor::EFFICACY_IS_SET).getEfficacyInLumensPerWatt();

    MgfMaterialConverter converter;
    EXPECT_TRUE(converter.isEmittanceByColorEfficacy());
    PhongMaterialPointer byColor(convert(converter, lamp));
    converter.setEmittanceByColorEfficacy(FALSE);
    PhongMaterialPointer byWhite(convert(converter, lamp));
    const ColorRgb &white = byWhite->getEmission()->getDiffuse();
    const ColorRgb &own = byColor->getEmission()->getDiffuse();
    EXPECT_NEAR(own.getG() * greenEfficacyInLumensPerWatt, white.getG() * whiteEfficacyInLumensPerWatt(),
        1e-9 * white.getG() * whiteEfficacyInLumensPerWatt());
    EXPECT_LT(own.getG(), white.getG());
}

// rs: roughness 0.1 is the Phong exponent (0.6/0.1)^2 = 36 by default, and
// 2/0.1^2 = 200 with the MGF notes' conversion (MGF application notes)
TEST(MgfReaderSpecification, MgfNotesPhongExponentOption) {
    SceneRecordPointer scene(read(materialOnTriangle(" c\n rs .5 .1\n")));
    ASSERT_EQ(scene->materials.size(), 1);
    MgfMaterialConverter converter;
    // C++ port note: the converted materials are named, to be deleted (the
    // macros evaluate their arguments more than once)
    PhongMaterialPointer byDefault(convert(converter, scene->materials.get(0)));
    EXPECT_NEAR(byDefault->getReflection()->getExponent(), 36.0, 1e-9);
    converter.setMgfNotesPhongExponent(TRUE);
    PhongMaterialPointer byNotes(convert(converter, scene->materials.get(0)));
    EXPECT_NEAR(byNotes->getReflection()->getExponent(), 200.0, 1e-9);
}

// Monochrome conversion (RenderPark's --monochrome): every lobe becomes the
// gray of its color in the color space, as RenderPark's original user guide
// describes the option
TEST(MgfReaderSpecification, MonochromeOption) {
    SceneRecordPointer scene(read(String(TRIANGLE) +
        "c green =\n cxy .3 .6\n"
        "m paint =\n c green\n rd .4\n rs .2 .1\nf a b c\n"));
    ASSERT_EQ(scene->materials.size(), 1);
    MgfMaterialConverter converter;
    EXPECT_FALSE(converter.isMonochrome());
    PhongMaterialPointer colored(convert(converter, scene->materials.get(0)));
    converter.setMonochrome(TRUE);
    PhongMaterialPointer gray(convert(converter, scene->materials.get(0)));

    const ColorRgb &coloredDiffuse = colored->getReflection()->getDiffuse();
    EXPECT_GT(coloredDiffuse.getG() - coloredDiffuse.getR(), 0.01);
    const ColorRgb &diffuse = gray->getReflection()->getDiffuse();
    const ColorRgb &specular = gray->getReflection()->getNonDiffuse();
    EXPECT_DOUBLE_EQ(diffuse.getR(), diffuse.getG());
    EXPECT_DOUBLE_EQ(diffuse.getG(), diffuse.getB());
    EXPECT_GT(diffuse.getR(), 0.0);
    EXPECT_DOUBLE_EQ(specular.getR(), specular.getG());
    EXPECT_DOUBLE_EQ(specular.getG(), specular.getB());
    EXPECT_GT(specular.getR(), 0.0);
}

VITRAL_TEST_MAIN()
