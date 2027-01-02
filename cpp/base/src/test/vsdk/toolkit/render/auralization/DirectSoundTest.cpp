#include <cmath>
#include <memory>
#include <string>
#include <gtest/gtest.h>
#include "java/io/FileInputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/acoustics/AcousticEnvironmentReader.h"
#include "vsdk/toolkit/io/acoustics/AcousticMaterialReader.h"
#include "vsdk/toolkit/io/acoustics/AcousticSpaceReader.h"
#include "vsdk/toolkit/io/sound/WavPersistence.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundConverter.h"
#include "vsdk/toolkit/render/auralization/AcousticSynthesizer.h"
#include "vsdk/toolkit/render/auralization/DirectSoundAuralizer.h"
#include "vsdk/toolkit/render/auralization/ReceiverSignals.h"

/* From a source to what the ears hear, without reflections: delays and levels in physical units */

static const double NANOSECONDS = 1e9;

static std::string fileOf(const std::string &name) {
    return std::string(VITRAL_REPOSITORY_ROOT "/etc/") + name;
}

static std::unique_ptr<PreparedAcousticScene> sceneOf(const std::string &name) {
    java::FileInputStream space(fileOf("acoustics/" + name + ".bsp.json").c_str());
    java::FileInputStream materials(fileOf("acoustics/materials.json").c_str());
    java::FileInputStream environment(fileOf("acoustics/" + name + ".environment.json").c_str());
    const AcousticEnvironmentReader elements(&environment);
    return std::unique_ptr<PreparedAcousticScene>(new PreparedAcousticScene(AcousticSpaceReader::read(&space),
        AcousticMaterialReader::read(&materials), elements.getSources(), elements.getReceiverSets()));
}

static std::unique_ptr<PcmSound> soundOf(const std::string &name) {
    const std::string path = fileOf(name);
    std::unique_ptr<FilePersistenceElement> file(
        FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ));
    long size = 0;
    file->length(&size);
    std::unique_ptr<PcmSound> sound(WavPersistence::importWav(*file, (int)size));
    file->close();
    return sound;
}

static AcousticPose poseAt(double x, double y, double z) {
    return AcousticPose(Vector3Dd(x, y, z), Quaterniond(Vector3Dd(), 1));
}

static AcousticSource sourceAt(double x, double y, double z) {
    return AcousticSource("source", poseAt(x, y, z), DirectivityPattern(), 1, "");
}

static AcousticPath pathOf(const Vector3Dd &start, const Vector3Dd &end) {
    java::ArrayList<Vector3Dd> points;
    points.add(start);
    points.add(end);
    return AcousticPath(points, 1);
}

/* A sine of 1 kHz for 100 ms at 48 kHz */
static java::ArrayList<float> sine() {
    java::ArrayList<float> samples;
    for ( int i = 0; i < 4800; i++ ) {
        samples.add((float)(0.5*java::Math::sin(2*java::Math::PI*i/48)));
    }
    return samples;
}

/* The largest pressure in the middle of a sine through two arrivals of 1 */
static double peakOfTwo(long long firstDelay, long long secondDelay) {
    ImpulseResponse response;
    response.addTap(firstDelay, 1);
    response.addTap(secondDelay, 1);
    ReceiverSignals signals(1, 48000);
    signals.add(0, sine(), response);
    double peak = 0;
    for ( long i = 1000; i < 4000; i++ ) {
        peak = java::Math::max(peak, java::Math::abs(signals.getChannel(0).get(i)));
    }
    return peak;
}

TEST(DirectSoundTest, given_aPower_when_itsPressureIsAsked_then_followsTheInverseSquareLaw) {
    const AcousticMedium air;

    EXPECT_NEAR(air.getPressureOf(1, 1), 5.73, 0.01);
    EXPECT_NEAR(AcousticMedium::getLevelOf(air.getPressureOf(1, 1)), 109.1, 0.1);
    for ( double distance = 2; distance <= 4; distance *= 2 ) {
        EXPECT_NEAR(AcousticMedium::getLevelOf(air.getPressureOf(1, distance/2)) -
            AcousticMedium::getLevelOf(air.getPressureOf(1, distance)), 6.0206, 1e-4);
    }
    EXPECT_THROW(AcousticMedium(0, 1), java::IllegalArgumentException);
}

