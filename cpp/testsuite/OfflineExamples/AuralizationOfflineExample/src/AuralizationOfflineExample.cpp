#include <cstdio>

#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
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
#include "AuralizationOfflineOptions.h"

/// OWN (return): new object; the caller deletes it.
static PreparedAcousticScene *
readScene(const AuralizationOfflineOptions &options)
{
    java::FileInputStream environmentInput(options.getEnvironmentFile().c_str());
    const AcousticEnvironmentReader environment(&environmentInput);
    java::FileInputStream materialsInput(options.getMaterialsFile().c_str());
    const java::ArrayList<AcousticMaterial> materials = AcousticMaterialReader::read(&materialsInput);
    java::FileInputStream spaceInput(options.getSpaceFile().c_str());
    AcousticSpace *space = AcousticSpaceReader::read(&spaceInput);
    try {
        return new PreparedAcousticScene(space, materials, environment.getSources(), environment.getReceiverSets());
    }
    catch (const java::IllegalArgumentException &) {
        delete space;
        throw;
    }
}

/// OWN (return): new object; the caller deletes it.
static PcmSound *
readMonoSound(const java::String &fileName)
{
    FilePersistenceElement *in = FilePersistenceElement::open(fileName.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr) {
        throw java::IOException(java::String("Can not read ").concat(fileName));
    }
    PcmSound *sound = nullptr;
    try {
        long size = 0;
        in->length(&size);
        sound = WavPersistence::importWav(*in, static_cast<int>(size));
    }
    catch (const java::IOException &) {
        in->close();
        delete in;
        throw;
    }
    in->close();
    delete in;
    if (sound == nullptr) {
        throw java::IOException(fileName.concat(" does not have linear PCM samples"));
    }
    PcmSound *mono = PcmSoundConverter::convert(*sound, sound->getSampleRate(), 1);
    delete sound;
    return mono;
}

static void
writeSound(const java::String &fileName, const PcmSound &sound)
{
    FilePersistenceElement *out = FilePersistenceElement::open(fileName.c_str(), FilePersistenceElement::OPEN_WRITE);
    if (out == nullptr) {
        throw java::IOException(java::String("Can not write ").concat(fileName));
    }
    try {
        WavPersistence::exportWav(*out, sound);
    }
    catch (const java::IOException &) {
        out->close();
        delete out;
        throw;
    }
    out->close();
    delete out;
}

static const AcousticReceiverSet &
findReceivers(const PreparedAcousticScene &scene, const java::String &id)
{
    for (int i = 0; i < scene.getReceiverSetCount(); i++) {
        if (id.isEmpty() || scene.getReceiverSet(i).getId().equals(id)) {
            return scene.getReceiverSet(i);
        }
    }
    throw java::IllegalArgumentException(java::String::format("The scene has no set of microphones '%s'", id.c_str()));
}

/**
Adds what the receivers hear of a source, and tells it
*/
static void
hear(const Auralizer &auralizer, const AcousticSynthesizer &synthesizer, const AcousticSource &source,
     const AcousticReceiverSet &receivers, const java::ArrayList<float> &samples, ReceiverSignals &signals)
{
    for (int i = 0; i < receivers.getReceiverCount(); i++) {
        const AcousticReceiver &receiver = receivers.getReceiver(i);
        const java::ArrayList<AcousticPath> paths = auralizer.findPaths(source, receiver);
        std::printf("%s -> %s:", source.getId().c_str(), receiver.getId().c_str());
        if (paths.isEmpty()) {
            std::printf(" it is not heard\n");
        }
        for (int j = 0; j < paths.size(); j++) {
            const double length = paths.get(j).getLength();
            std::printf(" %.3f m, %.3f ms, %.4f Pa for a sample of 1%s\n", length,
                        1000.0 * length / synthesizer.getMedium().getSpeedOfSound(),
                        synthesizer.getPressureOf(paths.get(j), source, receiver),
                        synthesizer.isTooNear(paths.get(j)) ? " (nearer than the minimum distance)" : "");
        }
        signals.add(i, samples, synthesizer.makeResponse(paths, source, receiver));
    }
}

static void
auralize(const AuralizationOfflineOptions &options, const PreparedAcousticScene &scene, const PcmSound &sound)
{
    const DirectSoundAuralizer auralizer(scene);
    const AcousticSynthesizer synthesizer(AcousticMedium(options.getSpeedOfSound(), AcousticMedium().getDensity()),
                                          options.getMinimumDistance());
    const AcousticReceiverSet &receivers = findReceivers(scene, options.getReceivers());
    const java::ArrayList<float> samples = sound.getChannelSamples(0);
    ReceiverSignals signals(receivers.getReceiverCount(), sound.getSampleRate());
    int sourceCount = 0;
    for (int i = 0; i < scene.getSourceCount(); i++) {
        if (options.getSource().isEmpty() || scene.getSource(i).getId().equals(options.getSource())) {
            hear(auralizer, synthesizer, scene.getSource(i), receivers, samples, signals);
            sourceCount++;
        }
    }
    if (sourceCount == 0) {
        throw java::IllegalArgumentException(
            java::String::format("The scene has no source '%s'", options.getSource().c_str()));
    }
    long clippedCount = 0;
    const PcmSound *heard = signals.toSound(options.getFullScalePressure(), clippedCount);
    std::printf("%s: %s; full scale %g Pa, peak %.4f Pa (%.1f dB), %ld samples cut\n",
                options.getOutputFile().c_str(), heard->describeFormat().c_str(), options.getFullScalePressure(),
                signals.getPeakPressure(), AcousticMedium::getLevelOf(signals.getPeakPressure()), clippedCount);
    try {
        writeSound(options.getOutputFile(), *heard);
    }
    catch (const java::IOException &) {
        delete heard;
        throw;
    }
    delete heard;
}

int
main(int argc, char **argv)
{
    AuralizationOfflineOptions options;
    CommandLineParser parser("AuralizationOfflineExample", "[options]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }

    const PreparedAcousticScene *scene = nullptr;
    const PcmSound *sound = nullptr;
    try {
        scene = readScene(options);
        sound = readMonoSound(options.getSoundFile());
        auralize(options, *scene, *sound);
    }
    catch (const java::IOException &e) {
        std::fprintf(stderr, "Error: %s\n", e.getMessage().c_str());
        exitCode = 1;
    }
    catch (const java::IllegalArgumentException &e) {
        std::fprintf(stderr, "Error: %s\n", e.getMessage().c_str());
        exitCode = 1;
    }
    delete sound;
    delete scene;
    return exitCode;
}
