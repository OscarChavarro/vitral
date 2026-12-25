#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/music/doom/MusHeader.h"
#include "vsdk/toolkit/io/music/doom/MusPersistence.h"
#include "vsdk/toolkit/io/music/doom/MusScore.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

const int MusPersistence::CONTROLLERS[15] = {0x00, 0x20, 0x01, 0x07, 0x0A, 0x0B, 0x5B, 0x5D,
                                             0x40, 0x43, 0x78, 0x7B, 0x7E, 0x7F, 0x79};
const char *const MusPersistence::HEADER_TYPE = "vsdk.toolkit.io.music.doom.MusHeader";
const char *const MusPersistence::INSTRUMENTS_TYPE = "int[]";
const char *const MusPersistence::TRACK_TYPE = "vsdk.toolkit.media.music.MidiTrack";
const char *const MusPersistence::EVENT_TYPE = "vsdk.toolkit.media.music.MidiEvent";

/**
The conversion of one score: the bytes that remain in its lump, its MIDI
channels, and the track made

C++ port note: the class `Conversion` nested in Java's MusPersistence.
*/
class _MusPersistenceConversion
{
  private:
    int midiChannels[MusPersistence::CHANNELS];

    /**
    The channel after the highest one given, but the percussion one
    */
    int allocateMidiChannel() const;

    long remaining;
    MidiTrack track;
    ArrayList<long> eventIndexes;
    long tick;
    /// The ticks after the last event read
    long delay;
    BOOLEAN ended;
    BOOLEAN valid;

  public:
    explicit _MusPersistenceConversion(long inRemaining);

    long getRemaining() const { return remaining; }
    const MidiTrack &getTrack() const { return track; }
    const ArrayList<long> &getEventIndexes() const { return eventIndexes; }
    long getTick() const { return tick; }
    void setTick(long value) { tick = value; }
    long getDelay() const { return delay; }
    void setDelay(long value) { delay = value; }
    BOOLEAN isEnded() const { return ended; }
    void setEnded(BOOLEAN value) { ended = value; }
    BOOLEAN isValid() const { return valid; }
    void setValid(BOOLEAN value) { valid = value; }

    /**
    Whether the lump has the next bytes of the score, which are then taken; without them it is not valid
    */
    BOOLEAN take(int bytes);

    /**
    The first time that a channel is used, all its notes go off (the "D_DDTBLU disease")
    */
    int getMidiChannel(int musChannel);

    /**
    The event of the lump read now becomes an event of the track
    */
    void addEvent(const MidiEvent &event);

    /**
    Adds a message of a channel
    */
    void addMessage(MidiEventCommand command, int channel, int first, int second);
};

_MusPersistenceConversion::_MusPersistenceConversion(long inRemaining)
    : remaining(inRemaining), track(), eventIndexes(), tick(0), delay(0), ended(FALSE), valid(TRUE)
{
    int i;

    for (i = 0; i < MusPersistence::CHANNELS; i++)
    {
        midiChannels[i] = -1;
    }
}

BOOLEAN _MusPersistenceConversion::take(int bytes)
{
    if (remaining < bytes)
    {
        valid = FALSE;
        return FALSE;
    }
    remaining -= bytes;
    return TRUE;
}

int _MusPersistenceConversion::allocateMidiChannel() const
{
    int highest = -1;
    int i;

    for (i = 0; i < MusPersistence::CHANNELS; i++)
    {
        highest = Math::max(highest, midiChannels[i]);
    }
    const int channel = highest + 1;
    return channel == GeneralMidi::PERCUSSION_CHANNEL ? channel + 1 : channel;
}

int _MusPersistenceConversion::getMidiChannel(int musChannel)
{
    if (musChannel == MusPersistence::MUS_PERCUSSION)
    {
        return GeneralMidi::PERCUSSION_CHANNEL;
    }
    if (midiChannels[musChannel] < 0)
    {
        midiChannels[musChannel] = allocateMidiChannel();
        track.addEvent(MidiEvent::ofController(tick, midiChannels[musChannel], MidiEventController::ALL_NOTES_OFF, 0));
    }
    return midiChannels[musChannel];
}

