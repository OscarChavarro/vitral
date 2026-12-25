#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/music/GusPatchPersistence.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegionText.h"

const char *const GusPatchPersistence::EXTENSION = ".pat";

static const int SIGNATURE_SIZE = 12;
static const int IDENTIFIER_SIZE = 10;
static const int DESCRIPTION_SIZE = 60;
static const int INSTRUMENT_NAME_SIZE = 16;
static const int REGION_NAME_SIZE = 7;
static const int HEADER_RESERVED = 36;
static const int INSTRUMENT_RESERVED = 40;
static const int LAYER_RESERVED = 40;
static const int REGION_RESERVED = 36;
/// The bytes of the headers of the file, with the one of its instrument, of a layer and of a sound
static const int FILE_HEADER_SIZE = 192;
static const int LAYER_HEADER_SIZE = 47;
static const int REGION_HEADER_SIZE = 96;

/// The bits of the modes of a sound
static const int OF_16_BITS = 1;
static const int UNSIGNED_SAMPLES = 2;
static const int LOOPED = 4;
static const int LOOPED_BOTH_WAYS = 8;
static const int IN_REVERSE = 16;
static const int SUSTAINED = 32;
static const int WITH_ENVELOPE = 64;

static const int FRACTION_MASK = 0x0F;
static const double FRACTIONS = 16.0;
static const int CENTERED_BALANCE = 7;
static const int LAST_BALANCE = 15;
static const double SCALE_OF_ONE = 1024.0;

/// The chip changes a volume, of 4096 steps, 44100 times in a second, or 8, 64 or 512 times fewer
static const double CHIP_RATE = 44100.0;
static const double DECIBELS_OF_DOUBLE = 6.0206;
static const double STEPS_OF_DOUBLE = 256.0;
static const double OFFSETS_OF_DOUBLE = 16.0;
static const int LAST_OFFSET = 255;
static const int SPEED_MASK = 0x3F;
static const int RANGE_SHIFT = 6;
static const int BITS_OF_RANGE = 3;

/// The rates and the sweeps of Timidity, in a hertz and in a second
static const double OSCILLATION_UNITS = 38.0;
static const double LAST_DEPTH = 255.0;
/// The semitones of the deepest vibrato, and the part of the loudness of the deepest tremolo
static const double WHOLE_VIBRATO = 4.0;
static const double WHOLE_TREMOLO = 0.25;

/// The pitch of the A of 440 Hz, in thousandths of a hertz in the files
static const double REFERENCE_PITCH = 69.0;
static const double REFERENCE_FREQUENCY = 440000.0;
static const double KEYS_OF_OCTAVE = 12.0;

/// BORROW: string constant; never deleted.
static const char *const INSTRUMENT_TYPE = "vsdk.toolkit.media.music.synthesis.SampledInstrument";
/// BORROW: string constant; never deleted.
static const char *const REGIONS_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion[]";
/// BORROW: string constant; never deleted.
static const char *const REGION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion";
/// BORROW: string constant; never deleted.
static const char *const ENVELOPE_TYPE = "vsdk.toolkit.media.music.synthesis.SampledEnvelope";
/// BORROW: string constant; never deleted.
static const char *const OSCILLATION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledOscillation";
/// BORROW: string constant; never deleted.
static const char *const HEADER_TYPE = "gusPatchHeader";
/// BORROW: string constant; never deleted.
static const char *const INSTRUMENT_HEADER_TYPE = "gusInstrumentHeader";
/// BORROW: string constant; never deleted.
static const char *const LAYERS_TYPE = "gusLayer[]";
/// BORROW: string constant; never deleted.
static const char *const LAYER_TYPE = "gusLayer";
/// BORROW: string constant; never deleted.
static const char *const BYTES_TYPE = "uint8[]";
/// BORROW: string constant; never deleted.
static const char *const FIELD_TYPE = "gusField";

// C++ port note: the most bytes of one call to PersistenceElement::readBytes, whose count is an int (of 16 bits on
// Turbo C++ 3.0)
static const int READ_PIECE = 0x4000;

BOOLEAN GusPatchPersistence::check(int status, String *outProblemRef)
{
    if (status != PERSISTENCE_OK)
    {
        *outProblemRef = "GusPatchPersistence: can not read the patch";
        return FALSE;
    }
    return TRUE;
}

