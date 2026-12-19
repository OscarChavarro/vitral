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

static const char *const INSTRUMENT_TYPE = "vsdk.toolkit.media.music.synthesis.SampledInstrument";
static const char *const REGIONS_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion[]";
static const char *const REGION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion";
static const char *const ENVELOPE_TYPE = "vsdk.toolkit.media.music.synthesis.SampledEnvelope";
static const char *const OSCILLATION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledOscillation";
static const char *const HEADER_TYPE = "gusPatchHeader";
static const char *const INSTRUMENT_HEADER_TYPE = "gusInstrumentHeader";
static const char *const LAYERS_TYPE = "gusLayer[]";
static const char *const LAYER_TYPE = "gusLayer";
static const char *const BYTES_TYPE = "uint8[]";
static const char *const FIELD_TYPE = "gusField";

// C++ port note: the most bytes of one call to PersistenceElement::readBytes, whose count is an int (of 16 bits on
// Turbo C++ 3.0)
static const int READ_PIECE = 0x4000;

BOOLEAN GusPatchPersistence::check(int status, String *outProblem)
{
    if (status != PERSISTENCE_OK)
    {
        *outProblem = "GusPatchPersistence: can not read the patch";
        return FALSE;
    }
    return TRUE;
}

SampledInstrument *GusPatchPersistence::importPatch(PersistenceElement &in, long length, String *outProblem)
{
    String text;
    PersistenceLabel *label = in.startLabel(INSTRUMENT_TYPE, "patch");
    SampledInstrument *instrument = importFields(in, length, &text, outProblem);

    if (instrument != NULL)
    {
        label->setText(text);
    }
    // After a problem, it also ends the labels started inside it
    in.endLabel(label);
    return instrument;
}

SampledInstrument *GusPatchPersistence::importFields(PersistenceElement &in, long length, String *outText,
                                                     String *outProblem)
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
        *outProblem = "GusPatchPersistence: no header";
        return NULL;
    }
    if (!check(in.position(&start), outProblem) || !importHeader(in, outProblem))
    {
        return NULL;
    }
    const long end = start + length;

    PersistenceLabel *instrumentLabel = in.startLabel(INSTRUMENT_HEADER_TYPE, "instrument");
    if (!check(in.readUInt16LE(&instrumentNumber), outProblem) ||
        !check(in.readFixedSizeAsciiString(INSTRUMENT_NAME_SIZE, &name), outProblem) ||
        !check(in.readUInt32LE(&instrumentSize), outProblem) || !check(in.readUInt8(&layerCount), outProblem) ||
        !check(in.skip(INSTRUMENT_RESERVED), outProblem))
    {
        return NULL;
    }
    in.endLabel(instrumentLabel);

    PersistenceLabel *layersLabel = in.startLabel(LAYERS_TYPE, "layers");
    for (i = 0; i < layerCount; i++)
    {
        PersistenceLabel *layerLabel = in.startLabel(LAYER_TYPE, "layer");
        long place = 0;
        int regionCount = 0;
        if (!check(in.position(&place), outProblem) ||
            !importLayer(in, end - place, &regions, &regionCount, outProblem))
        {
            return NULL;
        }
        layerLabel->setText(describeSounds(regionCount));
        in.endLabel(layerLabel);
    }
    in.endLabel(layersLabel);
    if (regions.size() == 0)
    {
        *outProblem = "GusPatchPersistence: no sounds";
        return NULL;
    }
    *outText = name;
    *outText += name.isEmpty() ? "" : ", ";
    *outText += describeSounds(regions.size());
    return new SampledInstrument(name, regions);
}

