#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
The debugging report of the set operations: it writes the solids of each stage
to files of the current folder, and does not change the result. C++ only: a
Java program can not change its current folder, where the files are written.
*/
namespace {

/**
A new folder which is the current one while the test lasts
*/
class SetOpDebugReportTest : public ::testing::Test
{
  protected:
    std::string previous;
    std::string folder;

    void SetUp() override
    {
        char current[4096];
        ASSERT_NE(nullptr, getcwd(current, sizeof(current)));
        previous = current;
        const char* base = std::getenv("TMPDIR");
        std::string pattern = std::string(base != nullptr ? base : "/tmp") + "/setOpDebugXXXXXX";
        ASSERT_NE(nullptr, mkdtemp(&pattern[0]));
        folder = pattern;
        ASSERT_EQ(0, chdir(folder.c_str()));
    }

    void TearDown() override
    {
        const char* const names[] = {"outputA", "outputB", "outputR"};
        for (const char* name : names)
        {
            for (int stage = 0; stage <= 7; stage++)
            {
                std::remove(fileOf(name, stage).c_str());
            }
        }
        EXPECT_EQ(0, chdir(previous.c_str()));
        EXPECT_EQ(0, rmdir(folder.c_str()));
    }

    std::string fileOf(const std::string& name, int stage) const
    {
        return folder + "/" + name + "_stage0" + std::to_string(stage) + ".txt";
    }

    std::string textOf(const std::string& name, int stage) const
    {
        std::ifstream in(fileOf(name, stage).c_str());
        std::stringstream text;
        text << in.rdbuf();
        return text.str();
    }
};

}

TEST_F(SetOpDebugReportTest, given_crossingBoxes_when_operatedWithDebug_then_theStagesAreWrittenAndTheResultIsTheSame)
{
    // 1. Arrange
    SolidPtr a(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
    SolidPtr b(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0, 0.5, 0.25, 0.125));
    const int operation = PolyhedralBoundedSolidModeler::SUBTRACT;

    // Action
    SolidPtr expected(PolyhedralBoundedSolidModeler::setOp(a.get(), b.get(), operation, false, true, true));
    SolidPtr result(PolyhedralBoundedSolidModeler::setOp(a.get(), b.get(), operation, true, true, true));

    // Assert
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::areGeometricallyIdentical(
        expected.get(), result.get(), 1e-9));
    EXPECT_NE(std::string::npos, textOf("outputA", 0).find("Solid with 8 vertices"));
    EXPECT_NE(std::string::npos, textOf("outputB", 0).find("Solid with 6 faces"));
    const int stagesOfTheOperands[] = {0, 1, 2, 3, 5, 6};
    for (int stage : stagesOfTheOperands)
    {
        EXPECT_FALSE(textOf("outputA", stage).empty()) << stage;
        EXPECT_FALSE(textOf("outputB", stage).empty()) << stage;
    }
    EXPECT_EQ(std::string(result->toString().c_str()).substr(0, 60), textOf("outputR", 7).substr(0, 60));
}
