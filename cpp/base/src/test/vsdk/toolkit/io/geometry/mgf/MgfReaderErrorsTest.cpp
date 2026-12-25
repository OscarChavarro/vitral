/**
What the MGF reader does with wrong input, and the entity forms that the
specification tests (MgfReaderSpecificationTest) do not use: the status of
each wrong line, faces that are skipped, contexts without a name, rotations,
nested mirrors, objects left open and included files.
*/

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfColor.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfError.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfFileIncludeResolver.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReader.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderTestSupport.h"

namespace {

// Named contexts for the wrong lines: three vertices of a triangle, one that
// makes a crossed quadrilateral, two with and without normal, a color, a material
const char *const CONTEXTS =
    "v a =\n p 0 0 0\nv b =\n p 1 0 0\nv c =\n p 0 1 0\nv d =\n p 2 3 0\n"
    "v z =\n p 0 0 0\n n 0 0 1\nv y =\n p 0 0 1\n"
    "c r =\n cxy .6 .3\nm m =\n";

class FilesInMemory final : public MgfIncludeResolver {
  public:
    PersistenceElement *open(const java::String &name) override {
        const char *text = name.equals("good.mgf") ? "f a b c\n" : (name.equals("bad.mgf") ? "p 1\n" :
            (name.equals("close.mgf") ? "xf\n" : nullptr));
        return text == nullptr ? nullptr : ofText(text);
    }

    /// The element reads the text in place: it must live as long
    static PersistenceElement *ofText(const char *text) {
        return FilePersistenceElement::ofBytes(reinterpret_cast<const unsigned char *>(text), static_cast<int>(std::strlen(text)));
    }
};

int
statusOf(const std::string &text, MgfSceneRecord *record, const MgfReaderConfiguration &configuration = MgfReaderConfiguration()) {
    FilesInMemory files;
    std::unique_ptr<PersistenceElement> source(FilesInMemory::ofText(text.c_str()));
    return MgfReader::read(source.get(), "scene.mgf", &files, configuration, record);
}

std::unique_ptr<MgfSceneRecord>
read(const std::string &text) {
    std::unique_ptr<MgfSceneRecord> scene(new MgfSceneRecord());
    EXPECT_EQ(statusOf(text, scene.get()), MgfError::MGF_OK);
    return scene;
}

void
expectPoint(const Vector3Dd &p, double x, double y, double z) {
    EXPECT_NEAR(p.x(), x, 1e-9);
    EXPECT_NEAR(p.y(), y, 1e-9);
    EXPECT_NEAR(p.z(), z, 1e-9);
}

/** A face with the given corners on the plane of two axes (0: x, 1: y, 2: z), right handed */
std::string
polygonOn(int first, int second, const std::vector<std::pair<double, double> > &corners) {
    std::string text;
    std::string face = "f";
    for ( size_t i = 0; i < corners.size(); i++ ) {
        double p[3] = {1.0, 1.0, 1.0};
        p[first] = corners[i].first;
        p[second] = corners[i].second;
        const std::string name = "q" + std::to_string(i);
        text += "v " + name + " =\n p " + std::to_string(p[0]) + " " + std::to_string(p[1]) + " " + std::to_string(p[2]) + "\n";
        face += " " + name;
    }
    return text + face + "\n";
}

class RecordedWarnings final : public MgfWarningReporter {
  public:
    std::string text;

    void warning(const char *message) override {
        text += std::string(message) + "\n";
    }
};

} // namespace