TEST(DirectSoundTest, given_aPath_when_synthesized_then_hasTheDelayAndTheGainOfItsLength) {
    const AcousticSynthesizer synthesizer((AcousticMedium()));
    const AcousticReceiver receiver("ear", poseAt(0, 0, 0), DirectivityPattern());

    for ( double distance = 1; distance <= 4; distance *= 2 ) {
        const AcousticSource source = sourceAt(distance, 0, 0);
        java::ArrayList<AcousticPath> paths;
        paths.add(pathOf(source.getPose().getPosition(), receiver.getPose().getPosition()));
        const ImpulseResponse response = synthesizer.makeResponse(paths, source, receiver);
        ASSERT_EQ(response.getTapCount(), 1);
        EXPECT_NEAR((double)response.getDelay(0), distance/343*NANOSECONDS, 1);
        EXPECT_NEAR(response.getGain(0), 1/distance, 1e-15);
    }
}

TEST(DirectSoundTest, given_aReflectionOfAKnownAbsorption_when_synthesized_then_losesItsEnergyAndThePathLength) {
    java::FileInputStream input(fileOf("acoustics/materials.json").c_str());
    const java::ArrayList<AcousticMaterial> materials = AcousticMaterialReader::read(&input);
    java::ArrayList<Vector3Dd> points;
    points.add(Vector3Dd(0, 3, 0));
    points.add(Vector3Dd(4, 0, 0));
    points.add(Vector3Dd(8, 3, 0));

    for ( int i = 0; i < materials.size(); i++ ) {
        const AcousticPath path(points, materials.get(i).getReflection(0));
        const double pressure = AcousticSynthesizer(AcousticMedium()).getPressureOf(path, sourceAt(0, 3, 0),
            AcousticReceiver("ear", poseAt(8, 3, 0), DirectivityPattern()));
        EXPECT_NEAR(pressure*pressure, (1 - materials.get(i).getAbsorption(0))/100, 1e-15);
        EXPECT_LT(path.getArrival().distance(Vector3Dd(0.8, 0.6, 0)), 1e-15);
    }
}

TEST(DirectSoundTest, given_twoEqualArrivals_when_heard_then_addInPhaseAndCancelInOpposition) {
    const long long period = 1000000;

    EXPECT_NEAR(20*java::Math::log10(peakOfTwo(0, period)/0.5), 6.0206, 1e-3);
    EXPECT_NEAR(peakOfTwo(0, period/2), 0, 1e-6);
    // The same with delays that are not whole samples
    EXPECT_NEAR(peakOfTwo(1003000, 1003000 + period), 1, 5e-3);
    EXPECT_NEAR(peakOfTwo(1003000, 1003000 + period/2), 0, 1e-4);
}

TEST(DirectSoundTest, given_aHead_when_theSoundComesFromASide_then_isOnlyInTheEarOfThatSide) {
    const AcousticReceiverSet head = AcousticReceiverSet::ofHead("head", poseAt(0, 0, 0));
    const AcousticSynthesizer synthesizer((AcousticMedium()));
    double pressures[2][2];
    for ( int i = 0; i < 2; i++ ) {
        const AcousticSource source = i == 0 ? sourceAt(0, 2, 0) : sourceAt(2, 0, 0);
        for ( int j = 0; j < 2; j++ ) {
            const AcousticReceiver &ear = head.getReceiver(j);
            pressures[i][j] = synthesizer.getPressureOf(
                pathOf(source.getPose().getPosition(), ear.getPose().getPosition()), source, ear);
        }
    }

    EXPECT_NEAR(pressures[0][0], 1/(2 - AcousticReceiverSet::EAR_DISTANCE), 1e-12);
    EXPECT_NEAR(pressures[0][1], 0, 1e-12);
    EXPECT_NEAR(pressures[1][0], pressures[1][1], 1e-12);
}

