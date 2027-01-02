#include <algorithm>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderTestSupport.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfWarningReporter.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfWriter.h"

static const ColorRgb BLACK(0.0, 0.0, 0.0);
static const ColorRgb GRAY(0.5, 0.5, 0.5);

static java::ArrayList<Vector3Dd> polygon(std::initializer_list<Vector3Dd> corners) {
    java::ArrayList<Vector3Dd> result;
    for ( const Vector3Dd &corner : corners ) {
        result.add(corner);
    }
    return result;
}

static const java::ArrayList<Vector3Dd> SQUARE = polygon({Vector3Dd(0.0, 0.0, 0.0), Vector3Dd(2.0, 0.0, 0.0),
    Vector3Dd(2.0, 2.0, 0.0), Vector3Dd(0.0, 2.0, 0.0)});

class WarningCounter final : public MgfWarningReporter {
  public:
    int count = 0;

    void warning(const char * /*message*/) override { count++; }
};

/* What MgfWriter writes is what MgfReader gives back */
class MgfWriterTest : public ::testing::Test {
  protected:
    java::ByteArrayOutputStream file;
    FilePersistenceElement element;
    MgfWriter writer;

    MgfWriterTest() : element(&file), writer(&element) {}

    std::string text() const {
        return std::string(reinterpret_cast<const char *>(file.toByteArray()), file.size());
    }

    static void expectColor(const double *color, const ColorRgb &expected) {
        const double tolerance = 2.0e-6*std::max(1.0, expected.getR() + expected.getG() + expected.getB());
        EXPECT_NEAR(color[0], expected.getR(), tolerance);
        EXPECT_NEAR(color[1], expected.getG(), tolerance);
        EXPECT_NEAR(color[2], expected.getB(), tolerance);
    }
};

TEST_F(MgfWriterTest, given_facesInObjects_when_readBack_then_theyAreTheSame) {
    // 1. Arrange
    const java::ArrayList<Vector3Dd> wall = polygon({Vector3Dd(0.0, 2.0, 0.0), Vector3Dd(2.0, 2.0, 0.0),
        Vector3Dd(-0.0000001, 2.0, 3.123456)});

    // 2. Action
    writer.writeComment("Two objects\nwith one material");
    writer.defineMaterial("gray", GRAY, BLACK);
    writer.defineMaterial("white", ColorRgb(0.9, 0.9, 0.9), BLACK);
    writer.beginObject("room-1");
    writer.writeFace("gray", SQUARE);
    writer.writeFace("white", wall);
    writer.endObject();
    writer.beginObject("room-2");
    writer.writeFace("gray", wall);
    writer.endObject();
    const std::unique_ptr<MgfSceneRecord> scene(MgfReaderTestSupport::read(text()));

    // 3. Assert
    ASSERT_EQ(scene->faces.size(), 3u);
    const std::vector<Vector3Dd> points = scene->facePoints(scene->faces[0]);
    ASSERT_EQ((long)points.size(), SQUARE.size());
    for ( long i = 0; i < SQUARE.size(); i++ ) {
        EXPECT_LT(points[i].subtract(SQUARE.get(i)).length(), 1.0e-9);
    }
    EXPECT_NEAR(scene->faceNormal(scene->faces[0]).z(), 1.0, 1.0e-9);
    EXPECT_NEAR(scene->totalArea(), 4.0 + 2.0*3.123456, 1.0e-5);
    const char *const names[] = {"gray", "white", "gray"};
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_FALSE(scene->faces[i].withBackFace);
        EXPECT_EQ(scene->materials[scene->faces[i].material].name, names[i]);
    }
    EXPECT_EQ(scene->keptSurfaceNames.front(), "room-1");
    EXPECT_EQ(scene->keptSurfaceNames.back(), "room-2");
    EXPECT_EQ(scene->openedObjects, 2);
    EXPECT_EQ(scene->closedObjects, 2);
    // The corners that are in the same place are one vertex
    const std::string written = "\n" + text();
    int vertices = 0;
    for ( size_t at = written.find("\nv "); at != std::string::npos; at = written.find("\nv ", at + 1) ) {
        vertices++;
    }
    EXPECT_EQ(vertices, 5);
}

