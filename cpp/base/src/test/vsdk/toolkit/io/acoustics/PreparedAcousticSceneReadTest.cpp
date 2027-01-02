#include <memory>
#include <string>
#include <gtest/gtest.h>
#include "java/io/ByteArrayInputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/environment/acoustics/PreparedAcousticScene.h"
#include "vsdk/toolkit/io/acoustics/AcousticEnvironmentReader.h"
#include "vsdk/toolkit/io/acoustics/AcousticMaterialReader.h"
#include "vsdk/toolkit/io/acoustics/AcousticSpaceReader.h"

/* The readers of the files of a scene, and the scene that is made of them */

static std::string pathOf(const std::string &name) {
    return std::string(VITRAL_REPOSITORY_ROOT "/etc/acoustics/") + name;
}

static std::unique_ptr<AcousticSpace> spaceOf(const char *name) {
    java::FileInputStream input(pathOf(std::string(name) + ".bsp.json").c_str());
    return std::unique_ptr<AcousticSpace>(AcousticSpaceReader::read(&input));
}

static java::ArrayList<AcousticMaterial> materialsOf() {
    java::FileInputStream input(pathOf("materials.json").c_str());
    return AcousticMaterialReader::read(&input);
}

static AcousticEnvironmentReader environmentOf(const char *name) {
    java::FileInputStream input(pathOf(std::string(name) + ".environment.json").c_str());
    return AcousticEnvironmentReader(&input);
}

static AcousticEnvironmentReader environmentIn(const std::string &text) {
    java::ByteArrayInputStream input(reinterpret_cast<const unsigned char *>(text.data()), (int)text.size());
    return AcousticEnvironmentReader(&input);
}

static java::ArrayList<AcousticMaterial> materialsIn(const std::string &text) {
    java::ByteArrayInputStream input(reinterpret_cast<const unsigned char *>(text.data()), (int)text.size());
    return AcousticMaterialReader::read(&input);
}

/* What the scene of the box says with a source at a place */
static std::string problemAt(const Vector3Dd &place) {
    java::ArrayList<AcousticSource> sources;
    sources.add(AcousticSource("bell", AcousticPose(place, Quaterniond(Vector3Dd(), 1)), DirectivityPattern(), 1, ""));
    std::unique_ptr<AcousticSpace> space = spaceOf("box");
    try {
        PreparedAcousticScene scene(space.get(), materialsOf(), sources, java::ArrayList<AcousticReceiverSet>());
        space.release();
    }
    catch ( java::IllegalArgumentException &e ) {
        return e.getMessage().c_str();
    }
    return "";
}

TEST(PreparedAcousticSceneReadTest, given_anEnvironment_when_read_then_hasItsSourcesAndTheEarsOfItsHead) {
    const AcousticEnvironmentReader environment = environmentOf("box");

    ASSERT_EQ(environment.getSources().size(), 1);
    EXPECT_STREQ(environment.getSources().get(0).getId().c_str(), "source-2");
    EXPECT_TRUE(environment.getSources().get(0).getSound().isEmpty());
    ASSERT_EQ(environment.getReceiverSets().size(), 1);
    const AcousticReceiverSet &head = environment.getReceiverSets().get(0);
    const AcousticReceiverSet made = AcousticReceiverSet::ofHead("head", AcousticPose(Vector3Dd(1, 1.5, 1.6),
        Quaterniond(Vector3Dd(), 1)));
    ASSERT_EQ(head.getReceiverCount(), 2);
    for ( int i = 0; i < 2; i++ ) {
        const AcousticPose &read = head.getReceiver(i).getPose();
        EXPECT_LT(read.getPosition().distance(made.getReceiver(i).getPose().getPosition()), 1e-12);
        EXPECT_LT(read.getFront().distance(made.getReceiver(i).getPose().getFront()), 1e-12);
        EXPECT_EQ(head.getReceiver(i).getPattern().getGain(0), 0.5);
    }
}

