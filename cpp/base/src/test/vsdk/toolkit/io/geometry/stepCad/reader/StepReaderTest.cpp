#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdlib.h>
#include <string>
#include <unistd.h>
#include <vector>

#include <gtest/gtest.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/File.h"
#include "java/lang/Exception.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/io/geometry/stepCad/reader/StepReader.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/io/geometry/stepCad/reader/StepReaderTest.java`.
Java writes the texts that it reads with `StepWriter`, which the C++ port does
not have: here the text of the box comes from the function `boxText`, with
the entities that the reader looks at.
*/

namespace {

std::string number(int value)
{
    return std::to_string(value);
}

/// The corners of the box of 2 x 1 x 3 with a corner at the origin
const double CORNERS[8][3] = {{0, 0, 0}, {2, 0, 0}, {2, 1, 0}, {0, 1, 0}, {0, 0, 3}, {2, 0, 3}, {2, 1, 3}, {0, 1, 3}};

/// The corners of each face, counterclockwise from outside
const int FACES[6][4] = {{0, 3, 2, 1}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};

/**
@param unitsPerMetre the scale of the numbers of the text
@param prefix the one of the metre in the unit of length: $ for none
@param reversedFirst writes the first face with the opposite sense: same_sense
.F., its oriented edges in the reverse order and each of the other
orientation. It is the same face.
*/
std::string boxText(double unitsPerMetre, const std::string &prefix, bool reversedFirst)
{
    std::string text = "ISO-10303-21;\nHEADER;\nENDSEC;\nDATA;\n";
    char line[200];
    for ( int i = 0; i < 8; i++ ) {
        std::snprintf(line, sizeof(line), "#%d=CARTESIAN_POINT('',(%.17g,%.17g,%.17g));\n#%d=VERTEX_POINT('',#%d);\n",
                      1 + i, CORNERS[i][0] * unitsPerMetre, CORNERS[i][1] * unitsPerMetre,
                      CORNERS[i][2] * unitsPerMetre, 11 + i, 1 + i);
        text += line;
    }

    std::vector<std::pair<int, int>> edges;
    std::string shell;
    for ( int face = 0; face < 6; face++ ) {
        const bool reversed = reversedFirst && face == 0;
        std::vector<std::string> oriented;
        for ( int i = 0; i < 4; i++ ) {
            const int from = FACES[face][i];
            const int to = FACES[face][(i + 1) % 4];
            size_t edge = 0;
            while ( edge < edges.size() && edges[edge] != std::make_pair(from, to) &&
                    edges[edge] != std::make_pair(to, from) ) {
                edge++;
            }
            if ( edge == edges.size() ) {
                edges.push_back(std::make_pair(from, to));
                text += "#" + number(21 + static_cast<int>(edge)) + "=EDGE_CURVE('',#" + number(11 + from) + ",#" +
                    number(11 + to) + ",#400,.T.);\n";
            }
            const bool forward = (edges[edge].first == from) != reversed;
            const int id = 101 + 4 * face + i;
            text += "#" + number(id) + "=ORIENTED_EDGE('',*,*,#" + number(21 + static_cast<int>(edge)) +
                (forward ? ",.T.);\n" : ",.F.);\n");
            oriented.push_back("#" + number(id));
        }
        if ( reversed ) {
            std::reverse(oriented.begin(), oriented.end());
        }
        text += "#" + number(201 + face) + "=EDGE_LOOP('',(" + oriented[0] + "," + oriented[1] + "," + oriented[2] +
            "," + oriented[3] + "));\n#" + number(211 + face) + "=FACE_OUTER_BOUND('',#" + number(201 + face) +
            ",.T.);\n#" + number(221 + face) + "=ADVANCED_FACE('',(#" + number(211 + face) + "),#400," +
            (reversed ? ".F." : ".T.") + ");\n";
        shell += (face == 0 ? "#" : ",#") + number(221 + face);
    }
    return text + "#300=CLOSED_SHELL('',(" + shell + "));\n#301=MANIFOLD_SOLID_BREP('box',#300);\n" +
        "#302=(LENGTH_UNIT()NAMED_UNIT(*)SI_UNIT(" + prefix + ",.METRE.));\nENDSEC;\nEND-ISO-10303-21;\n";
}

std::string box()
{
    return boxText(1.0, "$", false);
}

PolyhedralBoundedSolid *read(const std::string &text)
{
    java::ByteArrayInputStream in(reinterpret_cast<const unsigned char *>(text.data()), static_cast<int>(text.size()));
    return StepReader::readSolid(&in);
}

std::vector<std::vector<double>> cornersOfTheBox()
{
    std::vector<std::vector<double>> corners;
    for ( const double *corner : CORNERS ) {
        corners.push_back({corner[0], corner[1], corner[2]});
    }
    std::sort(corners.begin(), corners.end());
    return corners;
}

/// The vertex positions, sorted, rounded to 1e-9
std::vector<std::vector<double>> positions(PolyhedralBoundedSolid *solid)
{
    std::vector<std::vector<double>> corners;
    for ( long i = 0; i < solid->getVerticesList().size(); i++ ) {
        const Vector3Dd p = solid->getVerticesList().get(i)->getPosition();
        corners.push_back({std::round(p.x() * 1e9) / 1e9 + 0.0, std::round(p.y() * 1e9) / 1e9 + 0.0,
            std::round(p.z() * 1e9) / 1e9 + 0.0});
    }
    std::sort(corners.begin(), corners.end());
    return corners;
}

std::string replaced(std::string text, const std::string &part, const std::string &other)
{
    const size_t at = text.find(part);
    EXPECT_NE(std::string::npos, at) << part;
    return at == std::string::npos ? text : text.replace(at, part.size(), other);
}

/// The message of the problem of the text, or an empty text
std::string problemOf(const std::string &text)
{
    try {
        delete read(text);
    }
    catch ( const java::Exception &e ) {
        return e.getMessage().c_str();
    }
    return "";
}

}

