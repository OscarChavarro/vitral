#include <cstdio>

#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/sound/WavPersistence.h"
#include "vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistence.h"
#include "vsdk/toolkit/media/doom/DoomSoundLump.h"
#include "vsdk/toolkit/media/sound/NativeSoundDevice.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/StreamedPcmSoundOutput.h"
#include "SoundPlayerOptions.h"

/// The milliseconds between two lines of the position
static const int REPORT_PERIOD = 100;

static PcmSound *
readLump(PersistenceElement &in, const java::String &name)
{
    const WadDirectory directory = WadArchivePersistence::importDirectory(in);
    const int index = directory.findLump(name);
    if (index < 0) {
        throw java::IOException(java::String("there is no lump ") + name);
    }
    const WadLump &entry = directory.getLump(index);
    in.seek(entry.getPosition());
    const DoomSoundLump *lump = DoomSoundLumpPersistence::importSoundLump(in, entry.getSize(), name);
    if (lump == nullptr) {
        return nullptr;
    }
    PcmSound *sound = new PcmSound(lump->getSound());
    delete lump;
    return sound;
}

/**
The sound of a wave file, or of a lump of a WAD file when it has a name, owned
by the caller; null when it is not a sound that can be played
*/
static PcmSound *
readSound(const java::String &fileName, const java::String &lumpName)
{
    FilePersistenceElement *in = FilePersistenceElement::open(fileName.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr) {
        throw java::IOException(java::String("can not open ") + fileName);
    }
    PcmSound *sound = nullptr;
    try {
        long size = 0;
        in->length(&size);
        sound = lumpName.length() > 0 ? readLump(*in, lumpName)
                                      : WavPersistence::importWav(*in, static_cast<int>(size));
    }
    catch (const java::IOException &) {
        delete in;
        throw;
    }
    in->close();
    delete in;
    return sound;
}

static void
writeSound(const java::String &fileName, const PcmSound &sound)
{
    FilePersistenceElement *out = FilePersistenceElement::open(fileName.c_str(), FilePersistenceElement::OPEN_WRITE);
    if (out == nullptr) {
        throw java::IOException(java::String("can not write ") + fileName);
    }
    WavPersistence::exportWav(*out, sound);
    out->close();
    delete out;
}

static bool
playSound(const PcmSound &sound)
{
    SoundDevice *device = NativeSoundDevice::create();
    bool played;
    {
        StreamedPcmSoundOutput output(sound, *device);
        PcmSoundPlayer player(sound, output);
        played = player.play();
        if (played) {
            std::printf("Device: %d Hz, %s, periods of %d frames\n", device->getSampleRate(),
                        Audio::nameOfChannels(device->getChannels()).c_str(), device->getFramesPerPeriod());
        }
        while (player.getState() == PcmSoundPlayer::PLAYING) {
            std::printf("\r%.2f / %.2f s", player.getPosition(), player.getDuration());
            std::fflush(stdout);
            java::Thread::sleep(REPORT_PERIOD);
        }
    }
    delete device;
    if (played) {
        std::printf("\r%.2f / %.2f s\n", sound.getDuration(), sound.getDuration());
    }
    return played;
}

int
main(int argc, char **argv)
{
    SoundPlayerOptions options;
    CommandLineParser parser("SoundPlayerExample", "[options] FILE [LUMP]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }
    const java::String lumpName = result.getOperandCount() > 1 ? result.getOperand(1) : java::String("");

    bool done = false;
    const PcmSound *sound = nullptr;
    try {
        sound = readSound(result.getOperand(0), lumpName);
        if (sound == nullptr) {
            std::fprintf(stderr, "Error: it is not a sound that can be played\n");
        }
        else {
            std::printf("Sound: %s, %.2f s\n", sound->describeFormat().c_str(), sound->getDuration());
            if (options.getOutputFile().length() > 0) {
                writeSound(options.getOutputFile(), *sound);
                done = true;
            }
            else {
                done = playSound(*sound);
                if (!done) {
                    std::fprintf(stderr, "Error: there is no sound device, or another program uses it\n");
                }
            }
        }
    }
    catch (const java::IOException &e) {
        std::fprintf(stderr, "Error: %s\n", e.getMessage().c_str());
    }
    delete sound;
    return done ? 0 : 1;
}
