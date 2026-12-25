package vsdk.toolkit.io.music;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.synthesis.SampledEnvelope;
import vsdk.toolkit.media.music.synthesis.SampledInstrument;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentBank;
import vsdk.toolkit.media.music.synthesis.SampledOscillation;
import vsdk.toolkit.media.music.synthesis.SampledRegion;
import vsdk.toolkit.media.music.synthesis.SampledRegionText;

/**
Reads the patches of the Gravis UltraSound (PAT files of the versions 1.00 and 1.10), which Timidity and the freepats
use too, as `SampledInstrument`s: a header, an instrument, its layers, and the recorded sounds of each one with their
pitches, their loops, their envelopes and their samples, of 8 or 16 bits. Every number is little endian.

What is of the card stays here: the six points of an envelope are volumes of its chip (GF1), where 16 steps are the
double of loudness, with a speed for each one of a mantissa of 6 bits and one of four ranges; the loops count bytes,
with sixteenths of a frame; the frequencies are in thousandths of a hertz; and the sweeps, the rates and the depths of
the tremolo and the vibrato are the ones that Timidity takes. A sound of samples in reverse is turned around.

Each field is read on its own, inside the labels of its layer, its region and its envelope, whose texts tell what the
numbers of the card are.
*/
public final class GusPatchPersistence
{
    public static final String EXTENSION = ".pat";

    private static final int SIGNATURE_SIZE = 12;
    private static final int IDENTIFIER_SIZE = 10;
    private static final int DESCRIPTION_SIZE = 60;
    private static final int INSTRUMENT_NAME_SIZE = 16;
    private static final int REGION_NAME_SIZE = 7;
    private static final int HEADER_RESERVED = 36;
    private static final int INSTRUMENT_RESERVED = 40;
    private static final int LAYER_RESERVED = 40;
    private static final int REGION_RESERVED = 36;
    /// The bytes of the headers of the file, with the one of its instrument, of a layer and of a sound
    private static final int FILE_HEADER_SIZE = 192;
    private static final int LAYER_HEADER_SIZE = 47;
    private static final int REGION_HEADER_SIZE = 96;

    /// The bits of the modes of a sound
    private static final int OF_16_BITS = 1;
    private static final int UNSIGNED_SAMPLES = 2;
    private static final int LOOPED = 4;
    private static final int LOOPED_BOTH_WAYS = 8;
    private static final int IN_REVERSE = 16;
    private static final int SUSTAINED = 32;
    private static final int WITH_ENVELOPE = 64;

    private static final int FRACTION_MASK = 0x0F;
    private static final double FRACTIONS = 16.0;
    private static final int CENTERED_BALANCE = 7;
    private static final int LAST_BALANCE = 15;
    private static final double SCALE_OF_ONE = 1024.0;

    /// The chip changes a volume, of 4096 steps, 44100 times in a second, or 8, 64 or 512 times fewer
    private static final double CHIP_RATE = 44100.0;
    private static final double DECIBELS_OF_DOUBLE = 6.0206;
    private static final double STEPS_OF_DOUBLE = 256.0;
    private static final double OFFSETS_OF_DOUBLE = 16.0;
    private static final int LAST_OFFSET = 255;
    private static final int SPEED_MASK = 0x3F;
    private static final int RANGE_SHIFT = 6;
    private static final int BITS_OF_RANGE = 3;

    /// The rates and the sweeps of Timidity, in a hertz and in a second
    private static final double OSCILLATION_UNITS = 38.0;
    private static final double LAST_DEPTH = 255.0;
    /// The semitones of the deepest vibrato, and the part of the loudness of the deepest tremolo
    private static final double WHOLE_VIBRATO = 4.0;
    private static final double WHOLE_TREMOLO = 0.25;

    /// The pitch of the A of 440 Hz, in thousandths of a hertz in the files
    private static final double REFERENCE_PITCH = 69.0;
    private static final double REFERENCE_FREQUENCY = 440000.0;
    private static final double KEYS_OF_OCTAVE = 12.0;