BOOLEAN GusPatchPersistence::importHeader(PersistenceElement &in, String *outProblem)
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

    PersistenceLabel *headerLabel = in.startLabel(HEADER_TYPE, "header");
    if (!check(in.readFixedSizeAsciiString(SIGNATURE_SIZE, &signature), outProblem))
    {
        return FALSE;
    }
    if (!signature.startsWith("GF1PATCH1"))
    {
        *outProblem = "GusPatchPersistence: not a patch";
        return FALSE;
    }
    if (!check(in.readFixedSizeAsciiString(IDENTIFIER_SIZE, &identifier), outProblem) ||
        !check(in.readFixedSizeAsciiString(DESCRIPTION_SIZE, &description), outProblem) ||
        !check(in.readUInt8(&instrumentCount), outProblem) || !check(in.readUInt8(&voiceCount), outProblem) ||
        !check(in.readUInt8(&channelCount), outProblem) || !check(in.readUInt16LE(&waveCount), outProblem) ||
        !check(in.readUInt16LE(&masterVolume), outProblem) || !check(in.readUInt32LE(&dataSize), outProblem) ||
        !check(in.skip(HEADER_RESERVED), outProblem))
    {
        return FALSE;
    }
    in.endLabel(headerLabel);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importLayer(PersistenceElement &in, long room, ArrayList<SampledRegion> *outRegions,
                                         int *outRegionCount, String *outProblem)
{
    int duplicated = 0;
    int layerNumber = 0;
    unsigned long layerSize = 0;
    long start = 0;
    int i;

    if (room < LAYER_HEADER_SIZE)
    {
        *outProblem = "GusPatchPersistence: a layer goes past the end";
        return FALSE;
    }
    if (!check(in.position(&start), outProblem) || !check(in.readUInt8(&duplicated), outProblem) ||
        !check(in.readUInt8(&layerNumber), outProblem) || !check(in.readUInt32LE(&layerSize), outProblem) ||
        !check(in.readUInt8(outRegionCount), outProblem) || !check(in.skip(LAYER_RESERVED), outProblem))
    {
        return FALSE;
    }
    const long end = start + room;

    PersistenceLabel *regionsLabel = in.startLabel(REGIONS_TYPE, "regions");
    for (i = 0; i < *outRegionCount; i++)
    {
        PersistenceLabel *regionLabel = in.startLabel(REGION_TYPE, "region");
        long place = 0;
        if (!check(in.position(&place), outProblem) ||
            !importRegion(in, end - place, regionLabel, outRegions, outProblem))
        {
            return FALSE;
        }
        in.endLabel(regionLabel);
    }
    in.endLabel(regionsLabel);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importByte(PersistenceElement &in, const char *name, String (*describe)(long),
                                        int *outValue, String *outProblem)
{
    PersistenceLabel *label = in.startLabel(FIELD_TYPE, name);

    if (!check(in.readUInt8(outValue), outProblem))
    {
        return FALSE;
    }
    String text = String::valueOf(*outValue);
    text += ": ";
    text += describe(*outValue);
    label->setText(text);
    in.endLabel(label);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importShort(PersistenceElement &in, const char *name, String (*describe)(long),
                                         long *outValue, String *outProblem)
{
    PersistenceLabel *label = in.startLabel(FIELD_TYPE, name);

    if (!check(in.readUInt16LE(outValue), outProblem))
    {
        return FALSE;
    }
    String text = String::valueOf(*outValue);
    text += ": ";
    text += describe(*outValue);
    label->setText(text);
    in.endLabel(label);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importFrequency(PersistenceElement &in, const char *name, unsigned long *outFrequency,
                                             String *outProblem)
{
    PersistenceLabel *label = in.startLabel(FIELD_TYPE, name);

    if (!check(in.readUInt32LE(outFrequency), outProblem))
    {
        return FALSE;
    }
    label->setText(describeFrequency(*outFrequency));
    in.endLabel(label);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importRegion(PersistenceElement &in, long room, PersistenceLabel *label,
                                          ArrayList<SampledRegion> *outRegions, String *outProblem)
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
        *outProblem = "GusPatchPersistence: a sound goes past the end";
        return FALSE;
    }
    if (!check(in.readFixedSizeAsciiString(REGION_NAME_SIZE, &regionName), outProblem) ||
        !importByte(in, "loopFractions", describeFractions, &loopFractions, outProblem) ||
        !check(in.readUInt32LE(&dataSize), outProblem) || !check(in.readUInt32LE(&loopStart), outProblem) ||
        !check(in.readUInt32LE(&loopEnd), outProblem) || !check(in.readUInt16LE(&sampleRate), outProblem) ||
        !importFrequency(in, "lowFrequency", &lowFrequency, outProblem) ||
        !importFrequency(in, "highFrequency", &highFrequency, outProblem) ||
        !importFrequency(in, "rootFrequency", &rootFrequency, outProblem) ||
        !check(in.readUInt16LE(&tuning), outProblem) ||
        !importByte(in, "balance", describeBalance, &balance, outProblem) ||
        !importEnvelope(in, &pointedEnvelope, outProblem) ||
        !importOscillation(in, "tremolo", WHOLE_TREMOLO, &tremolo, outProblem) ||
        !importOscillation(in, "vibrato", WHOLE_VIBRATO, &vibrato, outProblem) ||
        !importByte(in, "modes", describeModes, &modes, outProblem) ||
        !importShort(in, "scaleKey", describeScaleKey, &scaleKey, outProblem) ||
        !importShort(in, "scale", describeScale, &scale, outProblem) || !check(in.skip(REGION_RESERVED), outProblem))
    {
        return FALSE;
    }
    if (dataSize > (unsigned long)(room - REGION_HEADER_SIZE))
    {
        *outProblem = "GusPatchPersistence: the samples go past the end";
        return FALSE;
    }
    if (sampleRate == 0 || rootFrequency == 0)
    {
        *outProblem = "GusPatchPersistence: a sound without a rate or a pitch";
        return FALSE;
    }
    if (!importSamples(in, (long)dataSize, modes, &samples, outProblem))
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
    label->setText(describeRegion(region));
    outRegions->add(region);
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

BOOLEAN GusPatchPersistence::importSamples(PersistenceElement &in, long size, int modes, ArrayList<short> *outSamples,
                                           String *outProblem)
{
    const BOOLEAN wide = (modes & OF_16_BITS) != 0;
    const long frames = size / (wide ? 2 : 1);
    ArrayList<unsigned char> data;
    long i;

#ifdef __TURBOC__
    // One segment at most: no huge pointers in the program memory
    if (frames > 32767L)
    {
        *outProblem = "GusPatchPersistence: a sound does not fit in 64 KB";
        return FALSE;
    }
#endif
    // C++ port note: the exact size, since a list that grows by itself would pass the 64 KB of an array of DOS before
    data.ensureCapacity(size);
    for (i = 0; i < size; i++)
    {
        if (!data.add(0))
        {
            *outProblem = "GusPatchPersistence: no memory for the samples";
            return FALSE;
        }
    }
    PersistenceLabel *label = in.startLabel(wide ? "short[]" : "byte[]", "samples");
    for (i = 0; i < size; i += READ_PIECE)
    {
        const long piece = Math::min((long)READ_PIECE, size - i);
        if (!check(in.readBytes(&data.get(i), 0, (int)piece), outProblem))
        {
            return FALSE;
        }
    }
    in.endLabel(label);
    *outSamples = samplesOf(data, modes);
    if (outSamples->size() != frames)
    {
        *outProblem = "GusPatchPersistence: no memory for the samples";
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

BOOLEAN GusPatchPersistence::importEnvelope(PersistenceElement &in, SampledEnvelope *outEnvelope, String *outProblem)
{
    double levels[SampledEnvelope::LEVELS];
    double speeds[SampledEnvelope::LEVELS];
    int value = 0;
    int i;

    PersistenceLabel *envelopeLabel = in.startLabel(ENVELOPE_TYPE, "envelope");
    PersistenceLabel *ratesLabel = in.startLabel(BYTES_TYPE, "rates");
    for (i = 0; i < SampledEnvelope::LEVELS; i++)
    {
        if (!importByte(in, "rate", describeRate, &value, outProblem))
        {
            return FALSE;
        }
        speeds[i] = speedOf(value);
    }
    in.endLabel(ratesLabel);

    PersistenceLabel *offsetsLabel = in.startLabel(BYTES_TYPE, "offsets");
    for (i = 0; i < SampledEnvelope::LEVELS; i++)
    {
        if (!importByte(in, "offset", describeOffset, &value, outProblem))
        {
            return FALSE;
        }
        levels[i] = lossOf(value);
    }
    in.endLabel(offsetsLabel);
    in.endLabel(envelopeLabel);
    *outEnvelope = SampledEnvelope(levels, speeds, FALSE);
    return TRUE;
}

BOOLEAN GusPatchPersistence::importOscillation(PersistenceElement &in, const char *name, double wholeDepth,
                                               SampledOscillation *outOscillation, String *outProblem)
{
    int sweep = 0;
    int rate = 0;
    int depth = 0;

    PersistenceLabel *oscillationLabel = in.startLabel(OSCILLATION_TYPE, name);
    if (!importByte(in, "sweep", describeSweep, &sweep, outProblem) ||
        !importByte(in, "rate", describeOscillationRate, &rate, outProblem) ||
        !importByte(in, "depth", describeDepth, &depth, outProblem))
    {
        return FALSE;
    }
    *outOscillation = SampledOscillation::still();
    if (depth != 0)
    {
        *outOscillation = SampledOscillation(rate / OSCILLATION_UNITS, depth / LAST_DEPTH * wholeDepth,
                                             sweep / OSCILLATION_UNITS);
    }
    oscillationLabel->setText(
        SampledRegionText::describeOscillation(*outOscillation, String(name).equals("vibrato")));
    in.endLabel(oscillationLabel);
    return TRUE;
}

double GusPatchPersistence::pitchOf(unsigned long frequency)
{
    return frequency == 0 ? 0.0
                          : REFERENCE_PITCH +
                                KEYS_OF_OCTAVE * (Math::log10(frequency / REFERENCE_FREQUENCY) / Math::log10(2.0));
}

BOOLEAN GusPatchPersistence::importFiles(const String &folder, const ArrayList<String> &files,
                                         SampledInstrumentBank &bank, String *outProblem)
{
    long i;

    for (i = 0; i < files.size(); i++)
    {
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
        FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
        if (in == NULL)
        {
            *outProblem = "GusPatchPersistence: can not open ";
            *outProblem += path;
            return FALSE;
        }
        if (check(in->length(&length), outProblem))
        {
            instrument = importPatch(*in, length, outProblem);
        }
        delete in;
        if (instrument == NULL)
        {
            *outProblem += ": ";
            *outProblem += path;
            return FALSE;
        }
        bank.addInstrument(files.get(i), instrument);
    }
    return TRUE;
}
