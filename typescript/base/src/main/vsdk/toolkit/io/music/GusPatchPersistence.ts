import type { SampledInstrumentBank } from "../../media/music/synthesis/SampledInstrumentBank.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { GeneralMidi } from "../../media/music/GeneralMidi.js";
import { IOException } from "../../../../java/io/IOException.js";
import type { PersistenceElement } from "../PersistenceElement.js";
import { SampledEnvelope } from "../../media/music/synthesis/SampledEnvelope.js";
import { SampledInstrument } from "../../media/music/synthesis/SampledInstrument.js";
import { SampledOscillation } from "../../media/music/synthesis/SampledOscillation.js";
import { SampledRegion } from "../../media/music/synthesis/SampledRegion.js";
import { SampledRegionText } from "../../media/music/synthesis/SampledRegionText.js";

/**
Port of `vsdk.toolkit.io.music.GusPatchPersistence`.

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
export class GusPatchPersistence {
    public static readonly EXTENSION = ".pat";

    private static readonly SIGNATURE_SIZE = 12;
    private static readonly IDENTIFIER_SIZE = 10;
    private static readonly DESCRIPTION_SIZE = 60;
    private static readonly INSTRUMENT_NAME_SIZE = 16;
    private static readonly REGION_NAME_SIZE = 7;
    private static readonly HEADER_RESERVED = 36;
    private static readonly INSTRUMENT_RESERVED = 40;
    private static readonly LAYER_RESERVED = 40;
    private static readonly REGION_RESERVED = 36;
    /// The bytes of the headers of the file, with the one of its instrument, of a layer and of a sound
    private static readonly FILE_HEADER_SIZE = 192;
    private static readonly LAYER_HEADER_SIZE = 47;
    private static readonly REGION_HEADER_SIZE = 96;

    /// The bits of the modes of a sound
    private static readonly OF_16_BITS = 1;
    private static readonly UNSIGNED_SAMPLES = 2;
    private static readonly LOOPED = 4;
    private static readonly LOOPED_BOTH_WAYS = 8;
    private static readonly IN_REVERSE = 16;
    private static readonly SUSTAINED = 32;
    private static readonly WITH_ENVELOPE = 64;

    private static readonly FRACTION_MASK = 0x0f;
    private static readonly FRACTIONS = 16.0;
    private static readonly CENTERED_BALANCE = 7;
    private static readonly LAST_BALANCE = 15;
    private static readonly SCALE_OF_ONE = 1024.0;

    /// The chip changes a volume, of 4096 steps, 44100 times in a second, or 8, 64 or 512 times fewer
    private static readonly CHIP_RATE = 44100.0;
    private static readonly DECIBELS_OF_DOUBLE = 6.0206;
    private static readonly STEPS_OF_DOUBLE = 256.0;
    private static readonly OFFSETS_OF_DOUBLE = 16.0;
    private static readonly LAST_OFFSET = 255;
    private static readonly SPEED_MASK = 0x3f;
    private static readonly RANGE_SHIFT = 6;
    private static readonly BITS_OF_RANGE = 3;

    /// The rates and the sweeps of Timidity, in a hertz and in a second
    private static readonly OSCILLATION_UNITS = 38.0;
    private static readonly LAST_DEPTH = 255.0;
    /// The semitones of the deepest vibrato, and the part of the loudness of the deepest tremolo
    private static readonly WHOLE_VIBRATO = 4.0;
    private static readonly WHOLE_TREMOLO = 0.25;

    /// The pitch of the A of 440 Hz, in thousandths of a hertz in the files
    private static readonly REFERENCE_PITCH = 69.0;
    private static readonly REFERENCE_FREQUENCY = 440000.0;
    private static readonly KEYS_OF_OCTAVE = 12.0;

    private static readonly INSTRUMENT_TYPE = "vsdk.toolkit.media.music.synthesis.SampledInstrument";
    private static readonly REGIONS_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion[]";
    private static readonly REGION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion";
    private static readonly ENVELOPE_TYPE = "vsdk.toolkit.media.music.synthesis.SampledEnvelope";
    private static readonly OSCILLATION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledOscillation";
    private static readonly HEADER_TYPE = "gusPatchHeader";
    private static readonly INSTRUMENT_HEADER_TYPE = "gusInstrumentHeader";
    private static readonly LAYERS_TYPE = "gusLayer[]";
    private static readonly LAYER_TYPE = "gusLayer";
    private static readonly BYTES_TYPE = "uint8[]";
    private static readonly FIELD_TYPE = "gusField";

    private constructor() {}

    /**
    The instrument of a patch. Throws IOException when it can not be read or it is not a patch.
    */
    /// OWN (return): new object; the caller owns it
    public static importPatch(input: PersistenceElement, length: number): SampledInstrument {
        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let patchLabelRef = input.startLabel(GusPatchPersistence.INSTRUMENT_TYPE, "patch");
        try {
            if (length < GusPatchPersistence.FILE_HEADER_SIZE) {
                throw new IOException("GusPatchPersistence: no header");
            }
            const end = input.position() + length;
            GusPatchPersistence.importHeader(input);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            let instrumentLabelRef = input.startLabel(GusPatchPersistence.INSTRUMENT_HEADER_TYPE, "instrument");
            const _instrumentNumber = input.readUInt16LE();
            const name = input.readFixedSizeAsciiString(GusPatchPersistence.INSTRUMENT_NAME_SIZE);
            const _instrumentSize = input.readUInt32LE();
            const layerCount = input.readUInt8();
            input.skip(GusPatchPersistence.INSTRUMENT_RESERVED);
            input.endLabel(instrumentLabelRef);

            const regions = new ArrayList<SampledRegion>();
            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            let layersLabelRef = input.startLabel(GusPatchPersistence.LAYERS_TYPE, "layers");
            try {
                for (let i = 0; i < layerCount; i++) {
                    /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
                    let layerLabelRef = input.startLabel(GusPatchPersistence.LAYER_TYPE, "layer");
                    try {
                        const regionCount = GusPatchPersistence.importLayer(input, end - input.position(), regions);
                        layerLabelRef.setText(GusPatchPersistence.describeSounds(regionCount));
                    } finally {
                        input.endLabel(layerLabelRef);
                    }
                }
            } finally {
                input.endLabel(layersLabelRef);
            }
            if (regions.isEmpty()) {
                throw new IOException("GusPatchPersistence: no sounds");
            }
            patchLabelRef.setText(
                name + (name === "" ? "" : ", ") + GusPatchPersistence.describeSounds(regions.size()),
            );
            return new SampledInstrument(name, regions);
        } finally {
            input.endLabel(patchLabelRef);
        }
    }

    private static importHeader(input: PersistenceElement): void {
        /// BORROW: label of the persistence element; valid until its `endLabel`
        let headerLabelRef = input.startLabel(GusPatchPersistence.HEADER_TYPE, "header");
        try {
            const signature = input.readFixedSizeAsciiString(GusPatchPersistence.SIGNATURE_SIZE);
            if (!signature.startsWith("GF1PATCH1")) {
                throw new IOException("GusPatchPersistence: not a patch");
            }
            const _identifier = input.readFixedSizeAsciiString(GusPatchPersistence.IDENTIFIER_SIZE);
            const _description = input.readFixedSizeAsciiString(GusPatchPersistence.DESCRIPTION_SIZE);
            const _instrumentCount = input.readUInt8();
            const _voiceCount = input.readUInt8();
            const _channelCount = input.readUInt8();
            const _waveCount = input.readUInt16LE();
            const _masterVolume = input.readUInt16LE();
            const _dataSize = input.readUInt32LE();
            input.skip(GusPatchPersistence.HEADER_RESERVED);
        } finally {
            input.endLabel(headerLabelRef);
        }
    }

    private static importLayer(input: PersistenceElement, length: number, regions: ArrayList<SampledRegion>): number {
        if (length < GusPatchPersistence.LAYER_HEADER_SIZE) {
            throw new IOException("GusPatchPersistence: a layer goes past the end");
        }
        const end = input.position() + length;
        const _duplicated = input.readUInt8();
        const _layerNumber = input.readUInt8();
        const _layerSize = input.readUInt32LE();
        const regionCount = input.readUInt8();
        input.skip(GusPatchPersistence.LAYER_RESERVED);

        /// BORROW: label of the persistence element; valid until its `endLabel`
        let regionsLabelRef = input.startLabel(GusPatchPersistence.REGIONS_TYPE, "regions");
        try {
            for (let i = 0; i < regionCount; i++) {
                /// BORROW: label of the persistence element; valid until its `endLabel`
                let regionLabelRef = input.startLabel(GusPatchPersistence.REGION_TYPE, "region");
                try {
                    const region = GusPatchPersistence.importRegion(input, end - input.position());
                    regionLabelRef.setText(GusPatchPersistence.describeRegion(region));
                    regions.add(region);
                } finally {
                    input.endLabel(regionLabelRef);
                }
            }
        } finally {
            input.endLabel(regionsLabelRef);
        }
        return regionCount;
    }

    private static importRegion(input: PersistenceElement, length: number): SampledRegion {
        if (length < GusPatchPersistence.REGION_HEADER_SIZE) {
            throw new IOException("GusPatchPersistence: a sound goes past the end");
        }
        const _regionName = input.readFixedSizeAsciiString(GusPatchPersistence.REGION_NAME_SIZE);

        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let fractionsLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "loopFractions");
        const loopFractions = input.readUInt8();
        fractionsLabelRef.setText(
            loopFractions +
                ": " +
                (loopFractions & GusPatchPersistence.FRACTION_MASK) +
                "/16 and " +
                (loopFractions >> 4) +
                "/16 of a frame",
        );
        input.endLabel(fractionsLabelRef);

        const dataSize = input.readUInt32LE();
        const loopStart = input.readUInt32LE();
        const loopEnd = input.readUInt32LE();
        const sampleRate = input.readUInt16LE();

        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let lowLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "lowFrequency");
        const lowFrequency = input.readUInt32LE();
        lowLabelRef.setText(GusPatchPersistence.describeFrequency(lowFrequency));
        input.endLabel(lowLabelRef);

        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let highLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "highFrequency");
        const highFrequency = input.readUInt32LE();
        highLabelRef.setText(GusPatchPersistence.describeFrequency(highFrequency));
        input.endLabel(highLabelRef);

        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let rootLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "rootFrequency");
        const rootFrequency = input.readUInt32LE();
        rootLabelRef.setText(GusPatchPersistence.describeFrequency(rootFrequency));
        input.endLabel(rootLabelRef);

        const _tuning = input.readUInt16LE();

        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let balanceLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "balance");
        const balance = input.readUInt8();
        balanceLabelRef.setText(
            balance + ": " + SampledRegionText.describeBalance(GusPatchPersistence.balanceOf(balance)),
        );
        input.endLabel(balanceLabelRef);

        const pointedEnvelope = GusPatchPersistence.importEnvelope(input);
        const tremolo = GusPatchPersistence.importOscillation(input, "tremolo", GusPatchPersistence.WHOLE_TREMOLO);
        const vibrato = GusPatchPersistence.importOscillation(input, "vibrato", GusPatchPersistence.WHOLE_VIBRATO);

        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let modesLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "modes");
        const modes = input.readUInt8();
        modesLabelRef.setText(GusPatchPersistence.describeModes(modes));
        input.endLabel(modesLabelRef);

        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let scaleKeyLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "scaleKey");
        const scaleKey = input.readUInt16LE();
        scaleKeyLabelRef.setText(scaleKey + ": " + GeneralMidi.getNoteName(scaleKey));
        input.endLabel(scaleKeyLabelRef);

        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let scaleLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "scale");
        const scale = input.readUInt16LE();
        scaleLabelRef.setText(scale + ": " + SampledRegionText.describeScale(scale / GusPatchPersistence.SCALE_OF_ONE));
        input.endLabel(scaleLabelRef);

        input.skip(GusPatchPersistence.REGION_RESERVED);
        if (dataSize > length - GusPatchPersistence.REGION_HEADER_SIZE) {
            throw new IOException("GusPatchPersistence: the samples go past the end");
        }
        if (sampleRate === 0 || rootFrequency === 0) {
            throw new IOException("GusPatchPersistence: a sound without a rate or a pitch");
        }
        const region = new SampledRegion(
            GusPatchPersistence.importSamples(input, Math.trunc(dataSize), modes),
            sampleRate,
            GusPatchPersistence.pitchOf(rootFrequency),
        );
        region.setPitches(GusPatchPersistence.pitchOf(lowFrequency), GusPatchPersistence.pitchOf(highFrequency));
        GusPatchPersistence.setLoop(region, loopStart, loopEnd, loopFractions, modes);
        region.setScale(scaleKey, scale / GusPatchPersistence.SCALE_OF_ONE);
        region.setBalance(GusPatchPersistence.balanceOf(balance));
        region.setEnvelope(
            (modes & GusPatchPersistence.WITH_ENVELOPE) === 0
                ? SampledEnvelope.flat()
                : pointedEnvelope.withHold((modes & GusPatchPersistence.SUSTAINED) !== 0),
        );
        region.setTremolo(tremolo);
        region.setVibrato(vibrato);
        return region;
    }

    private static describeRegion(region: SampledRegion): string {
        return (
            SampledRegionText.describePitch(region.getRootPitch()) +
            ", " +
            region.getSampleRate() +
            " Hz, " +
            SampledRegionText.describeTime(region.getSamples().length / region.getSampleRate())
        );
    }

    private static describeSounds(count: number): string {
        return count + (count === 1 ? " sound" : " sounds");
    }

    private static describeFrequency(frequency: number): string {
        return (
            frequency +
            (frequency === 0
                ? ""
                : ": " +
                  SampledRegionText.describeNumber(frequency / 1000.0, 1) +
                  " Hz, " +
                  SampledRegionText.describePitch(GusPatchPersistence.pitchOf(frequency)))
        );
    }

    private static describeModes(modes: number): string {
        return (
            modes +
            ": " +
            ((modes & GusPatchPersistence.OF_16_BITS) !== 0 ? "16 bits" : "8 bits") +
            ((modes & GusPatchPersistence.UNSIGNED_SAMPLES) !== 0 ? " without a sign" : "") +
            ((modes & GusPatchPersistence.LOOPED) === 0
                ? ""
                : (modes & GusPatchPersistence.LOOPED_BOTH_WAYS) !== 0
                  ? ", loop of both ways"
                  : ", loop") +
            ((modes & GusPatchPersistence.IN_REVERSE) !== 0 ? ", in reverse" : "") +
            ((modes & GusPatchPersistence.WITH_ENVELOPE) === 0 ? "" : ", envelope") +
            ((modes & GusPatchPersistence.SUSTAINED) !== 0 ? ", held by the key" : "")
        );
    }

    private static balanceOf(balance: number): number {
        return (
            (balance - GusPatchPersistence.CENTERED_BALANCE) /
            (balance < GusPatchPersistence.CENTERED_BALANCE
                ? GusPatchPersistence.CENTERED_BALANCE
                : GusPatchPersistence.LAST_BALANCE - GusPatchPersistence.CENTERED_BALANCE)
        );
    }

    private static setLoop(
        region: SampledRegion,
        loopStart: number,
        loopEnd: number,
        fractions: number,
        modes: number,
    ): void {
        if ((modes & GusPatchPersistence.LOOPED) === 0) {
            return;
        }
        const frameSize = (modes & GusPatchPersistence.OF_16_BITS) !== 0 ? 2 : 1;
        const start =
            Math.trunc(loopStart / frameSize) +
            (fractions & GusPatchPersistence.FRACTION_MASK) / GusPatchPersistence.FRACTIONS;
        const end =
            Math.trunc(loopEnd / frameSize) +
            ((fractions >> 4) & GusPatchPersistence.FRACTION_MASK) / GusPatchPersistence.FRACTIONS;
        const frames = region.getSamples().length;
        const turned = (modes & GusPatchPersistence.IN_REVERSE) !== 0;
        region.setLoop(
            turned ? frames - end : start,
            turned ? frames - start : end,
            (modes & GusPatchPersistence.LOOPED_BOTH_WAYS) !== 0,
        );
    }

    /**
    The samples of a region, read at once, as the ones of 16 bits with a sign
    */
    private static importSamples(input: PersistenceElement, size: number, modes: number): Int16Array {
        const data = new Uint8Array(size);
        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        let samplesLabelRef = input.startLabel(
            (modes & GusPatchPersistence.OF_16_BITS) !== 0 ? "short[]" : "byte[]",
            "samples",
        );
        try {
            input.readBytes(data, 0, size);
        } finally {
            input.endLabel(samplesLabelRef);
        }
        return GusPatchPersistence.samplesOf(data, modes);
    }

    private static samplesOf(data: Uint8Array, modes: number): Int16Array {
        const wide = (modes & GusPatchPersistence.OF_16_BITS) !== 0;
        const sign = (modes & GusPatchPersistence.UNSIGNED_SAMPLES) !== 0 ? 0x8000 : 0;
        const frames = Math.trunc(data.length / (wide ? 2 : 1));
        const samples = new Int16Array(frames);
        for (let i = 0; i < frames; i++) {
            const frame = (modes & GusPatchPersistence.IN_REVERSE) !== 0 ? frames - 1 - i : i;
            const bits = wide
                ? (data[2 * frame]! & 0xff) | ((data[2 * frame + 1]! & 0xff) << 8)
                : (data[frame]! & 0xff) << 8;
            samples[i] = bits ^ sign;
        }
        return samples;
    }

    /**
    The six points of an envelope: the speeds of the ways to them, and then their volumes. Whether the key holds it is
    in the modes, which come later.
    */
    private static importEnvelope(input: PersistenceElement): SampledEnvelope {
        const levels = new Array<number>(SampledEnvelope.LEVELS).fill(0);
        const speeds = new Array<number>(SampledEnvelope.LEVELS).fill(0);
        /// BORROW: label of the persistence element; valid until its `endLabel`
        let envelopeLabelRef = input.startLabel(GusPatchPersistence.ENVELOPE_TYPE, "envelope");
        try {
            /// BORROW: label of the persistence element; valid until its `endLabel`
            let ratesLabelRef = input.startLabel(GusPatchPersistence.BYTES_TYPE, "rates");
            for (let i = 0; i < SampledEnvelope.LEVELS; i++) {
                /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
                let rateLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "rate");
                const rate = input.readUInt8();
                const steps =
                    ((rate & GusPatchPersistence.SPEED_MASK) * GusPatchPersistence.CHIP_RATE) /
                    (1 << (GusPatchPersistence.BITS_OF_RANGE * (rate >> GusPatchPersistence.RANGE_SHIFT)));
                speeds[i] = (steps / GusPatchPersistence.STEPS_OF_DOUBLE) * GusPatchPersistence.DECIBELS_OF_DOUBLE;
                rateLabelRef.setText(rate + ": " + SampledRegionText.describeNumber(speeds[i]!, 1) + " dB in a second");
                input.endLabel(rateLabelRef);
            }
            input.endLabel(ratesLabelRef);

            /// BORROW: label of the persistence element; valid until its `endLabel`
            let offsetsLabelRef = input.startLabel(GusPatchPersistence.BYTES_TYPE, "offsets");
            for (let i = 0; i < SampledEnvelope.LEVELS; i++) {
                /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
                let offsetLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "offset");
                const offset = input.readUInt8();
                levels[i] =
                    ((GusPatchPersistence.LAST_OFFSET - offset) / GusPatchPersistence.OFFSETS_OF_DOUBLE) *
                    GusPatchPersistence.DECIBELS_OF_DOUBLE;
                offsetLabelRef.setText(offset + ": " + SampledRegionText.describeLoss(levels[i]!));
                input.endLabel(offsetLabelRef);
            }
            input.endLabel(offsetsLabelRef);
        } finally {
            input.endLabel(envelopeLabelRef);
        }
        return new SampledEnvelope(levels, speeds, false);
    }

    /**
    @param wholeDepth the depth of its maximum
    */
    private static importOscillation(input: PersistenceElement, name: string, wholeDepth: number): SampledOscillation {
        /// BORROW: label of the persistence element; valid until its `endLabel`
        let oscillationLabelRef = input.startLabel(GusPatchPersistence.OSCILLATION_TYPE, name);
        try {
            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            let sweepLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "sweep");
            const sweep = input.readUInt8();
            sweepLabelRef.setText(
                sweep + ": whole in " + SampledRegionText.describeTime(sweep / GusPatchPersistence.OSCILLATION_UNITS),
            );
            input.endLabel(sweepLabelRef);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            let rateLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "rate");
            const rate = input.readUInt8();
            rateLabelRef.setText(
                rate + ": " + SampledRegionText.describeNumber(rate / GusPatchPersistence.OSCILLATION_UNITS, 1) + " Hz",
            );
            input.endLabel(rateLabelRef);

            /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
            let depthLabelRef = input.startLabel(GusPatchPersistence.FIELD_TYPE, "depth");
            const depth = input.readUInt8();
            depthLabelRef.setText(
                depth + ": " + Math.round((100.0 * depth) / GusPatchPersistence.LAST_DEPTH) + " % of the deepest one",
            );
            input.endLabel(depthLabelRef);

            const oscillation =
                depth === 0
                    ? SampledOscillation.still()
                    : new SampledOscillation(
                          rate / GusPatchPersistence.OSCILLATION_UNITS,
                          (depth / GusPatchPersistence.LAST_DEPTH) * wholeDepth,
                          sweep / GusPatchPersistence.OSCILLATION_UNITS,
                      );
            oscillationLabelRef.setText(SampledRegionText.describeOscillation(oscillation, name === "vibrato"));
            return oscillation;
        } finally {
            input.endLabel(oscillationLabelRef);
        }
    }

    private static pitchOf(frequency: number): number {
        return frequency === 0
            ? 0.0
            : GusPatchPersistence.REFERENCE_PITCH +
                  GusPatchPersistence.KEYS_OF_OCTAVE *
                      (Math.log10(frequency / GusPatchPersistence.REFERENCE_FREQUENCY) / Math.log10(2.0));
    }

    /**
    Adds to a bank the instruments of some files of its map, without their extension; the ones that it has are left
    alone. The promise is rejected with IOException when one can not be read.

    TypeScript port note: the files are not in a folder of the computer: each one is asked for by its name, with its
    extension, and its data arrive then, such as a stream of a server.
    @param open gives the element of a file, whole, or null when there is none
    */
    public static async importFiles(
        open: (fileName: string) => Promise<PersistenceElement | null>,
        files: ArrayList<string>,
        bank: SampledInstrumentBank,
    ): Promise<void> {
        const missing: string[] = [];
        for (let i = 0; i < files.size(); i++) {
            if (!bank.hasFile(files.get(i))) {
                missing.push(files.get(i));
            }
        }
        const elements = await Promise.all(missing.map((file) => open(file + GusPatchPersistence.EXTENSION)));
        for (let i = 0; i < missing.length; i++) {
            const input = elements[i]!;
            if (input === null) {
                throw new IOException(
                    "GusPatchPersistence: can not open " + missing[i]! + GusPatchPersistence.EXTENSION,
                );
            }
            bank.addInstrument(missing[i]!, GusPatchPersistence.importPatch(input, input.length()));
        }
    }
}