void _MusPersistenceConversion::addEvent(const MidiEvent &event)
{
    eventIndexes.add(track.getEventCount());
    track.addEvent(event);
}

void _MusPersistenceConversion::addMessage(MidiEventCommand command, int channel, int first, int second)
{
    addEvent(MidiEvent::ofChannel(tick, command, channel, first, second));
}

BOOLEAN MusPersistence::check(int status, String *outProblemRef)
{
    if (status != PERSISTENCE_OK)
    {
        *outProblemRef = "MusPersistence: can not read the lump";
        return FALSE;
    }
    return TRUE;
}

MusPersistence::MusPersistence()
{
    int i;

    for (i = 0; i < CHANNELS; i++)
    {
        velocities[i] = GeneralMidi::LAST_VALUE;
    }
}

MidiSequence *MusPersistence::importMus(PersistenceElement &in, long length, String *outProblemRef)
{
    /// OWN: deleted in this function.
    const MusScore *score = importScore(in, length, outProblemRef);
    /// OWN: returned to the caller.
    MidiSequence *sequence = NULL;

    if (score != NULL)
    {
        sequence = new MidiSequence(score->getSequence());
    }
    delete score;
    return sequence;
}

MusScore *MusPersistence::importScore(PersistenceElement &in, long length, String *outProblemRef)
{
    MusHeader header(0, 0, 0, 0, ArrayList<int>());
    long read;

    if (length < 0)
    {
        *outProblemRef = "MusPersistence: negative length";
        return NULL;
    }
    if (length < HEADER_SIZE)
    {
        skipTheRest(in, length, outProblemRef);
        return NULL;
    }
    if (!importHeader(in, length, &header, outProblemRef))
    {
        return NULL;
    }
    read = HEADER_SIZE + 2 * header.getInstrumentCount();
    if (header.getScoreStart() < read || header.getScoreStart() >= length)
    {
        skipTheRest(in, length - read, outProblemRef);
        return NULL;
    }
    if (!skipTheRest(in, header.getScoreStart() - read, outProblemRef))
    {
        return NULL;
    }
    _MusPersistenceConversion conversion(length - header.getScoreStart());
    if (!importTrack(in, conversion, outProblemRef) || !skipTheRest(in, conversion.getRemaining(), outProblemRef) ||
        !conversion.isValid())
    {
        return NULL;
    }
    ArrayList<MidiTrack> tracks;
    tracks.add(conversion.getTrack());
    const MidiSequence sequence(MidiSequence::ONE_TRACK, DIVISION, tracks);
    return new MusScore(header, sequence, conversion.getEventIndexes());
}

BOOLEAN MusPersistence::importHeader(PersistenceElement &in, long length, MusHeader *outHeaderRef, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(HEADER_TYPE, "header");
    const BOOLEAN imported = importHeaderFields(in, length, outHeaderRef, outProblemRef);

    in.endLabel(labelRef);
    return imported;
}

BOOLEAN MusPersistence::importHeaderFields(PersistenceElement &in, long length, MusHeader *outHeaderRef,
                                           String *outProblemRef)
{
    ArrayList<int> instruments;
    String id;
    long scoreLength = 0;
    long scoreStart = 0;
    long primaryChannels = 0;
    long secondaryChannels = 0;
    long instrumentCount = 0;
    // Two bytes that are not used
    long padding = 0;

    if (!check(in.readFixedSizeAsciiString(4, &id), outProblemRef) || !check(in.readUInt16LE(&scoreLength), outProblemRef) ||
        !check(in.readUInt16LE(&scoreStart), outProblemRef) || !check(in.readUInt16LE(&primaryChannels), outProblemRef) ||
        !check(in.readUInt16LE(&secondaryChannels), outProblemRef) ||
        !check(in.readUInt16LE(&instrumentCount), outProblemRef) || !check(in.readUInt16LE(&padding), outProblemRef) ||
        !importInstruments(in, Math::min(instrumentCount, (Math::min(scoreStart, length) - HEADER_SIZE) / 2),
                           &instruments, outProblemRef))
    {
        return FALSE;
    }
    *outHeaderRef = MusHeader(scoreLength, scoreStart, primaryChannels, secondaryChannels, instruments);
    return TRUE;
}