TEST(StepReaderTest, given_aSolid_when_reading_then_hasItsVerticesAndFaces)
{
    for ( double unitsPerMetre : {1.0, 1000.0} ) {
        // 1. Arrange
        const std::string text = boxText(unitsPerMetre, unitsPerMetre == 1.0 ? "$" : ".MILLI.", false);

        // Action
        PolyhedralBoundedSolid *back = read(text);

        // Assert
        ASSERT_NE(nullptr, back);
        EXPECT_EQ(cornersOfTheBox(), positions(back));
        EXPECT_EQ(6, back->getPolygonsList().size());
        EXPECT_EQ(12, back->getEdgesList().size());
        EXPECT_EQ(8, back->getMaxVertexId());
        EXPECT_EQ(6, back->getMaxFaceId());
        EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(back, false));
        delete back;
    }
}

TEST(StepReaderTest, given_writtenBox_when_readingBack_then_numbersInTheOrderOfTheFile)
{
    // Action
    PolyhedralBoundedSolid *back = read(box());

    // Assert
    for ( long i = 0; i < back->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex *vertex = back->getVerticesList().get(i);
        EXPECT_EQ(i + 1, vertex->getId());
        ASSERT_NE(nullptr, vertex->getEmanatingHalfEdge());
        EXPECT_EQ(vertex, vertex->getEmanatingHalfEdge()->getStartingVertex());
    }
    EXPECT_EQ(1, back->getEdgesList().get(0)->getRightHalf()->getStartingVertex()->getId());
    delete back;
}

TEST(StepReaderTest, given_faceWithTheOppositeSense_when_reading_then_buildsTheSameSolid)
{
    // 1. Arrange
    const std::string reversed = boxText(1.0, "$", true);

    // Action
    PolyhedralBoundedSolid *back = read(reversed);

    // Assert
    PolyhedralBoundedSolid *same = read(box());
    EXPECT_NE(std::string::npos, reversed.find(",.F.);"));
    EXPECT_EQ(positions(same), positions(back));
    _PolyhedralBoundedSolidLoop *loop = back->getPolygonsList().get(0)->getBoundariesList().get(0);
    _PolyhedralBoundedSolidLoop *sameLoop = same->getPolygonsList().get(0)->getBoundariesList().get(0);
    ASSERT_EQ(sameLoop->getHalfEdgesList().size(), loop->getHalfEdgesList().size());
    for ( long i = 0; i < loop->getHalfEdgesList().size(); i++ ) {
        const Vector3Dd p = loop->getHalfEdgesList().get(i)->getStartingVertex()->getPosition();
        const Vector3Dd q = sameLoop->getHalfEdgesList().get(i)->getStartingVertex()->getPosition();
        EXPECT_EQ(q.x(), p.x()) << "corner " << i;
        EXPECT_EQ(q.y(), p.y()) << "corner " << i;
        EXPECT_EQ(q.z(), p.z()) << "corner " << i;
    }
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(back, false));
    delete back;
    delete same;
}