SampledInstrument *GusPatchPersistence::importPatch(PersistenceElement &in, long length, String *outProblemRef)
{
    String text;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(INSTRUMENT_TYPE, "patch");
    /// OWN: returned to the caller.
    SampledInstrument *instrument = importFields(in, length, &text, outProblemRef);

    if (instrument != NULL)
    {
        labelRef->setText(text);
    }
    // After a problem, it also ends the labels started inside it
    in.endLabel(labelRef);
    return instrument;
}

SampledInstrument *GusPatchPersistence::importFields(PersistenceElement &in, long length, String *outTextRef,
                                                     String *outProblemRef)
{
    long start = 0;
    long instrumentNumber = 0;
    String name;
    unsigned long instrumentSize = 0;
    int layerCount = 0;
    ArrayList<SampledRegion> regions;
    int i;

    if (length < FILE_HEADER_SIZE)
    {
        *outProblemRef = "GusPatchPersistence: no header";
        return NULL;
    }
    if (!check(in.position(&start), outProblemRef) || !importHeader(in, outProblemRef))
    {
        return NULL;
    }
    const long end = start + length;

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *instrumentLabelRef = in.startLabel(INSTRUMENT_HEADER_TYPE, "instrument");
    if (!check(in.readUInt16LE(&instrumentNumber), outProblemRef) ||
        !check(in.readFixedSizeAsciiString(INSTRUMENT_NAME_SIZE, &name), outProblemRef) ||
        !check(in.readUInt32LE(&instrumentSize), outProblemRef) || !check(in.readUInt8(&layerCount), outProblemRef) ||
        !check(in.skip(INSTRUMENT_RESERVED), outProblemRef))
    {
        return NULL;
    }
    in.endLabel(instrumentLabelRef);

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *layersLabelRef = in.startLabel(LAYERS_TYPE, "layers");
    for (i = 0; i < layerCount; i++)
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
        /// deleted here.
        PersistenceLabel *layerLabelRef = in.startLabel(LAYER_TYPE, "layer");
        long place = 0;
        int regionCount = 0;
        if (!check(in.position(&place), outProblemRef) ||
            !importLayer(in, end - place, &regions, &regionCount, outProblemRef))
        {
            return NULL;
        }
        layerLabelRef->setText(describeSounds(regionCount));
        in.endLabel(layerLabelRef);
    }
    in.endLabel(layersLabelRef);
    if (regions.size() == 0)
    {
        *outProblemRef = "GusPatchPersistence: no sounds";
        return NULL;
    }
    *outTextRef = name;
    *outTextRef += name.isEmpty() ? "" : ", ";
    *outTextRef += describeSounds(regions.size());
    return new SampledInstrument(name, regions);
}

