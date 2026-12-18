#include <cstdio>

#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/sound/WavPersistence.h"
#include "vsdk/toolkit/media/sound/NativeSoundDevice.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"
#include "vsdk/toolkit/media/sound/StreamedPcmSoundOutput.h"
#include "AudioNoteSynthOptions.h"
#include "NoteSynthesizer.h"

/// The milliseconds between two looks at the state of the player
static const int WAIT_PERIOD = 10;

static bool
writeNote(const java::String &fileName, const PcmSound &note)
{
    FilePersistenceElement *out = FilePersistenceElement::open(fileName.c_str(), FilePersistenceElement::OPEN_WRITE);
    if (out == nullptr) {
        std::fprintf(stderr, "Error: can not write %s\n", fileName.c_str());
        return false;
    }
    bool written = true;
    try {
        WavPersistence::exportWav(*out, note);
    }
    catch (const java::IOException &e) {
        std::fprintf(stderr, "Error: %s\n", e.getMessage().c_str());
        written = false;
    }
    out->close();
    delete out;
    return written;
}

static bool
playNote(const PcmSound &note)
{
    SoundDevice *device = NativeSoundDevice::create();
    bool played;
    {
        StreamedPcmSoundOutput output(note, *device);
        PcmSoundPlayer player(note, output);
        played = player.play();
        if (played) {
            std::printf("Device: %d Hz, %s\n", device->getSampleRate(),
                        Audio::nameOfChannels(device->getChannels()).c_str());
        }
        while (player.getState() == PcmSoundPlayer::PLAYING) {
            java::Thread::sleep(WAIT_PERIOD);
        }
    }
    delete device;
    if (!played) {
        std::fprintf(stderr, "Error: there is no sound device, or another program uses it\n");
    }
    return played;
}

int
main(int argc, char **argv)
{
    AudioNoteSynthOptions options;
    CommandLineParser parser("AudioNoteSynth", "[options]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }
    if (2.0 * options.getFrequency() > options.getSampleRate()) {
        std::fprintf(stderr, "Error: the sample rate must be at least twice the frequency of the note\n");
        return CommandLineParser::EXIT_CODE_USAGE_ERROR;
    }

    const PcmSound *note =
        NoteSynthesizer::synthesize(options.getFrequency(), options.getDuration(), options.getSampleRate());
    std::printf("Note: %.2f Hz, %.2f s; %s\n", options.getFrequency(), note->getDuration(),
                note->describeFormat().c_str());
    std::fflush(stdout);
    const bool done = options.getOutputFile().length() > 0 ? writeNote(options.getOutputFile(), *note)
                                                           : playNote(*note);
    delete note;
    return done ? 0 : 1;
}