// Each wrong line stops the reading with its error
TEST(MgfReaderErrors, WrongLinesGiveTheirError) {
    const struct { const char *line; int status; } cases[] = {
        { "c c1 = c2 c3", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "cxy .3", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "cspec 400 700 1", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "cct", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "cmix 1 r", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "cmix 1 r 1", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "c r x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "cxy a .3", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "cspec a 700 1 2", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "cspec 400 700 1 x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "cct x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "cmix x r 1 r", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "cmix 1 r x r", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "c 1a", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "cspec 700 400 1 2", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "cspec 400 700 0 0", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "cct 10", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "cmix 0 r 0 r", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "c nope", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "c r = nope", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "cmix 1 nope 1 r", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "cmix 1 r 1 nope", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "m m1 = m2 m3", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "rd", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "td .1 .2", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "rs .5", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "ir 1", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "sides", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "m m x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "ed x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "rs x 0", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "rs .1 x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "ir x 0", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "sides x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "m 1a", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "rd 2", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "ed -1", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "rs 2 0", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "rs .1 -1", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "ir 0 0", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "sides 3", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "m nope", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "m m = nope", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "v v1 = v2 v3", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "p 1 2", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "n 0 1", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "v a x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "p 1 2 x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "n x 0 1", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "v 1a", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "v nope", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "v a = nope", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "f a b nope", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "sph z", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "cyl z 1", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "cone z 1 y", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "torus z 1", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "ring z 1", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "prism a b c", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "sph z x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "cone z x y 1", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "torus z x 2", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "ring z x 2", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "prism a b c x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "sph z 0", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "cone z 0 y 0", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "cone z 1 y -1", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "cone z 1 z 1", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "torus y 1 2", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "torus z 2 1", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "ring y 1 2", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "ring z -1 2", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "prism a b c 0", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "prism a a a 1", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "prism a b c d 1", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "sph nope 1", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "cone z 1 nope 1", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "torus nope 1 2", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "ring nope 1 2", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "prism a b nope 1", MgfError::MGF_ERROR_UNDEFINED_REFERENCE },
        { "o x y", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "xf -t 1 0 0 -a", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "i", MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS },
        { "o 1a", MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE },
        { "o", MgfError::MGF_ERROR_UNMATCHED_CONTEXT_CLOSE },
        { "xf", MgfError::MGF_ERROR_UNMATCHED_CONTEXT_CLOSE },
        { "i close.mgf -t 1 0 0", MgfError::MGF_ERROR_UNMATCHED_CONTEXT_CLOSE },
        { "xf -a 2 -a 2 -a 2 -a 2 -a 2 -a 2 -a 2 -a 2 -a 2", MgfError::MGF_ERROR_OUT_OF_MEMORY },
        { "xf t", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -t 1 0", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -t 1 0 x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -rx", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -ry a", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -rz", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -rq 1", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -s", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -s 0", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -mxx", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -myy", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -mzz", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -mq", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -i x", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "xf -q", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "i good.mgf -q", MgfError::MGF_ERROR_ARGUMENT_TYPE },
        { "i nope.mgf", MgfError::MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE },
        { "i bad.mgf", MgfError::MGF_ERROR_IN_INCLUDED_FILE },
        { "xf -a 2 -t 1 0 0\ni close.mgf", MgfError::MGF_ERROR_IN_INCLUDED_FILE }
    };
    MgfSceneRecord contexts;
    ASSERT_EQ(statusOf(CONTEXTS, &contexts), MgfError::MGF_OK);
    for ( const auto &each : cases ) {
        MgfSceneRecord scene;
        EXPECT_EQ(statusOf(std::string(CONTEXTS) + each.line + "\nf a b c\n", &scene), each.status) << each.line;
    }
}

TEST(MgfReaderErrors, SourceThatCanNotBeOpened) {
    MgfSceneRecord scene;
    EXPECT_EQ(MgfReader::read(nullptr, "missing.mgf", nullptr, MgfReaderConfiguration(), &scene),
        MgfError::MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE);
    // An include without a resolver
    std::unique_ptr<PersistenceElement> source(FilesInMemory::ofText("i good.mgf\n"));
    EXPECT_EQ(MgfReader::read(source.get(), "scene.mgf", nullptr, MgfReaderConfiguration(), &scene),
        MgfError::MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE);
}

// Faces that can not be made are left out and the reading goes on
TEST(MgfReaderErrors, UnusableFacesAreSkipped) {
    std::string many = "f";
    for ( int i = 0; i < 101; i++ ) {
        many += " a";
    }
    std::unique_ptr<MgfSceneRecord> scene = read(std::string(CONTEXTS) + "v e =\n p 2 0 0\n"
        "f a b\n" + many + "\nf a b e\nf a b c\n");
    ASSERT_EQ(scene->faces.size(), 1u);
    expectPoint(scene->faces[0].points[2], 0.0, 1.0, 0.0);
}

// A convex quadrilateral stays whole on any plane; a concave one is split
TEST(MgfReaderErrors, Quadrilaterals) {
    const std::vector<std::pair<double, double> > square = {{0, 0}, {2, 0}, {2, 1}, {0, 1}};
    const std::vector<std::pair<double, double> > arrow = {{0, 0}, {2, 0}, {0.5, 0.5}, {0, 2}};
    const int planes[3][2] = {{0, 1}, {1, 2}, {2, 0}};
    for ( const int (&plane)[2] : planes ) {
        const int up = 3 - plane[0] - plane[1];
        SCOPED_TRACE(up);
        std::unique_ptr<MgfSceneRecord> convex = read(polygonOn(plane[0], plane[1], square));
        ASSERT_EQ(convex->faces.size(), 1u);
        EXPECT_EQ(convex->faces[0].points.size(), 4u);
        EXPECT_NEAR(convex->totalArea(), 2.0, 1e-9);
        std::unique_ptr<MgfSceneRecord> concave = read(polygonOn(plane[0], plane[1], arrow));
        ASSERT_EQ(concave->faces.size(), 2u);
        EXPECT_NEAR(concave->totalArea(), 1.0, 1e-9);
        for ( const MgfFaceRecord &face : concave->faces ) {
            EXPECT_EQ(face.points.size(), 3u);
            expectPoint(concave->faceNormal(face), up == 0 ? 1.0 : 0.0, up == 1 ? 1.0 : 0.0, up == 2 ? 1.0 : 0.0);
        }
    }
}

// A comb: its notches must stay out of the triangles
TEST(MgfReaderErrors, PolygonWithNotchesKeepsItsArea) {
    const std::vector<std::pair<double, double> > comb = {{0, 0}, {5, 0}, {5, 3}, {4, 3}, {4, 1}, {3, 1}, {3, 3},
        {2, 3}, {2, 1}, {1, 1}, {1, 3}, {0, 3}};
    const std::vector<std::pair<double, double> > star = {{0, 0}, {3, 1}, {6, -1}, {4, 2}, {7, 5}, {3, 4}, {1, 7}, {1.5, 3}};
    const int planes[3][2] = {{0, 1}, {1, 2}, {2, 0}};
    for ( const int (&plane)[2] : planes ) {
        SCOPED_TRACE(3 - plane[0] - plane[1]);
        std::unique_ptr<MgfSceneRecord> scene = read(polygonOn(plane[0], plane[1], comb));
        EXPECT_NEAR(scene->totalArea(), 11.0, 1e-9);
        double twice = 0.0;
        for ( size_t i = 0; i < star.size(); i++ ) {
            const std::pair<double, double> &p = star[i];
            const std::pair<double, double> &next = star[(i + 1) % star.size()];
            twice += p.first * next.second - next.first * p.second;
        }
        scene = read(polygonOn(plane[0], plane[1], star));
        EXPECT_NEAR(scene->totalArea(), 0.5 * twice, 1e-9);
    }
}

// v, c and m without a name select contexts of their own: the named ones keep their values
TEST(MgfReaderErrors, ContextsWithoutAName) {
    std::unique_ptr<MgfSceneRecord> scene = read(std::string(CONTEXTS) +
        "v c\nv\n p 7 8 9\n"
        "c\nm m\n rd .3\nm\n rd .9\nm m\nf a b c\n");
    ASSERT_EQ(scene->faces.size(), 1u);
    expectPoint(scene->faces[0].points[2], 0.0, 1.0, 0.0);
    ASSERT_FALSE(scene->materials.empty());
    EXPECT_NEAR(MgfReaderTestSupport::gray(scene->materials.back().reflectionDiffuse), 0.3, 1e-3);
}

// xf -rx -ry: rotations by the right hand rule, -my, and a mirror inside another one
TEST(MgfReaderErrors, RotationsAndMirrors) {
    std::unique_ptr<MgfSceneRecord> scene = read(std::string(CONTEXTS) +
        "xf -rx 90\nf a b c\nxf\n"
        "xf -ry 90\nf a b c\nxf\n"
        "xf -my\nf a b c\nxf\n"
        "xf -my\nxf -mx -t 5 0 0\nf a b c\nxf\nxf\n");
    ASSERT_EQ(scene->faces.size(), 4u);
    expectPoint(scene->faces[0].points[1], 1.0, 0.0, 0.0);
    expectPoint(scene->faces[0].points[2], 0.0, 0.0, 1.0);
    expectPoint(scene->faces[1].points[1], 0.0, 0.0, -1.0);
    expectPoint(scene->faces[1].points[2], 0.0, 1.0, 0.0);
    expectPoint(scene->faces[2].points[2], 0.0, -1.0, 0.0);
    EXPECT_TRUE(scene->faces[2].reversed);
    // Two mirrors give back the orientation
    expectPoint(scene->faces[3].points[1], 4.0, 0.0, 0.0);
    expectPoint(scene->faces[3].points[2], 5.0, -1.0, 0.0);
    EXPECT_FALSE(scene->faces[3].reversed);
}

// Objects deeper than the builder accepts are reported; the faces are read
TEST(MgfReaderErrors, ObjectsNestedTooDeep) {
    std::string text = CONTEXTS;
    for ( int i = 0; i < 101; i++ ) {
        text += "o deep\n";
    }
    text += "f a b c\n";
    for ( int i = 0; i < 101; i++ ) {
        text += "o\n";
    }
    std::unique_ptr<MgfSceneRecord> scene = read(text);
    EXPECT_EQ(scene->openedObjects, 101);
    EXPECT_EQ(scene->closedObjects, 101);
    EXPECT_EQ(scene->faces.size(), 1u);
}

TEST(MgfReaderErrors, ObjectsLeftOpenAreClosedAtTheEnd) {
    std::unique_ptr<MgfSceneRecord> scene = read(std::string(CONTEXTS) + "o outer\no inner\nf a b c\n");
    EXPECT_EQ(scene->openedObjects, 2);
    EXPECT_EQ(scene->closedObjects, 2);
    EXPECT_EQ(scene->keptSurfaces, 1);
}

// The walls of a prism take the normals of the vertices of its base, also when it is turned inwards
TEST(MgfReaderErrors, PrismWithNormals) {
    const std::string base =
        "v p0 =\n p 0 0 0\n n -1 -1 0\nv p1 =\n p 1 0 0\n n 1 -1 0\n"
        "v p2 =\n p 1 1 0\n n 1 1 0\nv p3 =\n p 0 1 0\n n -1 1 0\n";
    const char *const lengths[] = {"1", "-1"};
    for ( const char *length : lengths ) {
        SCOPED_TRACE(length);
        std::unique_ptr<MgfSceneRecord> scene = read(base + "prism p0 p1 p2 p3 " + length + "\n");
        EXPECT_NEAR(scene->totalArea(), 6.0, 1e-9);
        int walls = 0;
        for ( const MgfFaceRecord &face : scene->faces ) {
            if ( std::fabs(scene->faceNormal(face).z()) > 0.5 ) {
                continue;
            }
            walls++;
            for ( size_t k = 0; k < face.points.size(); k++ ) {
                ASSERT_TRUE(face.hasNormal[k]);
                expectPoint(face.normals[k], (face.points[k].x() > 0.5 ? 1.0 : -1.0) / std::sqrt(2.0),
                    (face.points[k].y() > 0.5 ? 1.0 : -1.0) / std::sqrt(2.0), 0.0);
            }
        }
        EXPECT_EQ(walls, 4);
    }
}

// cspec with samples closer than the ones the color keeps: they are averaged
TEST(MgfReaderErrors, FineSpectrumIsFiltered) {
    std::string samples = " cspec 380 780";
    for ( int i = 0; i <= 100; i++ ) {
        samples += i % 2 == 0 ? " .5" : " 1.5";
    }
    std::unique_ptr<MgfSceneRecord> scene = read(std::string(CONTEXTS) +
        "m fine =\n c\n" + samples + "\n rd .4\nf a b c\n"
        "m flat =\n c\n cspec 380 780 1 1\n rd .4\nf a b c\n");
    ASSERT_EQ(scene->materials.size(), 2u);
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_NEAR(scene->materials[0].reflectionDiffuse[i], scene->materials[1].reflectionDiffuse[i], 1e-2);
    }
}