BOOLEAN GusPatchPersistence::importHeader(PersistenceElement &in, String *outProblemRef)
{
    String signature;
    String identifier;
    String description;
    int instrumentCount = 0;
    int voiceCount = 0;
    int channelCount = 0;
    long waveCount = 0;
    long masterVolume = 0;
    unsigned long dataSize = 0;

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *headerLabelRef = in.startLabel(HEADER_TYPE, "header");
    if (!check(in.readFixedSizeAsciiString(SIGNATURE_SIZE, &signature), outProblemRef))
    {
        return FALSE;
    }
    if (!signature.startsWith("GF1PATCH1"))
    {
        *outProblemRef = "GusPatchPersistence: not a patch";
        return FALSE;
    }
    if (!check(in.readFixedSizeAsciiString(IDENTIFIER_SIZE, &identifier), outProblemRef) ||
        !check(in.readFixedSizeAsciiString(DESCRIPTION_SIZE, &description), outProblemRef) ||
        !check(in.readUInt8(&instrumentCount), outProblemRef) || !check(in.readUInt8(&voiceCount), outProblemRef) ||
        !check(in.readUInt8(&channelCount), outProblemRef) || !check(in.readUInt16LE(&waveCount), outProblemRef) ||
        !check(in.readUInt16LE(&masterVolume), outProblemRef) || !check(in.readUInt32LE(&dataSize), outProblemRef) ||
        !check(in.skip(HEADER_RESERVED), outProblemRef))
    {
        return FALSE;
    }
    in.endLabel(headerLabelRef);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importLayer(PersistenceElement &in, long room, ArrayList<SampledRegion> *outRegionsRef,
                                         int *outRegionCountRef, String *outProblemRef)
{
    int duplicated = 0;
    int layerNumber = 0;
    unsigned long layerSize = 0;
    long start = 0;
    int i;

    if (room < LAYER_HEADER_SIZE)
    {
        *outProblemRef = "GusPatchPersistence: a layer goes past the end";
        return FALSE;
    }
    if (!check(in.position(&start), outProblemRef) || !check(in.readUInt8(&duplicated), outProblemRef) ||
        !check(in.readUInt8(&layerNumber), outProblemRef) || !check(in.readUInt32LE(&layerSize), outProblemRef) ||
        !check(in.readUInt8(outRegionCountRef), outProblemRef) || !check(in.skip(LAYER_RESERVED), outProblemRef))
    {
        return FALSE;
    }
    const long end = start + room;

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *regionsLabelRef = in.startLabel(REGIONS_TYPE, "regions");
    for (i = 0; i < *outRegionCountRef; i++)
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
        /// deleted here.
        PersistenceLabel *regionLabelRef = in.startLabel(REGION_TYPE, "region");
        long place = 0;
        if (!check(in.position(&place), outProblemRef) ||
            !importRegion(in, end - place, regionLabelRef, outRegionsRef, outProblemRef))
        {
            return FALSE;
        }
        in.endLabel(regionLabelRef);
    }
    in.endLabel(regionsLabelRef);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importByte(PersistenceElement &in, const char *nameRef, String (*describe)(long),
                                        int *outValueRef, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(FIELD_TYPE, nameRef);

    if (!check(in.readUInt8(outValueRef), outProblemRef))
    {
        return FALSE;
    }
    String text = String::valueOf(*outValueRef);
    text += ": ";
    text += describe(*outValueRef);
    labelRef->setText(text);
    in.endLabel(labelRef);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importShort(PersistenceElement &in, const char *nameRef, String (*describe)(long),
                                         long *outValueRef, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(FIELD_TYPE, nameRef);

    if (!check(in.readUInt16LE(outValueRef), outProblemRef))
    {
        return FALSE;
    }
    String text = String::valueOf(*outValueRef);
    text += ": ";
    text += describe(*outValueRef);
    labelRef->setText(text);
    in.endLabel(labelRef);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importFrequency(PersistenceElement &in, const char *nameRef, unsigned long *outFrequencyRef,
                                             String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(FIELD_TYPE, nameRef);

    if (!check(in.readUInt32LE(outFrequencyRef), outProblemRef))
    {
        return FALSE;
    }
    labelRef->setText(describeFrequency(*outFrequencyRef));
    in.endLabel(labelRef);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importRegion(PersistenceElement &in, long room, PersistenceLabel *labelRef,
                                          ArrayList<SampledRegion> *outRegionsRef, String *outProblemRef)
{
    String regionName;
    int loopFractions = 0;
    unsigned long dataSize = 0;
    unsigned long loopStart = 0;
    unsigned long loopEnd = 0;
    long sampleRate = 0;
    unsigned long lowFrequency = 0;
    unsigned long highFrequency = 0;
    unsigned long rootFrequency = 0;
    long tuning = 0;
    int balance = 0;
    SampledEnvelope pointedEnvelope = SampledEnvelope::flat();
    SampledOscillation tremolo = SampledOscillation::still();
    SampledOscillation vibrato = SampledOscillation::still();
    int modes = 0;
    long scaleKey = 0;
    long scale = 0;
    ArrayList<short> samples;

    if (room < REGION_HEADER_SIZE)
    {
        *outProblemRef = "GusPatchPersistence: a sound goes past the end";
        return FALSE;
    }
    if (!check(in.readFixedSizeAsciiString(REGION_NAME_SIZE, &regionName), outProblemRef) ||
        !importByte(in, "loopFractions", describeFractions, &loopFractions, outProblemRef) ||
        !check(in.readUInt32LE(&dataSize), outProblemRef) || !check(in.readUInt32LE(&loopStart), outProblemRef) ||
        !check(in.readUInt32LE(&loopEnd), outProblemRef) || !check(in.readUInt16LE(&sampleRate), outProblemRef) ||
        !importFrequency(in, "lowFrequency", &lowFrequency, outProblemRef) ||
        !importFrequency(in, "highFrequency", &highFrequency, outProblemRef) ||
        !importFrequency(in, "rootFrequency", &rootFrequency, outProblemRef) ||
        !check(in.readUInt16LE(&tuning), outProblemRef) ||
        !importByte(in, "balance", describeBalance, &balance, outProblemRef) ||
        !importEnvelope(in, &pointedEnvelope, outProblemRef) ||
        !importOscillation(in, "tremolo", WHOLE_TREMOLO, &tremolo, outProblemRef) ||
        !importOscillation(in, "vibrato", WHOLE_VIBRATO, &vibrato, outProblemRef) ||
        !importByte(in, "modes", describeModes, &modes, outProblemRef) ||
        !importShort(in, "scaleKey", describeScaleKey, &scaleKey, outProblemRef) ||
        !importShort(in, "scale", describeScale, &scale, outProblemRef) || !check(in.skip(REGION_RESERVED), outProblemRef))
    {
        return FALSE;
    }
    if (dataSize > (unsigned long)(room - REGION_HEADER_SIZE))
    {
        *outProblemRef = "GusPatchPersistence: the samples go past the end";
        return FALSE;
    }
    if (sampleRate == 0 || rootFrequency == 0)
    {
        *outProblemRef = "GusPatchPersistence: a sound without a rate or a pitch";
        return FALSE;
    }
    if (!importSamples(in, (long)dataSize, modes, &samples, outProblemRef))
    {
        return FALSE;
    }

    SampledRegion region(samples, sampleRate, pitchOf(rootFrequency));
    region.setPitches(pitchOf(lowFrequency), pitchOf(highFrequency));
    setLoop(region, loopStart, loopEnd, loopFractions, modes);
    region.setScale((int)scaleKey, scale / SCALE_OF_ONE);
    region.setBalance(balanceOf(balance));
    if ((modes & WITH_ENVELOPE) != 0)
    {
        region.setEnvelope(pointedEnvelope.withHold((modes & SUSTAINED) != 0));
    }
    region.setTremolo(tremolo);
    region.setVibrato(vibrato);
    labelRef->setText(describeRegion(region));
    outRegionsRef->add(region);
    return TRUE;
}

String GusPatchPersistence::describeRegion(const SampledRegion &region)
{
    String text = SampledRegionText::describePitch(region.getRootPitch());

    text += ", ";
    text += String::valueOf(region.getSampleRate());
    text += " Hz, ";
    text += SampledRegionText::describeTime((double)region.getSamples().size() / region.getSampleRate());
    return text;
}

String GusPatchPersistence::describeSounds(long count)
{
    String text = String::valueOf(count);

    text += count == 1 ? " sound" : " sounds";
    return text;
}

String GusPatchPersistence::describeFractions(long fractions)
{
    String text = String::valueOf(fractions & FRACTION_MASK);

    text += "/16 and ";
    text += String::valueOf((fractions >> 4) & FRACTION_MASK);
    text += "/16 of a frame";
    return text;
}

String GusPatchPersistence::describeFrequency(unsigned long frequency)
{
    String text = String::valueOf(frequency);

    if (frequency != 0)
    {
        text += ": ";
        text += SampledRegionText::describeNumber(frequency / 1000.0, 1);
        text += " Hz, ";
        text += SampledRegionText::describePitch(pitchOf(frequency));
    }
    return text;
}

String GusPatchPersistence::describeBalance(long balance)
{
    return SampledRegionText::describeBalance(balanceOf((int)balance));
}

String GusPatchPersistence::describeModes(long modes)
{
    String text((modes & OF_16_BITS) != 0 ? "16 bits" : "8 bits");

    text += (modes & UNSIGNED_SAMPLES) != 0 ? " without a sign" : "";
    if ((modes & LOOPED) != 0)
    {
        text += (modes & LOOPED_BOTH_WAYS) != 0 ? ", loop of both ways" : ", loop";
    }
    text += (modes & IN_REVERSE) != 0 ? ", in reverse" : "";
    text += (modes & WITH_ENVELOPE) != 0 ? ", envelope" : "";
    text += (modes & SUSTAINED) != 0 ? ", held by the key" : "";
    return text;
}

String GusPatchPersistence::describeScaleKey(long key)
{
    return GeneralMidi::getNoteName((int)key);
}

String GusPatchPersistence::describeScale(long scale)
{
    return SampledRegionText::describeScale(scale / SCALE_OF_ONE);
}

String GusPatchPersistence::describeRate(long rate)
{
    String text = SampledRegionText::describeNumber(speedOf((int)rate), 1);

    text += " dB in a second";
    return text;
}

String GusPatchPersistence::describeOffset(long offset)
{
    return SampledRegionText::describeLoss(lossOf((int)offset));
}

String GusPatchPersistence::describeSweep(long sweep)
{
    String text("whole in ");

    text += SampledRegionText::describeTime(sweep / OSCILLATION_UNITS);
    return text;
}

String GusPatchPersistence::describeOscillationRate(long rate)
{
    String text = SampledRegionText::describeNumber(rate / OSCILLATION_UNITS, 1);

    text += " Hz";
    return text;
}

String GusPatchPersistence::describeDepth(long depth)
{
    String text = String::valueOf(Math::round(100.0 * depth / LAST_DEPTH));

    text += " % of the deepest one";
    return text;
}

double GusPatchPersistence::balanceOf(int balance)
{
    return (double)(balance - CENTERED_BALANCE) /
           (balance < CENTERED_BALANCE ? CENTERED_BALANCE : LAST_BALANCE - CENTERED_BALANCE);
}

double GusPatchPersistence::speedOf(int rate)
{
    const double steps = (rate & SPEED_MASK) * CHIP_RATE / (1 << (BITS_OF_RANGE * (rate >> RANGE_SHIFT)));
    return steps / STEPS_OF_DOUBLE * DECIBELS_OF_DOUBLE;
}

double GusPatchPersistence::lossOf(int offset)
{
    return (LAST_OFFSET - offset) / OFFSETS_OF_DOUBLE * DECIBELS_OF_DOUBLE;
}

void GusPatchPersistence::setLoop(SampledRegion &region, unsigned long loopStart, unsigned long loopEnd,
                                  int fractions, int modes)
{
    if ((modes & LOOPED) == 0)
    {
        return;
    }
    const int frameSize = (modes & OF_16_BITS) != 0 ? 2 : 1;
    const double start = loopStart / frameSize + (fractions & FRACTION_MASK) / FRACTIONS;
    const double end = loopEnd / frameSize + ((fractions >> 4) & FRACTION_MASK) / FRACTIONS;
    const double frames = (double)region.getSamples().size();
    const BOOLEAN turned = (modes & IN_REVERSE) != 0;
    region.setLoop(turned ? frames - end : start, turned ? frames - start : end, (modes & LOOPED_BOTH_WAYS) != 0);
}

BOOLEAN GusPatchPersistence::importSamples(PersistenceElement &in, long size, int modes, ArrayList<short> *outSamplesRef,
                                           String *outProblemRef)
{
    const BOOLEAN wide = (modes & OF_16_BITS) != 0;
    const long frames = size / (wide ? 2 : 1);
    ArrayList<unsigned char> data;
    long i;

#ifdef __TURBOC__
    // One segment at most: no huge pointers in the program memory
    if (frames > 32767L)
    {
        *outProblemRef = "GusPatchPersistence: a sound does not fit in 64 KB";
        return FALSE;
    }
#endif
    // C++ port note: the exact size, since a list that grows by itself would pass the 64 KB of an array of DOS before
    data.ensureCapacity(size);
    for (i = 0; i < size; i++)
    {
        if (!data.add(0))
        {
            *outProblemRef = "GusPatchPersistence: no memory for the samples";
            return FALSE;
        }
    }
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(wide ? "short[]" : "byte[]", "samples");
    for (i = 0; i < size; i += READ_PIECE)
    {
        const long piece = Math::min((long)READ_PIECE, size - i);
        if (!check(in.readBytes(&data.get(i), 0, (int)piece), outProblemRef))
        {
            return FALSE;
        }
    }
    in.endLabel(labelRef);
    *outSamplesRef = samplesOf(data, modes);
    if (outSamplesRef->size() != frames)
    {
        *outProblemRef = "GusPatchPersistence: no memory for the samples";
        return FALSE;
    }
    return TRUE;
}

ArrayList<short> GusPatchPersistence::samplesOf(const ArrayList<unsigned char> &data, int modes)
{
    const BOOLEAN wide = (modes & OF_16_BITS) != 0;
    const long sign = (modes & UNSIGNED_SAMPLES) != 0 ? 0x8000L : 0L;
    const long frames = data.size() / (wide ? 2 : 1);
    ArrayList<short> samples;
    long i;

    samples.ensureCapacity(frames);
    for (i = 0; i < frames; i++)
    {
        const long frame = (modes & IN_REVERSE) != 0 ? frames - 1 - i : i;
        long bits;
        if (wide)
        {
            bits = (long)data.get(2 * frame) | ((long)data.get(2 * frame + 1) << 8);
        }
        else
        {
            bits = (long)data.get(frame) << 8;
        }
        samples.add((short)(bits ^ sign));
    }
    return samples;
}

BOOLEAN GusPatchPersistence::importEnvelope(PersistenceElement &in, SampledEnvelope *outEnvelopeRef, String *outProblemRef)
{
    double levels[SampledEnvelope::LEVELS];
    double speeds[SampledEnvelope::LEVELS];
    int value = 0;
    int i;

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *envelopeLabelRef = in.startLabel(ENVELOPE_TYPE, "envelope");
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *ratesLabelRef = in.startLabel(BYTES_TYPE, "rates");
    for (i = 0; i < SampledEnvelope::LEVELS; i++)
    {
        if (!importByte(in, "rate", describeRate, &value, outProblemRef))
        {
            return FALSE;
        }
        speeds[i] = speedOf(value);
    }
    in.endLabel(ratesLabelRef);

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *offsetsLabelRef = in.startLabel(BYTES_TYPE, "offsets");
    for (i = 0; i < SampledEnvelope::LEVELS; i++)
    {
        if (!importByte(in, "offset", describeOffset, &value, outProblemRef))
        {
            return FALSE;
        }
        levels[i] = lossOf(value);
    }
    in.endLabel(offsetsLabelRef);
    in.endLabel(envelopeLabelRef);
    *outEnvelopeRef = SampledEnvelope(levels, speeds, FALSE);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importOscillation(PersistenceElement &in, const char *nameRef, double wholeDepth,
                                               SampledOscillation *outOscillationRef, String *outProblemRef)
{
    int sweep = 0;
    int rate = 0;
    int depth = 0;

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *oscillationLabelRef = in.startLabel(OSCILLATION_TYPE, nameRef);
    if (!importByte(in, "sweep", describeSweep, &sweep, outProblemRef) ||
        !importByte(in, "rate", describeOscillationRate, &rate, outProblemRef) ||
        !importByte(in, "depth", describeDepth, &depth, outProblemRef))
    {
        return FALSE;
    }
    *outOscillationRef = SampledOscillation::still();
    if (depth != 0)
    {
        *outOscillationRef = SampledOscillation(rate / OSCILLATION_UNITS, depth / LAST_DEPTH * wholeDepth,
                                             sweep / OSCILLATION_UNITS);
    }
    oscillationLabelRef->setText(
        SampledRegionText::describeOscillation(*outOscillationRef, String(nameRef).equals("vibrato")));
    in.endLabel(oscillationLabelRef);
    return TRUE;
}

double GusPatchPersistence::pitchOf(unsigned long frequency)
{
    return frequency == 0 ? 0.0
                          : REFERENCE_PITCH +
                                KEYS_OF_OCTAVE * (Math::log10(frequency / REFERENCE_FREQUENCY) / Math::log10(2.0));
}

BOOLEAN GusPatchPersistence::importFiles(const String &folder, const ArrayList<String> &files,
                                         SampledInstrumentBank &bank, String *outProblemRef)
{
    long i;

    for (i = 0; i < files.size(); i++)
    {
        /// OWN: new instrument of `importPatch`, or null; handed to `bank`, whose destructor
        /// deletes it.
        SampledInstrument *instrument = NULL;
        long length = 0;
        if (bank.hasFile(files.get(i)))
        {
            continue;
        }
        String path(folder);
        path += "/";
        path += files.get(i);
        path += EXTENSION;
        /// OWN: deleted in this function.
        FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
        if (in == NULL)
        {
            *outProblemRef = "GusPatchPersistence: can not open ";
            *outProblemRef += path;
            return FALSE;
        }
        if (check(in->length(&length), outProblemRef))
        {
            instrument = importPatch(*in, length, outProblemRef);
        }
        delete in;
        if (instrument == NULL)
        {
            *outProblemRef += ": ";
            *outProblemRef += path;
            return FALSE;
        }
        bank.addInstrument(files.get(i), instrument);
    }
    return TRUE;
}