BOOLEAN MusPersistence::importInstruments(PersistenceElement &in, long count, ArrayList<int> *outInstrumentsRef,
                                          String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef;
    BOOLEAN imported = TRUE;
    long i;

    if (count <= 0)
    {
        return TRUE;
    }
    labelRef = in.startLabel(INSTRUMENTS_TYPE, "instruments");
    for (i = 0; i < count && imported; i++)
    {
        long instrument = 0;
        imported = check(in.readUInt16LE(&instrument), outProblemRef);
        outInstrumentsRef->add((int)instrument);
    }
    in.endLabel(labelRef);
    return imported;
}

BOOLEAN MusPersistence::importTrack(PersistenceElement &in, _MusPersistenceConversion &conversion, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *trackLabelRef = in.startLabel(TRACK_TYPE, "track");
    BOOLEAN imported = TRUE;

    while (imported && conversion.isValid() && !conversion.isEnded())
    {
        imported = importEvent(in, conversion, outProblemRef);
    }
    in.endLabel(trackLabelRef);
    return imported;
}

void MusPersistence::describe(PersistenceLabel *labelRef, const _MusPersistenceConversion &conversion)
{
    const MidiTrack &track = conversion.getTrack();

    if (labelRef == &PersistenceLabel::NONE)
    {
        return;
    }
    String text = track.getEvent(track.getEventCount() - 1).describe();
    if (conversion.getDelay() > 0)
    {
        text += ", then ";
        text += String::valueOf(conversion.getDelay());
        text += " ticks";
    }
    labelRef->setText(text);
}

BOOLEAN MusPersistence::importEvent(PersistenceElement &in, _MusPersistenceConversion &conversion, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(EVENT_TYPE, "event");
    const BOOLEAN imported = importEventFields(in, labelRef, conversion, outProblemRef);

    in.endLabel(labelRef);
    return imported;
}

BOOLEAN MusPersistence::importEventFields(PersistenceElement &in, PersistenceLabel *labelRef,
                                          _MusPersistenceConversion &conversion, String *outProblemRef)
{
    int descriptor = 0;

    conversion.setDelay(0);
    if (!conversion.take(1))
    {
        return TRUE;
    }
    if (!check(in.readUInt8(&descriptor), outProblemRef))
    {
        return FALSE;
    }
    const int channel = conversion.getMidiChannel(descriptor & CHANNEL_MASK);
    const int kind = descriptor & KIND_MASK;
    if (kind == SCORE_END)
    {
        conversion.addEvent(MidiEvent::ofMeta(conversion.getTick(), MidiEventMetaType::END_OF_TRACK, ArrayList<int>()));
        conversion.setEnded(TRUE);
    }
    else if (kind > CHANGE_CONTROLLER)
    {
        conversion.setValid(FALSE);
        return TRUE;
    }
    else if (!conversion.take(kind == CHANGE_CONTROLLER ? 2 : 1))
    {
        return TRUE;
    }
    if (!importEventData(in, kind, channel, conversion, outProblemRef))
    {
        return FALSE;
    }
    if (conversion.isValid() && !conversion.isEnded() && (descriptor & LAST_OF_ITS_TIME) != 0 &&
        !importDelay(in, conversion, outProblemRef))
    {
        return FALSE;
    }
    if (conversion.isValid())
    {
        describe(labelRef, conversion);
    }
    return TRUE;
}