TEST(PreparedAcousticSceneReadTest, given_aMicrophoneWithoutSet_when_read_then_isASetOfItsOwn) {
    const AcousticEnvironmentReader environment = environmentIn("{\"schemaVersion\": 1, \"elements\": ["
        "{\"type\": \"microphone\", \"id\": \"m\", \"position\": {\"x\": 1, \"y\": 2, \"z\": 3}, "
        "\"orientation\": {\"yaw\": 90, \"pitch\": 0, \"roll\": 0}}]}");

    ASSERT_EQ(environment.getReceiverSets().size(), 1);
    const AcousticReceiver &microphone = environment.getReceiverSets().get(0).getReceiver(0);
    EXPECT_LT(microphone.getPose().getFront().distance(Vector3Dd(0, 1, 0)), 1e-12);
    EXPECT_EQ(microphone.getPattern().getGain(-1), 1);
}

TEST(PreparedAcousticSceneReadTest, given_filesThatAreNotRight_when_read_then_areRefused) {
    EXPECT_THROW(environmentIn("{"), java::IOException);
    EXPECT_THROW(environmentIn("{\"schemaVersion\": 2, \"elements\": []}"), java::IOException);
    EXPECT_THROW(environmentIn("{\"schemaVersion\": 1, \"elements\": [{\"type\": \"source\"}]}"), java::IOException);
    EXPECT_THROW(environmentIn("{\"schemaVersion\": 1, \"elements\": [{\"type\": \"microphoneSet\", "
        "\"members\": [\"lost\"]}]}"), java::IOException);
    EXPECT_THROW(materialsIn("[]"), java::IOException);
    EXPECT_THROW(materialsIn("{\"materials\": [{\"name\": \"a\", \"absorption\": [\"much\"]}]}"), java::IOException);
    EXPECT_THROW(materialsIn("{\"materials\": [{\"name\": \"a\", \"absorption\": [2]}]}"), java::IOException);
    EXPECT_THROW(materialsIn("{\"materials\": [{\"name\": \"a\"}]}"), java::IOException);
}

TEST(PreparedAcousticSceneReadTest, given_theSpaces_when_prepared_then_eachPolygonHasItsMaterial) {
    const char *const names[] = {"box", "rooms", "office"};
    for ( int i = 0; i < 3; i++ ) {
        const PreparedAcousticScene scene(spaceOf(names[i]).release(), materialsOf(), java::ArrayList<AcousticSource>(),
            java::ArrayList<AcousticReceiverSet>());
        for ( int j = 0; j < scene.getSpace().getPolygonCount(); j++ ) {
            EXPECT_TRUE(scene.getMaterialOf(j).getName().equals(scene.getSpace().getPolygon(j).getMaterial()));
        }
    }
}

TEST(PreparedAcousticSceneReadTest, given_aSourceThatIsNotInTheAir_when_prepared_then_isRefusedByName) {
    EXPECT_EQ(problemAt(Vector3Dd(1, 1, 1)), "");
    EXPECT_EQ(problemAt(Vector3Dd(-0.1, 1, 1)).find("bell: "), 0u);
    EXPECT_EQ(problemAt(Vector3Dd(50, 1, 1)).find("bell: "), 0u);
}

TEST(PreparedAcousticSceneReadTest, given_aMaterialThatIsMissing_when_prepared_then_isRefusedByName) {
    std::unique_ptr<AcousticSpace> space = spaceOf("box");
    try {
        PreparedAcousticScene scene(space.get(), java::ArrayList<AcousticMaterial>(), java::ArrayList<AcousticSource>(),
            java::ArrayList<AcousticReceiverSet>());
        space.release();
        FAIL();
    }
    catch ( java::IllegalArgumentException &e ) {
        EXPECT_NE(std::string(e.getMessage().c_str()).find("'"), std::string::npos);
    }
}