    private static final String INSTRUMENT_TYPE = "vsdk.toolkit.media.music.synthesis.SampledInstrument";
    private static final String REGIONS_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion[]";
    private static final String REGION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion";
    private static final String ENVELOPE_TYPE = "vsdk.toolkit.media.music.synthesis.SampledEnvelope";
    private static final String OSCILLATION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledOscillation";
    private static final String HEADER_TYPE = "gusPatchHeader";
    private static final String INSTRUMENT_HEADER_TYPE = "gusInstrumentHeader";
    private static final String LAYERS_TYPE = "gusLayer[]";
    private static final String LAYER_TYPE = "gusLayer";
    private static final String BYTES_TYPE = "uint8[]";
    private static final String FIELD_TYPE = "gusField";

    private GusPatchPersistence()
    {
    }

    /**
    The instrument of a patch. Throws IOException when it can not be read or it is not a patch.
    */
    /// OWN (return): new object; the caller holds it.
    public static SampledInstrument importPatch(PersistenceElement in, int length) throws IOException
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel patchLabelRef = in.startLabel(INSTRUMENT_TYPE, "patch");
        try {
            if ( length < FILE_HEADER_SIZE ) {
                throw new IOException("GusPatchPersistence: no header");
            }
            final long end = in.position() + length;
            importHeader(in);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel instrumentLabelRef = in.startLabel(INSTRUMENT_HEADER_TYPE, "instrument");
            final int instrumentNumber = in.readUInt16LE();
            final String name = in.readFixedSizeAsciiString(INSTRUMENT_NAME_SIZE);
            final long instrumentSize = in.readUInt32LE();
            final int layerCount = in.readUInt8();
            in.skip(INSTRUMENT_RESERVED);
            in.endLabel(instrumentLabelRef);

            final ArrayList<SampledRegion> regions = new ArrayList<SampledRegion>();
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel layersLabelRef = in.startLabel(LAYERS_TYPE, "layers");
            try {
                for ( int i = 0; i < layerCount; i++ ) {
                    /// BORROW: label of the persistence element; valid until `endLabel`, which
                    /// releases it.
                    PersistenceLabel layerLabelRef = in.startLabel(LAYER_TYPE, "layer");
                    try {
                        final int regionCount = importLayer(in, (int)(end - in.position()), regions);
                        layerLabelRef.setText(describeSounds(regionCount));
                    }
                    finally {
                        in.endLabel(layerLabelRef);
                    }
                }
            }
            finally {
                in.endLabel(layersLabelRef);
            }
            if ( regions.isEmpty() ) {
                throw new IOException("GusPatchPersistence: no sounds");
            }
            patchLabelRef.setText(name + (name.isEmpty() ? "" : ", ") + describeSounds(regions.size()));
            return new SampledInstrument(name, regions);
        }
        finally {
            in.endLabel(patchLabelRef);
        }
    }

    private static void importHeader(PersistenceElement in) throws IOException
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel headerLabelRef = in.startLabel(HEADER_TYPE, "header");
        try {
            final String signature = in.readFixedSizeAsciiString(SIGNATURE_SIZE);
            if ( !signature.startsWith("GF1PATCH1") ) {
                throw new IOException("GusPatchPersistence: not a patch");
            }
            final String identifier = in.readFixedSizeAsciiString(IDENTIFIER_SIZE);
            final String description = in.readFixedSizeAsciiString(DESCRIPTION_SIZE);
            final int instrumentCount = in.readUInt8();
            final int voiceCount = in.readUInt8();
            final int channelCount = in.readUInt8();
            final int waveCount = in.readUInt16LE();
            final int masterVolume = in.readUInt16LE();
            final long dataSize = in.readUInt32LE();
            in.skip(HEADER_RESERVED);
        }
        finally {
            in.endLabel(headerLabelRef);
        }
    }

    private static int importLayer(PersistenceElement in, int length, ArrayList<SampledRegion> regions)
        throws IOException
    {
        if ( length < LAYER_HEADER_SIZE ) {
            throw new IOException("GusPatchPersistence: a layer goes past the end");
        }
        final long end = in.position() + length;
        final int duplicated = in.readUInt8();
        final int layerNumber = in.readUInt8();
        final long layerSize = in.readUInt32LE();
        final int regionCount = in.readUInt8();
        in.skip(LAYER_RESERVED);

        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel regionsLabelRef = in.startLabel(REGIONS_TYPE, "regions");
        try {
            for ( int i = 0; i < regionCount; i++ ) {
                /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
                PersistenceLabel regionLabelRef = in.startLabel(REGION_TYPE, "region");
                try {
                    final SampledRegion region = importRegion(in, (int)(end - in.position()));
                    regionLabelRef.setText(describeRegion(region));
                    regions.add(region);
                }
                finally {
                    in.endLabel(regionLabelRef);
                }
            }
        }
        finally {
            in.endLabel(regionsLabelRef);
        }
        return regionCount;
    }

    private static SampledRegion importRegion(PersistenceElement in, int length) throws IOException
    {
        if ( length < REGION_HEADER_SIZE ) {
            throw new IOException("GusPatchPersistence: a sound goes past the end");
        }
        final String regionName = in.readFixedSizeAsciiString(REGION_NAME_SIZE);

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel fractionsLabelRef = in.startLabel(FIELD_TYPE, "loopFractions");
        final int loopFractions = in.readUInt8();
        fractionsLabelRef.setText(loopFractions + ": " + (loopFractions & FRACTION_MASK) + "/16 and " +
            (loopFractions >> 4) + "/16 of a frame");
        in.endLabel(fractionsLabelRef);

        final long dataSize = in.readUInt32LE();
        final long loopStart = in.readUInt32LE();
        final long loopEnd = in.readUInt32LE();
        final int sampleRate = in.readUInt16LE();

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel lowLabelRef = in.startLabel(FIELD_TYPE, "lowFrequency");
        final long lowFrequency = in.readUInt32LE();
        lowLabelRef.setText(describeFrequency(lowFrequency));
        in.endLabel(lowLabelRef);

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel highLabelRef = in.startLabel(FIELD_TYPE, "highFrequency");
        final long highFrequency = in.readUInt32LE();
        highLabelRef.setText(describeFrequency(highFrequency));
        in.endLabel(highLabelRef);

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel rootLabelRef = in.startLabel(FIELD_TYPE, "rootFrequency");
        final long rootFrequency = in.readUInt32LE();
        rootLabelRef.setText(describeFrequency(rootFrequency));
        in.endLabel(rootLabelRef);

        final int tuning = in.readUInt16LE();

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel balanceLabelRef = in.startLabel(FIELD_TYPE, "balance");
        final int balance = in.readUInt8();
        balanceLabelRef.setText(balance + ": " + SampledRegionText.describeBalance(balanceOf(balance)));
        in.endLabel(balanceLabelRef);

        final SampledEnvelope pointedEnvelope = importEnvelope(in);
        final SampledOscillation tremolo = importOscillation(in, "tremolo", WHOLE_TREMOLO);
        final SampledOscillation vibrato = importOscillation(in, "vibrato", WHOLE_VIBRATO);

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel modesLabelRef = in.startLabel(FIELD_TYPE, "modes");
        final int modes = in.readUInt8();
        modesLabelRef.setText(describeModes(modes));
        in.endLabel(modesLabelRef);

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel scaleKeyLabelRef = in.startLabel(FIELD_TYPE, "scaleKey");
        final int scaleKey = in.readUInt16LE();
        scaleKeyLabelRef.setText(scaleKey + ": " + GeneralMidi.getNoteName(scaleKey));
        in.endLabel(scaleKeyLabelRef);

        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel scaleLabelRef = in.startLabel(FIELD_TYPE, "scale");
        final int scale = in.readUInt16LE();
        scaleLabelRef.setText(scale + ": " + SampledRegionText.describeScale(scale / SCALE_OF_ONE));
        in.endLabel(scaleLabelRef);

        in.skip(REGION_RESERVED);
        if ( dataSize > length - REGION_HEADER_SIZE ) {
            throw new IOException("GusPatchPersistence: the samples go past the end");
        }
        if ( sampleRate == 0 || rootFrequency == 0 ) {
            throw new IOException("GusPatchPersistence: a sound without a rate or a pitch");
        }
        final SampledRegion region = new SampledRegion(importSamples(in, (int)dataSize, modes), sampleRate,
            pitchOf(rootFrequency));
        region.setPitches(pitchOf(lowFrequency), pitchOf(highFrequency));
        setLoop(region, loopStart, loopEnd, loopFractions, modes);
        region.setScale(scaleKey, scale / SCALE_OF_ONE);
        region.setBalance(balanceOf(balance));
        region.setEnvelope((modes & WITH_ENVELOPE) == 0 ? SampledEnvelope.flat() :
            pointedEnvelope.withHold((modes & SUSTAINED) != 0));
        region.setTremolo(tremolo);
        region.setVibrato(vibrato);
        return region;
    }

    private static String describeRegion(SampledRegion region)
    {
        return SampledRegionText.describePitch(region.getRootPitch()) + ", " + region.getSampleRate() + " Hz, " +
            SampledRegionText.describeTime((double)region.getSamples().length / region.getSampleRate());
    }

    private static String describeSounds(int count)
    {
        return count + (count == 1 ? " sound" : " sounds");
    }

    private static String describeFrequency(long frequency)
    {
        return frequency + (frequency == 0 ? "" : ": " + SampledRegionText.describeNumber(frequency / 1000.0, 1) +
            " Hz, " + SampledRegionText.describePitch(pitchOf(frequency)));
    }

    private static String describeModes(int modes)
    {
        return modes + ": " + ((modes & OF_16_BITS) != 0 ? "16 bits" : "8 bits") +
            ((modes & UNSIGNED_SAMPLES) != 0 ? " without a sign" : "") +
            ((modes & LOOPED) == 0 ? "" : (modes & LOOPED_BOTH_WAYS) != 0 ? ", loop of both ways" : ", loop") +
            ((modes & IN_REVERSE) != 0 ? ", in reverse" : "") +
            ((modes & WITH_ENVELOPE) == 0 ? "" : ", envelope") +
            ((modes & SUSTAINED) != 0 ? ", held by the key" : "");
    }

    private static double balanceOf(int balance)
    {
        return (double)(balance - CENTERED_BALANCE) /
            (balance < CENTERED_BALANCE ? CENTERED_BALANCE : LAST_BALANCE - CENTERED_BALANCE);
    }

    private static void setLoop(SampledRegion region, long loopStart, long loopEnd, int fractions, int modes)
    {
        if ( (modes & LOOPED) == 0 ) {
            return;
        }
        final int frameSize = (modes & OF_16_BITS) != 0 ? 2 : 1;
        final double start = loopStart / frameSize + (fractions & FRACTION_MASK) / FRACTIONS;
        final double end = loopEnd / frameSize + (fractions >> 4 & FRACTION_MASK) / FRACTIONS;
        final double frames = region.getSamples().length;
        final boolean turned = (modes & IN_REVERSE) != 0;
        region.setLoop(turned ? frames - end : start, turned ? frames - start : end,
            (modes & LOOPED_BOTH_WAYS) != 0);
    }

    /**
    The samples of a region, read at once, as the ones of 16 bits with a sign
    */
    private static short[] importSamples(PersistenceElement in, int size, int modes) throws IOException
    {
        final byte[] data = new byte[size];
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel samplesLabelRef = in.startLabel((modes & OF_16_BITS) != 0 ? "short[]" : "byte[]", "samples");
        try {
            in.readBytes(data, 0, size);
        }
        finally {
            in.endLabel(samplesLabelRef);
        }
        return samplesOf(data, modes);
    }

    private static short[] samplesOf(byte[] data, int modes)
    {
        final boolean wide = (modes & OF_16_BITS) != 0;
        final int sign = (modes & UNSIGNED_SAMPLES) != 0 ? 0x8000 : 0;
        final int frames = data.length / (wide ? 2 : 1);
        final short[] samples = new short[frames];
        for ( int i = 0; i < frames; i++ ) {
            final int frame = (modes & IN_REVERSE) != 0 ? frames - 1 - i : i;
            final int bits = wide ? data[2 * frame] & 0xFF | (data[2 * frame + 1] & 0xFF) << 8 :
                (data[frame] & 0xFF) << 8;
            samples[i] = (short)(bits ^ sign);
        }
        return samples;
    }

    /**
    The six points of an envelope: the speeds of the ways to them, and then their volumes. Whether the key holds it is
    in the modes, which come later.
    */
    private static SampledEnvelope importEnvelope(PersistenceElement in) throws IOException
    {
        final double[] levels = new double[SampledEnvelope.LEVELS];
        final double[] speeds = new double[SampledEnvelope.LEVELS];
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel envelopeLabelRef = in.startLabel(ENVELOPE_TYPE, "envelope");
        try {
            /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
            PersistenceLabel ratesLabelRef = in.startLabel(BYTES_TYPE, "rates");
            for ( int i = 0; i < SampledEnvelope.LEVELS; i++ ) {
                /// BORROW: label of the persistence element; valid until `endLabel`, which releases
                /// it.
                PersistenceLabel rateLabelRef = in.startLabel(FIELD_TYPE, "rate");
                final int rate = in.readUInt8();
                final double steps = (rate & SPEED_MASK) * CHIP_RATE / (1 << BITS_OF_RANGE * (rate >> RANGE_SHIFT));
                speeds[i] = steps / STEPS_OF_DOUBLE * DECIBELS_OF_DOUBLE;
                rateLabelRef.setText(rate + ": " + SampledRegionText.describeNumber(speeds[i], 1) + " dB in a second");
                in.endLabel(rateLabelRef);
            }
            in.endLabel(ratesLabelRef);

            /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
            PersistenceLabel offsetsLabelRef = in.startLabel(BYTES_TYPE, "offsets");
            for ( int i = 0; i < SampledEnvelope.LEVELS; i++ ) {
                /// BORROW: label of the persistence element; valid until `endLabel`, which releases
                /// it.
                PersistenceLabel offsetLabelRef = in.startLabel(FIELD_TYPE, "offset");
                final int offset = in.readUInt8();
                levels[i] = (LAST_OFFSET - offset) / OFFSETS_OF_DOUBLE * DECIBELS_OF_DOUBLE;
                offsetLabelRef.setText(offset + ": " + SampledRegionText.describeLoss(levels[i]));
                in.endLabel(offsetLabelRef);
            }
            in.endLabel(offsetsLabelRef);
        }
        finally {
            in.endLabel(envelopeLabelRef);
        }
        return new SampledEnvelope(levels, speeds, false);
    }

    /**
    @param wholeDepth the depth of its maximum
    */
    private static SampledOscillation importOscillation(PersistenceElement in, String name, double wholeDepth)
        throws IOException
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel oscillationLabelRef = in.startLabel(OSCILLATION_TYPE, name);
        try {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel sweepLabelRef = in.startLabel(FIELD_TYPE, "sweep");
            final int sweep = in.readUInt8();
            sweepLabelRef.setText(sweep + ": whole in " + SampledRegionText.describeTime(sweep / OSCILLATION_UNITS));
            in.endLabel(sweepLabelRef);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel rateLabelRef = in.startLabel(FIELD_TYPE, "rate");
            final int rate = in.readUInt8();
            rateLabelRef.setText(rate + ": " + SampledRegionText.describeNumber(rate / OSCILLATION_UNITS, 1) + " Hz");
            in.endLabel(rateLabelRef);

            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel depthLabelRef = in.startLabel(FIELD_TYPE, "depth");
            final int depth = in.readUInt8();
            depthLabelRef.setText(depth + ": " + Math.round(100.0 * depth / LAST_DEPTH) + " % of the deepest one");
            in.endLabel(depthLabelRef);

            final SampledOscillation oscillation = depth == 0 ? SampledOscillation.still() :
                new SampledOscillation(rate / OSCILLATION_UNITS, depth / LAST_DEPTH * wholeDepth,
                    sweep / OSCILLATION_UNITS);
            oscillationLabelRef.setText(SampledRegionText.describeOscillation(oscillation, name.equals("vibrato")));
            return oscillation;
        }
        finally {
            in.endLabel(oscillationLabelRef);
        }
    }

    private static double pitchOf(long frequency)
    {
        return frequency == 0 ? 0.0 : REFERENCE_PITCH +
            KEYS_OF_OCTAVE * (Math.log10(frequency / REFERENCE_FREQUENCY) / Math.log10(2.0));
    }

    /**
    Adds to a bank the instruments of some files of its map, without their extension, from a folder; the ones that it
    has are left alone. Throws IOException when one can not be read.
    */
    public static void importFiles(String folder, ArrayList<String> files, SampledInstrumentBank bank)
        throws IOException
    {
        for ( int i = 0; i < files.size(); i++ ) {
            if ( bank.hasFile(files.get(i)) ) {
                continue;
            }
            final File file = new File(folder, files.get(i) + EXTENSION);
            /// OWN: `in`: used only in this method; released at its end.
            try ( FilePersistenceElement in = new FilePersistenceElement(file, FilePersistenceElement.Mode.READ) ) {
                bank.addInstrument(files.get(i), importPatch(in, (int)in.length()));
            }
            catch ( IOException e ) {
                throw new IOException(e.getMessage() + ": " + file, e);
            }
        }
    }
}