BOOLEAN MusPersistence::importEventData(PersistenceElement &in, int kind, int channel,
                                        _MusPersistenceConversion &conversion, String *outProblemRef)
{
    switch (kind)
    {
    case RELEASE_KEY:
    {
        int key = 0;
        if (!check(in.readUInt8(&key), outProblemRef))
        {
            return FALSE;
        }
        conversion.addMessage(MidiEventCommand::NOTE_OFF, channel, key & GeneralMidi::LAST_VALUE, 0);
        break;
    }
    case PRESS_KEY:
    {
        int key = 0;
        if (!check(in.readUInt8(&key), outProblemRef))
        {
            return FALSE;
        }
        if ((key & MORE) != 0)
        {
            int velocity = 0;
            if (!conversion.take(1))
            {
                return TRUE;
            }
            if (!check(in.readUInt8(&velocity), outProblemRef))
            {
                return FALSE;
            }
            velocities[channel] = velocity & GeneralMidi::LAST_VALUE;
        }
        conversion.addMessage(MidiEventCommand::NOTE_ON, channel, key & GeneralMidi::LAST_VALUE, velocities[channel]);
        break;
    }
    case PITCH_WHEEL:
    {
        int wheel = 0;
        if (!check(in.readUInt8(&wheel), outProblemRef))
        {
            return FALSE;
        }
        conversion.addMessage(MidiEventCommand::PITCH_BEND, channel, (wheel * WHEEL_STEP) & GeneralMidi::LAST_VALUE,
                              (wheel * WHEEL_STEP) >> 7);
        break;
    }
    case SYSTEM_EVENT:
    {
        int controller = 0;
        if (!check(in.readUInt8(&controller), outProblemRef))
        {
            return FALSE;
        }
        addSystemMessage(conversion, channel, controller);
        break;
    }
    case CHANGE_CONTROLLER:
    {
        int controller = 0;
        int value = 0;
        if (!check(in.readUInt8(&controller), outProblemRef) || !check(in.readUInt8(&value), outProblemRef))
        {
            return FALSE;
        }
        addControllerMessage(conversion, channel, controller, value);
        break;
    }
    default:
        // The end of the score has no data
        break;
    }
    return TRUE;
}

BOOLEAN MusPersistence::importDelay(PersistenceElement &in, _MusPersistenceConversion &conversion, String *outProblemRef)
{
    BOOLEAN more = TRUE;

    while (more)
    {
        int delay = 0;
        if (!conversion.take(1))
        {
            return TRUE;
        }
        if (!check(in.readUInt8(&delay), outProblemRef))
        {
            return FALSE;
        }
        // C++ port note: the delay stays in 32 bits, as the one of the cpp port
        conversion.setDelay((long)((((unsigned long)conversion.getDelay() << 7) | (unsigned long)(delay & GeneralMidi::LAST_VALUE)) &
                   0xFFFFFFFFUL));
        more = (delay & MORE) != 0;
    }
    conversion.setTick(conversion.getTick() + conversion.getDelay());
    return TRUE;
}

void MusPersistence::addSystemMessage(_MusPersistenceConversion &conversion, int channel, int controller)
{
    if (controller < FIRST_SYSTEM_CONTROLLER || controller > LAST_SYSTEM_CONTROLLER)
    {
        conversion.setValid(FALSE);
        return;
    }
    conversion.addMessage(MidiEventCommand::CONTROL_CHANGE, channel, CONTROLLERS[controller], 0);
}

void MusPersistence::addControllerMessage(_MusPersistenceConversion &conversion, int channel, int controller, int value)
{
    if (controller > LAST_VALUE_CONTROLLER)
    {
        conversion.setValid(FALSE);
        return;
    }
    if (controller == PROGRAM_CONTROLLER)
    {
        conversion.addMessage(MidiEventCommand::PROGRAM_CHANGE, channel, value & GeneralMidi::LAST_VALUE, 0);
    }
    else
    {
        // The values of MUS have 8 bits, but the ones of MIDI have 7
        conversion.addMessage(MidiEventCommand::CONTROL_CHANGE, channel, CONTROLLERS[controller],
                              Math::min(value, (int)GeneralMidi::LAST_VALUE));
    }
}

BOOLEAN MusPersistence::skipTheRest(PersistenceElement &in, long count, String *outProblemRef)
{
    return count <= 0 || check(in.skip(count), outProblemRef);
}