// cmix of a chromaticity with a spectrum: the chromaticity needs a spectrum first
TEST(MgfReaderErrors, ChromaticityMixedWithASpectrum) {
    std::unique_ptr<MgfSceneRecord> scene = read(std::string(CONTEXTS) +
        "c green =\n cxy .3 .5\n"
        "c flat =\n cspec 380 780 1 1\n"
        "m only =\n c\n cmix 1 green 0 flat\n rd .4\nf a b c\n"
        "m half =\n c\n cmix .5 green .5 flat\n rd .4\nf a b c\n"
        "m none =\n c flat\n rd .4\nf a b c\n");
    ASSERT_EQ(scene->materials.size(), 3u);
    const double *only = scene->materials[0].reflectionDiffuse;
    const double *half = scene->materials[1].reflectionDiffuse;
    const double *none = scene->materials[2].reflectionDiffuse;
    EXPECT_GT(only[1], only[0]);
    EXPECT_GT(only[1], only[2]);
    // The green of the mix is between the ones of its colors
    EXPECT_LT(half[1], only[1]);
    EXPECT_GT(half[1], none[1]);
}

TEST(MgfReaderErrors, SampleSumOfASpectrum) {
    MgfColor color;
    ASSERT_EQ(color.setBlackBodyTemperatureInKelvin(3000.0), MgfError::MGF_OK);
    long sum = 0;
    for ( int i = 0; i < MgfColor::NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
        sum += color.getSample(i);
    }
    EXPECT_EQ(color.getSampleSum(), sum);
}

