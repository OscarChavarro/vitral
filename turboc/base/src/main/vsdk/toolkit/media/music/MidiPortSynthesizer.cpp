#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiOutputPort.h"
#include "vsdk/toolkit/media/music/MidiPortSynthesizer.h"

static const int NOT_GIVEN = -1;
static const int BITS_OF_A_NUMBER = 7;

MidiPortSynthesizer::MidiPortSynthesizer(MidiOutputPort &inPort) : port(inPort)
{
    long i;
    for (i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        audible[i] = TRUE;
        used[i] = FALSE;
    }
    sampleRate = 44100.0;
    origin = 0.0;
    started = FALSE;
    frames = 0;
    forgetValues();
}

void MidiPortSynthesizer::forgetValues()
{
    int i;
    for (i = 0; i < GeneralMidi::CHANNELS * (GeneralMidi::LAST_VALUE + 1); i++)
    {
        controllers[i] = NOT_GIVEN;
    }
    for (i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        programs[i] = 0;
        bends[i] = GeneralMidi::CENTERED_BEND;
        controllers[indexOf(i, MidiEventController(MidiEventController::VOLUME).getNumber())] =
            GeneralMidi::DEFAULT_VOLUME;
        controllers[indexOf(i, MidiEventController(MidiEventController::PAN).getNumber())] = GeneralMidi::CENTERED_PAN;
        pending[i] = TRUE;
    }
}

int MidiPortSynthesizer::indexOf(int channel, int controller)
{
    return channel * (GeneralMidi::LAST_VALUE + 1) + controller;
}

void MidiPortSynthesizer::reset(long inSampleRate)
{
    int i;
    for (i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        if (used[i])
        {
            sendController(i, MidiEventController(MidiEventController::ALL_NOTES_OFF).getNumber(), 0);
            sendController(i, MidiEventController(MidiEventController::ALL_SOUNDS_OFF).getNumber(), 0);
            used[i] = FALSE;
        }
    }
    sampleRate = inSampleRate;
    started = FALSE;
    frames = 0;
    forgetValues();
}

double MidiPortSynthesizer::timeOfTheNextFrame()
{
    const double now = port.getTime();
    const double seconds = frames / sampleRate;
    if (!started || origin + seconds < now)
    {
        origin = now - seconds;
        started = TRUE;
    }
    return origin + seconds;
}

void MidiPortSynthesizer::sendController(int channel, int controller, int value)
{
    sendMessage(MidiEventCommand::CONTROL_CHANGE, channel, controller, value);
}

void MidiPortSynthesizer::sendMessage(MidiEventCommand command, int channel, int first, int second)
{
    const long length = 1 + command.getNumberCount();
    unsigned char message[3];
    message[0] = (unsigned char)(command.getStatus() | channel);
    message[1] = (unsigned char)first;
    if (length > 2)
    {
        message[2] = (unsigned char)second;
    }
    port.send(message, length, timeOfTheNextFrame());
}

void MidiPortSynthesizer::sendVolume(int channel)
{
    const int volume = MidiEventController(MidiEventController::VOLUME).getNumber();
    int value = 0;
    if (audible[channel])
    {
        value = controllers[indexOf(channel, volume)];
    }
    sendController(channel, volume, value);
}

void MidiPortSynthesizer::sendBend(int channel)
{
    sendMessage(MidiEventCommand::PITCH_BEND, channel, bends[channel] & GeneralMidi::LAST_VALUE,
                bends[channel] >> BITS_OF_A_NUMBER);
}

void MidiPortSynthesizer::sendPendingValues(int channel)
{
    int i;
    if (!pending[channel])
    {
        return;
    }
    pending[channel] = FALSE;
    used[channel] = TRUE;
    sendController(channel, MidiEventController(MidiEventController::RESET_ALL).getNumber(), 0);
    for (i = 0; i <= GeneralMidi::LAST_VALUE; i++)
    {
        const int value = controllers[indexOf(channel, i)];
        if (value != NOT_GIVEN && i != MidiEventController(MidiEventController::VOLUME).getNumber())
        {
            sendController(channel, i, value);
        }
    }
    sendVolume(channel);
    // After the banks of instruments, which are controllers
    sendMessage(MidiEventCommand::PROGRAM_CHANGE, channel, programs[channel], 0);
    sendBend(channel);
}

void MidiPortSynthesizer::processEvent(const MidiEvent &event)
{
    if (!event.isOfChannel())
    {
        return;
    }
    const int channel = event.getChannel();
    int second = 0;
    switch (event.getCommand())
    {
    case MidiEventCommand::PROGRAM_CHANGE:
        programs[channel] = event.getData(0);
        if (!pending[channel])
        {
            sendMessage(MidiEventCommand::PROGRAM_CHANGE, channel, programs[channel], 0);
        }
        break;
    case MidiEventCommand::PITCH_BEND:
        bends[channel] = event.getBend();
        if (!pending[channel])
        {
            sendBend(channel);
        }
        break;
    case MidiEventCommand::CONTROL_CHANGE:
        changeController(channel, event);
        break;
    default:
        sendPendingValues(channel);
        if (event.getDataCount() > 1)
        {
            second = event.getData(1);
        }
        sendMessage(event.getCommand(), channel, event.getData(0), second);
        break;
    }
}

void MidiPortSynthesizer::changeController(int channel, const MidiEvent &event)
{
    const int number = event.getData(0);
    // The last ones are orders to the channel, and not values that it keeps
    if (number < MidiEventController(MidiEventController::ALL_SOUNDS_OFF).getNumber())
    {
        controllers[indexOf(channel, number)] = event.getData(1);
    }
    if (pending[channel])
    {
        return;
    }
    if (event.getController() == MidiEventController::VOLUME)
    {
        sendVolume(channel);
    }
    else
    {
        sendController(channel, number, event.getData(1));
    }
}

void MidiPortSynthesizer::setChannelAudible(int channel, BOOLEAN inAudible)
{
    if (audible[channel] == inAudible)
    {
        return;
    }
    audible[channel] = inAudible;
    if (!pending[channel])
    {
        sendVolume(channel);
    }
}

void MidiPortSynthesizer::render(short *samplesRef, long firstFrame, long inFrames)
{
    long i;
    timeOfTheNextFrame();
    for (i = 2 * firstFrame; i < 2 * (firstFrame + inFrames); i++)
    {
        samplesRef[i] = 0;
    }
    frames += inFrames;
}
