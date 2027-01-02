#include <fstream>
#include <sstream>
#include <string>
#include <gtest/gtest.h>
#include "java/io/ByteArrayInputStream.h"
#include "java/io/IOException.h"
#include "vsdk/toolkit/io/acoustics/AcousticSpaceReader.h"

static std::string textOf(const char *name) {
    std::ifstream file(std::string(VITRAL_REPOSITORY_ROOT "/etc/acoustics/") + name + ".bsp.json");
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

static AcousticSpace *read(const std::string &text) {
    java::ByteArrayInputStream input(reinterpret_cast<const unsigned char *>(text.data()), (int)text.size());
    return AcousticSpaceReader::read(&input);
}

/* What the reader says of a file where `before` is changed by `after` */
static std::string problemOf(const std::string &before, const std::string &after) {
    std::string text = textOf("box");
    const size_t place = text.find(before);
    EXPECT_NE(place, std::string::npos) << before;
    text.replace(place, before.size(), after);
    try {
        delete read(text);
    }
    catch ( java::IOException &e ) {
        return e.getMessage().c_str();
    }
    return "";
}

TEST(AcousticSpaceReaderTest, given_theModelBox_when_read_then_hasItsCellsLinksAndMaterials) {
    AcousticSpace *space = read(textOf("box"));

    EXPECT_EQ(space->getCellCount(), 13);
    EXPECT_EQ(space->getPolygonCount(), 12);
    EXPECT_EQ(space->getLinks().getLinkCount(), 48);
    EXPECT_EQ(space->getSubdivision().getTolerance(), 1e-4);
    EXPECT_EQ(space->getKind(space->findCell(Vector3Dd(1, 1, 1))), AcousticCellKind::AIR);
    for ( int i = 0; i < space->getPolygonCount(); i++ ) {
        EXPECT_EQ(space->getPolygon(i).getCorners().size(), 4);
        EXPECT_FALSE(space->getPolygon(i).getMaterial().isEmpty());
    }
    delete space;
}

TEST(AcousticSpaceReaderTest, given_aFileThatIsNotADividedSpace_when_read_then_isRefusedByName) {
    EXPECT_THROW(read(""), java::IOException);
    EXPECT_THROW(read("[1, 2]"), java::IOException);
    EXPECT_THROW(read("{\"version\": \"1\""), java::IOException);
    EXPECT_NE(problemOf("\"version\":\"1\"", "\"version\":\"2\"").find("version '2'"), std::string::npos);
    EXPECT_NE(problemOf("\"kind\":\"air\"", "\"kind\":\"water\"").find("'water'"), std::string::npos);
    EXPECT_NE(problemOf("\"planes\":[", "\"other\":[").find("'planes'"), std::string::npos);
    EXPECT_NE(problemOf("\"nodes\":[[", "\"nodes\":[[99").find("'99"), std::string::npos);
    EXPECT_NE(problemOf("\"tolerance\":", "\"other\":").find("numbers"), std::string::npos);
    EXPECT_NE(problemOf("\"tolerance\":1.0E-4", "\"tolerance\":-1.0").size(), 0u);
}

TEST(AcousticSpaceReaderTest, given_aNodeThatIsItsOwnChild_when_read_then_isRefused) {
    const std::string text = textOf("box");
    const size_t start = text.find("\"nodes\":[[") + 8;
    const size_t second = text.find("],[", start) + 2;
    const size_t end = text.find("]", second);

    EXPECT_NE(problemOf(text.substr(second, end + 1 - second), "[1,1,-1]").size(), 0u);
}