TEST(StepReaderTest, given_siPrefixes_when_reading_then_scalesToMetres)
{
    // 1. Arrange
    const char *const prefixes[] = {".ATTO.", ".FEMTO.", ".PICO.", ".NANO.", ".MICRO.", ".MILLI.", ".CENTI.", ".DECI.",
        ".DECA.", ".HECTO.", ".KILO.", ".MEGA.", ".GIGA.", ".TERA.", ".OTHER."};
    const double scales[] = {1e-18, 1e-15, 1e-12, 1e-9, 1e-6, 1e-3, 1e-2, 1e-1, 1e1, 1e2, 1e3, 1e6, 1e9, 1e12, 1};

    for ( int i = 0; i < 15; i++ ) {
        // Action
        PolyhedralBoundedSolid *back = read(boxText(1.0, prefixes[i], false));

        // Assert
        double top = 0;
        for ( long v = 0; v < back->getVerticesList().size(); v++ ) {
            top = std::max(top, back->getVerticesList().get(v)->getPosition().z());
        }
        EXPECT_EQ(3.0 * scales[i], top) << prefixes[i];
        delete back;
    }
}

TEST(StepReaderTest, given_textsWithoutAUnitOfLength_when_reading_then_theyAreInMetres)
{
    // 1. Arrange: no unit, one of an angle, and one of length that is not of the SI
    const std::string unit = "#302=(LENGTH_UNIT()NAMED_UNIT(*)SI_UNIT($,.METRE.));\n";
    const char *const others[] = {"", "#302=(NAMED_UNIT(*)PLANE_ANGLE_UNIT()SI_UNIT(.MILLI.,.RADIAN.));\n",
        "#302=(CONVERSION_BASED_UNIT('INCH',#1)LENGTH_UNIT()NAMED_UNIT(#1));\n"};

    for ( const char *other : others ) {
        // Action
        PolyhedralBoundedSolid *back = read(replaced(box(), unit, other));

        // Assert
        EXPECT_EQ(cornersOfTheBox(), positions(back)) << other;
        delete back;
    }
}

TEST(StepReaderTest, given_file_when_reading_then_readsIt)
{
    // 1. Arrange
    char path[] = "/tmp/vitral-step-XXXXXX";
    const int fd = mkstemp(path);
    ASSERT_GE(fd, 0);
    const std::string text = boxText(1000.0, ".MILLI.", false);
    ASSERT_EQ(static_cast<ssize_t>(text.size()), write(fd, text.data(), text.size()));
    close(fd);
    const java::File file(path);

    // Action
    PolyhedralBoundedSolid *back = StepReader::readSolid(&file);
    unlink(path);
    std::string missingMessage;
    try {
        StepReader::readSolid(&file);
    }
    catch ( const java::Exception &e ) {
        missingMessage = e.getMessage().c_str();
    }

    // Assert
    EXPECT_EQ(cornersOfTheBox(), positions(back));
    EXPECT_EQ(std::string(path) + " (No such file or directory)", missingMessage);
    delete back;
}

TEST(StepReaderTest, given_brokenFiles_when_reading_then_throws)
{
    // 1. Arrange
    const std::string text = box();
    const std::string cases[] = {
        replaced(text, "DATA;", "DAT;"),
        text.substr(0, text.rfind("ENDSEC;")),
        replaced(text, "MANIFOLD_SOLID_BREP", "BREP_WITH_VOIDS"),
        replaced(text, "CLOSED_SHELL", "OPEN_SHELL"),
        replaced(text, "\n#1=CARTESIAN_POINT('',(0,0,0));", "\n"),
        replaced(text, "(#221,", "(")
    };
    const char *const problems[] = {"'DATA;'", "'ENDSEC;'", "no MANIFOLD_SOLID_BREP", "is OPEN_SHELL",
        "was not found", "exactly two ORIENTED_EDGEs"};

    for ( int i = 0; i < 6; i++ ) {
        // Action
        const std::string problem = problemOf(cases[i]);

        // Assert
        EXPECT_NE(std::string::npos, problem.find(problems[i])) << problems[i] << " in: " << problem;
    }
    EXPECT_THROW(StepReader::readSolid(static_cast<const java::File *>(nullptr)), java::IllegalArgumentException);
    EXPECT_THROW(StepReader::readSolid(static_cast<java::InputStream *>(nullptr)), java::IllegalArgumentException);
}