TEST_F(MgfWriterTest, given_colors_when_readBack_then_theyAreTheSameWithoutWarnings) {
    // 1. Arrange: also the corners of the gamut, where rounding can go out of it
    const std::vector<ColorRgb> colors = {GRAY, BLACK, ColorRgb(0.9, 0.9, 0.9), ColorRgb(0.8, 0.0, 0.0),
        ColorRgb(0.0, 0.7, 0.0), ColorRgb(0.0, 0.0, 0.9), ColorRgb(0.6, 0.43, 0.26), ColorRgb(0.9, 0.9, 0.0),
        ColorRgb(0.0, 0.3, 0.3)};

    // 2. Action
    for ( size_t i = 0; i < colors.size(); i++ ) {
        const java::String number = java::String::valueOf((long)i);
        writer.defineMaterial("surface" + number, colors[i], BLACK);
        writer.writeFace("surface" + number, SQUARE);
        writer.defineMaterial("light" + number, BLACK, colors[i].multiply(1000.0));
        writer.writeFace("light" + number, SQUARE);
    }
    const std::unique_ptr<MgfSceneRecord> scene(MgfReaderTestSupport::read(text()));

    // 3. Assert
    ASSERT_EQ(scene->materials.size(), 2*colors.size());
    WarningCounter warnings;
    for ( size_t i = 0; i < colors.size(); i++ ) {
        const MgfMaterialRecord &surface = scene->materials[2*i];
        const MgfMaterialRecord &light = scene->materials[2*i + 1];
        EXPECT_TRUE(surface.sided);
        EXPECT_FALSE(surface.hasEmission);
        EXPECT_FALSE(light.hasReflection);
        expectColor(surface.reflectionDiffuse, colors[i]);
        expectColor(light.emissionDiffuse, colors[i].multiply(1000.0));
        for ( const MgfMaterialRecord *record : {&surface, &light} ) {
            const MgfMaterialDefinition definition(record->name.c_str(), record->mgf, true);
            std::unique_ptr<PhongMaterial>(MgfMaterialConverter().convert(&definition, &warnings));
        }
    }
    EXPECT_EQ(warnings.count, 0);
}

TEST_F(MgfWriterTest, given_whatMgfCannotHave_when_written_then_isRefused) {
    writer.defineMaterial("gray", GRAY, BLACK);
    const int length = file.size();

    EXPECT_THROW(writer.defineMaterial("gray", GRAY, BLACK), java::IllegalArgumentException);
    EXPECT_THROW(writer.defineMaterial("two words", GRAY, BLACK), java::IllegalArgumentException);
    EXPECT_THROW(writer.defineMaterial("mirror", ColorRgb(1.0, 1.0, 1.0), BLACK), java::IllegalArgumentException);
    EXPECT_THROW(writer.defineMaterial("lamp", GRAY, ColorRgb(-1.0, 0.0, 0.0)), java::IllegalArgumentException);
    EXPECT_THROW(writer.beginObject(""), java::IllegalArgumentException);
    EXPECT_THROW(writer.writeFace("other", SQUARE), java::IllegalArgumentException);
    EXPECT_THROW(writer.writeFace("gray", polygon({SQUARE.get(0), SQUARE.get(1)})), java::IllegalArgumentException);
    EXPECT_THROW(writer.writeFace("gray",
        polygon({SQUARE.get(0), SQUARE.get(1), Vector3Dd(java::Double::NaN, 0.0, 0.0)})),
        java::IllegalArgumentException);
    EXPECT_THROW(writer.endObject(), java::IllegalStateException);
    EXPECT_EQ(file.size(), length);
}