// The transmittance is scaled below 1, as the reflectance is
TEST(MgfReaderErrors, ConverterCorrectsWhatIsNotPhysical) {
    std::unique_ptr<MgfSceneRecord> scene = read(std::string(CONTEXTS) +
        "m glass =\n c\n td .9\n ts .3 0\nf a b c\n"
        "m dark =\n c\n cxy 1 0\n rd .5\nf a b c\n");
    ASSERT_EQ(scene->materials.size(), 2u);
    MgfMaterialConverter converter;
    RecordedWarnings warnings;
    const MgfMaterialDefinition glass("glass", scene->materials[0].mgf, false);
    std::unique_ptr<PhongMaterial> material(converter.convert(&glass, &warnings));
    EXPECT_EQ(warnings.text, "invalid material specification: total transmittance shall be < 1\n");
    const ColorRgb diffuse = material->getTransmission()->getDiffuse();
    const ColorRgb specular = material->getTransmission()->getNonDiffuse();
    EXPECT_NEAR(diffuse.getG() + specular.getG(), 1.0, 1e-3);
    EXPECT_NEAR(diffuse.getG(), 3.0 * specular.getG(), 1e-6);

    // A color without luminance can not have the reflectance asked for
    warnings.text = "";
    const MgfMaterialDefinition dark("dark", scene->materials[1].mgf, false);
    material.reset(converter.convert(&dark, &warnings));
    EXPECT_NE(warnings.text.find("invalid color specification (Y<=0) ... setting to black\n"), std::string::npos)
        << warnings.text;
    EXPECT_EQ(material->getReflection(), nullptr);
}