TEST(DirectSoundTest, given_aPathShorterThanTheMinimum_when_synthesized_then_isAsStrongAsTheMinimum) {
    const AcousticSynthesizer synthesizer(AcousticMedium(), 0.5);
    const AcousticPath path = pathOf(Vector3Dd(), Vector3Dd());

    EXPECT_TRUE(synthesizer.isTooNear(path));
    EXPECT_EQ(synthesizer.getPressureOf(path, sourceAt(0, 0, 0), AcousticReceiver("ear", poseAt(0, 0, 0),
        DirectivityPattern())), 2);
    EXPECT_FALSE(synthesizer.isTooNear(pathOf(Vector3Dd(), Vector3Dd(0.5, 0, 0))));
    EXPECT_THROW(AcousticSynthesizer(AcousticMedium(), 0), java::IllegalArgumentException);
}

TEST(DirectSoundTest, given_twoRooms_when_heardFromTheOtherOne_then_onlyPassesByTheDoor) {
    const std::unique_ptr<PreparedAcousticScene> scene = sceneOf("rooms");
    const DirectSoundAuralizer auralizer(*scene);

    for ( int i = 0; i < 2; i++ ) {
        EXPECT_EQ(auralizer.findPaths(scene->getSource(0), scene->getReceiverSet(0).getReceiver(i)).size(), 1);
        EXPECT_EQ(auralizer.findPaths(scene->getSource(1), scene->getReceiverSet(0).getReceiver(i)).size(), 0);
    }
}

TEST(DirectSoundTest, given_aPressureOverTheFullScale_when_written_then_isCutAndCounted) {
    java::ArrayList<float> samples;
    samples.add(0.25f);
    samples.add(-0.75f);
    samples.add(0.75f);
    ImpulseResponse response;
    response.addTap(0, 2);
    ReceiverSignals signals(2, 8000);
    signals.add(1, samples, response);

    long clippedCount = -1;
    const std::unique_ptr<PcmSound> sound(signals.toSound(1, clippedCount));

    EXPECT_EQ(signals.getPeakPressure(), 1.5);
    EXPECT_EQ(clippedCount, 2);
    EXPECT_EQ(sound->getSample(0, 1), 0.5);
    EXPECT_EQ(sound->getSample(1, 1), -1);
    EXPECT_EQ(sound->getSample(0, 0), 0);
    EXPECT_THROW(signals.toSound(0, clippedCount), java::IllegalArgumentException);
}

/* etc/acoustics/box.direct.wav is what AuralizationOfflineExample writes without options */
TEST(DirectSoundTest, given_theBox_when_heardWithoutReflections_then_isTheReferenceSound) {
    const std::unique_ptr<PreparedAcousticScene> scene = sceneOf("box");
    const std::unique_ptr<PcmSound> arpeggio = soundOf("sounds/arpeggio.wav");
    const std::unique_ptr<PcmSound> mono(PcmSoundConverter::convert(*arpeggio, arpeggio->getSampleRate(), 1));
    const DirectSoundAuralizer auralizer(*scene);
    const AcousticSynthesizer synthesizer((AcousticMedium()));
    ReceiverSignals signals(2, mono->getSampleRate());
    for ( int i = 0; i < 2; i++ ) {
        const AcousticReceiver &ear = scene->getReceiverSet(0).getReceiver(i);
        signals.add(i, mono->getChannelSamples(0), synthesizer.makeResponse(
            auralizer.findPaths(scene->getSource(0), ear), scene->getSource(0), ear));
    }
    long clippedCount = -1;
    const std::unique_ptr<PcmSound> heard(signals.toSound(1, clippedCount));
    const std::unique_ptr<PcmSound> expected = soundOf("acoustics/box.direct.wav");

    EXPECT_EQ(clippedCount, 0);
    ASSERT_EQ(heard->getFrameCount(), expected->getFrameCount());
    EXPECT_EQ(heard->getSampleRate(), expected->getSampleRate());
    double difference = 0;
    for ( int i = 0; i < heard->getFrameCount(); i++ ) {
        for ( int j = 0; j < 2; j++ ) {
            difference = java::Math::max(difference,
                java::Math::abs(heard->getSample(i, j) - expected->getSample(i, j)));
        }
    }
    EXPECT_LE(difference, 1.0/32768);
}