TEST(MgfReaderErrors, ConfigurationOfTheInitialMaterialAndSides) {
    MgfReaderConfiguration configuration;
    configuration.setInitialMaterial("base", true);
    MgfSceneRecord sided;
    ASSERT_EQ(statusOf(std::string(CONTEXTS) + "m\nf a b c\n", &sided, configuration), MgfError::MGF_OK);
    EXPECT_STREQ(configuration.getInitialMaterialName().c_str(), "base");
    EXPECT_TRUE(configuration.isInitialMaterialSided());

    MgfReaderConfiguration single;
    single.setSingleSided(true);
    MgfSceneRecord scene;
    ASSERT_EQ(statusOf(std::string(CONTEXTS) + "m two =\n sides 2\n c\n rd .5\nf a b c\n", &scene, single), MgfError::MGF_OK);
    ASSERT_EQ(scene.materials.size(), 1u);
    EXPECT_TRUE(scene.materials[0].sided);
}

// Included files are found beside the one that includes them
TEST(MgfReaderErrors, IncludesFromFiles) {
    const char *folder = std::getenv("TMPDIR");
    std::string path = std::string(folder != nullptr && folder[0] != '\0' ? folder : "/tmp") + "/vitralMgfXXXXXX";
    ASSERT_NE(mkdtemp(&path[0]), nullptr);
    const std::string part = path + "/part.mgf";
    FILE *file = std::fopen(part.c_str(), "wb");
    ASSERT_NE(file, nullptr);
    std::fputs("v a =\n p 0 0 0\nv b =\n p 1 0 0\nv c =\n p 0 1 0\nf a b c\n", file);
    std::fclose(file);

    MgfFileIncludeResolver files;
    MgfSceneRecord scene;
    std::unique_ptr<PersistenceElement> source(FilesInMemory::ofText("i part.mgf\n"));
    const int found = MgfReader::read(source.get(), java::String((path + "/main.mgf").c_str()), &files, MgfReaderConfiguration(), &scene);
    std::remove(part.c_str());
    MgfSceneRecord empty;
    source.reset(FilesInMemory::ofText("i part.mgf\n"));
    const int missing = MgfReader::read(source.get(), java::String((path + "/main.mgf").c_str()), &files, MgfReaderConfiguration(), &empty);
    std::remove(path.c_str());

    EXPECT_EQ(found, MgfError::MGF_OK);
    EXPECT_EQ(scene.faces.size(), 1u);
    EXPECT_EQ(missing, MgfError::MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE);

    // A gzip file is read inflated
    std::unique_ptr<PersistenceElement> compressed(files.open(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl.gz"));
    ASSERT_NE(compressed, nullptr);
    int first = 0;
    ASSERT_EQ(compressed->readUInt8(&first), PERSISTENCE_OK);
    EXPECT_EQ(first, '#');
}
