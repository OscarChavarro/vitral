import { OplOperator } from "./OplOperator.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.OplChip`.

A chip of the OPL family made by software, the one of the Adlib and Sound Blaster cards: the program writes its
registers, and it gives its samples at its own rate. It is a YMF262 (OPL3), with 18 channels, 8 waves and two sides, or,
while the bit NEW of the register 0x105 is 0, a YM3812 (OPL2), with the first 9 channels, 4 waves and one side.

It computes with the integers of the chip: the logarithms of the waves, the phases, the steps of the envelopes, and the
clocks of the tremolo and the vibrato. It leaves out what the music of the games that use instruments of two operators
does not need: the channels of four operators of the OPL3, the five sounds of percussion of the register 0xBD, the
timers, and the speech mode.

The registers of the second half of the channels are the ones of the first half plus 0x100.
*/
export class OplChip {
    /// The samples of a second: the clock of 14.31818 MHz of the cards divided by 288
    public static readonly SAMPLE_RATE = 49716;
    public static readonly CHANNELS = 18;
    /// The channels of each half of the registers
    public static readonly CHANNELS_OF_HALF = 9;
    public static readonly SECOND_HALF = 0x100;
    /// The first register of the operators: flags, levels, rates and waves
    public static readonly FLAGS = 0x20;
    public static readonly LEVELS = 0x40;
    public static readonly ATTACK_AND_DECAY = 0x60;
    public static readonly SUSTAIN_AND_RELEASE = 0x80;
    public static readonly WAVEFORM = 0xe0;
    /// The first register of the channels: the low bits of the frequency, then the key, the octave and the high bits,
    /// and the feedback, the connection and the sides
    public static readonly FREQUENCY = 0xa0;
    public static readonly KEY_AND_BLOCK = 0xb0;
    public static readonly CONNECTION = 0xc0;
    /// The registers of the whole chip
    public static readonly TEST = 0x01;
    public static readonly KEYBOARD_SPLIT = 0x08;
    public static readonly DEPTHS = 0xbd;
    public static readonly NEW_MODE = 0x105;
    // Their bits
    public static readonly CHOOSES_WAVEFORMS = 0x20;
    public static readonly SPLITS_BY_SECOND_BIT = 0x40;
    public static readonly DEEP_TREMOLO = 0x80;
    public static readonly DEEP_VIBRATO = 0x40;
    public static readonly PRESSED = 0x20;
    public static readonly LEFT = 0x10;
    public static readonly RIGHT = 0x20;

    /// The samples of each step of the tremolo and of the vibrato, and the steps of the tremolo
    private static readonly TREMOLO_STEP = 64;
    private static readonly TREMOLO_STEPS = 210;
    private static readonly VIBRATO_STEP = 1024;
    /// The samples after which the clocks of the tremolo, of the vibrato and of the slowest rate start again together
    private static readonly CLOCK_PERIOD = 1720320;
    /// The operators in each group of registers: three modulators and their carriers
    private static readonly OPERATORS_OF_GROUP = 6;
    private static readonly REGISTERS_OF_GROUP = 8;
    /// The attenuation of 6 dB for each octave at the highest block, for the 4 high bits of the frequency
    private static readonly PITCH_LOSSES = [0, 32, 40, 45, 48, 51, 53, 55, 56, 58, 59, 60, 61, 62, 63, 64];

    private readonly modulators: OplOperator[];
    private readonly carriers: OplOperator[];
    private readonly frequencies: number[];
    private readonly blocks: number[];
    private readonly feedbacks: number[];
    private readonly added: boolean[];
    private readonly atLeft: boolean[];
    private readonly atRight: boolean[];
    /// The waves as they were written, because the mode changes which ones there are
    private readonly waveforms: number[];
    private opl3 = false;
    private choosesWaveforms = false;
    private splitsBySecondBit = false;
    private deepTremolo = false;
    private deepVibrato = false;
    private clock = 0;
    private left = 0;
    private right = 0;

    public constructor() {
        this.modulators = []!;
        this.carriers = []!;
        for (let i = 0; i < OplChip.CHANNELS; i++) {
            this.modulators[i] = new OplOperator();
            this.carriers[i] = new OplOperator();
        }
        this.frequencies = new Array<number>(OplChip.CHANNELS).fill(0);
        this.blocks = new Array<number>(OplChip.CHANNELS).fill(0);
        this.feedbacks = new Array<number>(OplChip.CHANNELS).fill(0);
        this.added = new Array<boolean>(OplChip.CHANNELS).fill(false);
        this.atLeft = new Array<boolean>(OplChip.CHANNELS).fill(false);
        this.atRight = new Array<boolean>(OplChip.CHANNELS).fill(false);
        this.waveforms = new Array<number>(2 * OplChip.CHANNELS).fill(0);
        this.reset();
    }

    /**
    Silence, with every register at 0
    */
    public reset(): void {
        for (let i = 0; i < OplChip.CHANNELS; i++) {
            this.modulators[i]!.reset();
            this.carriers[i]!.reset();
            this.frequencies[i] = 0;
            this.blocks[i] = 0;
            this.feedbacks[i] = 0;
            this.added[i] = false;
            this.atLeft[i] = false;
            this.atRight[i] = false;
            this.waveforms[2 * i] = 0;
            this.waveforms[2 * i + 1] = 0;
        }
        this.opl3 = false;
        this.choosesWaveforms = false;
        this.splitsBySecondBit = false;
        this.deepTremolo = false;
        this.deepVibrato = false;
        this.clock = 0;
        this.left = 0;
        this.right = 0;
    }

    /**
    The register of an operator of a channel
    @param first OplChip.FLAGS, OplChip.LEVELS, OplChip.ATTACK_AND_DECAY, OplChip.SUSTAIN_AND_RELEASE or OplChip.WAVEFORM
    */
    public static operatorRegisterOf(first: number, channel: number, carrier: boolean): number {
        const place = channel % OplChip.CHANNELS_OF_HALF;
        return (
            OplChip.channelRegisterOf(first, channel) -
            place +
            Math.trunc(place / 3) * OplChip.REGISTERS_OF_GROUP +
            (place % 3) +
            (carrier ? OplChip.OPERATORS_OF_GROUP / 2 : 0)
        );
    }

    /**
    The register of a channel
    @param first OplChip.FREQUENCY, OplChip.KEY_AND_BLOCK or OplChip.CONNECTION
    */
    public static channelRegisterOf(first: number, channel: number): number {
        return (
            (channel < OplChip.CHANNELS_OF_HALF ? 0 : OplChip.SECOND_HALF) +
            first +
            (channel % OplChip.CHANNELS_OF_HALF)
        );
    }

    /**
    Writes one of its registers; the ones of what it leaves out do nothing
    @param register from 0 to 0x1FF
    */
    public write(register: number, value: number): void {
        const half = register & OplChip.SECOND_HALF;
        const low = register & 0xff;
        if (register === OplChip.NEW_MODE) {
            this.opl3 = (value & 1) !== 0;
            this.chooseWaveforms();
        } else if (low === OplChip.DEPTHS && half === 0) {
            this.deepTremolo = (value & OplChip.DEEP_TREMOLO) !== 0;
            this.deepVibrato = (value & OplChip.DEEP_VIBRATO) !== 0;
        } else if (low >= OplChip.FREQUENCY && low < OplChip.WAVEFORM) {
            const place = low & 0x0f;
            if (place < OplChip.CHANNELS_OF_HALF) {
                this.writeChannel(low & 0xf0, place + (half === 0 ? 0 : OplChip.CHANNELS_OF_HALF), value);
            }
        } else if (low >= OplChip.FLAGS) {
            this.writeOperator(low & 0xe0, low & 0x1f, half === 0 ? 0 : OplChip.CHANNELS_OF_HALF, value);
        } else if (register === OplChip.TEST) {
            this.choosesWaveforms = (value & OplChip.CHOOSES_WAVEFORMS) !== 0;
            this.chooseWaveforms();
        } else if (register === OplChip.KEYBOARD_SPLIT) {
            this.splitsBySecondBit = (value & OplChip.SPLITS_BY_SECOND_BIT) !== 0;
            for (let i = 0; i < OplChip.CHANNELS; i++) {
                this.changePitch(i);
            }
        }
    }

    private writeChannel(first: number, channel: number, value: number): void {
        switch (first) {
            case OplChip.FREQUENCY:
                this.frequencies[channel] = (this.frequencies[channel]! & 0x300) | (value & 0xff);
                this.changePitch(channel);
                break;
            case OplChip.KEY_AND_BLOCK:
                this.frequencies[channel] = (this.frequencies[channel]! & 0xff) | ((value & 3) << 8);
                this.blocks[channel] = (value >> 2) & 7;
                this.changePitch(channel);
                if ((value & OplChip.PRESSED) !== 0) {
                    this.modulators[channel]!.press();
                    this.carriers[channel]!.press();
                } else {
                    this.modulators[channel]!.release();
                    this.carriers[channel]!.release();
                }
                break;
            case OplChip.CONNECTION:
                this.added[channel] = (value & 1) !== 0;
                this.feedbacks[channel] = (value >> 1) & 7;
                this.atLeft[channel] = (value & OplChip.LEFT) !== 0;
                this.atRight[channel] = (value & OplChip.RIGHT) !== 0;
                break;
            default:
                break;
        }
    }

    private writeOperator(first: number, place: number, firstChannel: number, value: number): void {
        const group = Math.trunc(place / OplChip.REGISTERS_OF_GROUP);
        const inGroup = place % OplChip.REGISTERS_OF_GROUP;
        if (group > 2 || inGroup >= OplChip.OPERATORS_OF_GROUP) {
            return;
        }
        const channel = firstChannel + 3 * group + (inGroup % 3);
        const carrier = inGroup >= 3;
        const operator = carrier ? this.carriers[channel]! : this.modulators[channel]!;
        switch (first) {
            case OplChip.FLAGS:
                operator.writeFlags(value);
                break;
            case OplChip.LEVELS:
                operator.writeLevels(value);
                break;
            case OplChip.ATTACK_AND_DECAY:
                operator.writeAttackAndDecay(value);
                break;
            case OplChip.SUSTAIN_AND_RELEASE:
                operator.writeSustainAndRelease(value);
                break;
            default:
                this.waveforms[2 * channel + (carrier ? 1 : 0)] = value & 7;
                this.chooseWaveforms();
                break;
        }
    }

    /**
    The OPL2 has the first 4 waves, when its register OplChip.TEST lets the program choose them
    */
    private chooseWaveforms(): void {
        let mask = 7;
        if (!this.opl3) {
            mask = this.choosesWaveforms ? 3 : 0;
        }
        for (let i = 0; i < OplChip.CHANNELS; i++) {
            this.modulators[i]!.writeWaveform(this.waveforms[2 * i]! & mask);
            this.carriers[i]!.writeWaveform(this.waveforms[2 * i + 1]! & mask);
        }
    }

    private changePitch(channel: number): void {
        const frequency = this.frequencies[channel]!;
        const block = this.blocks[channel]!;
        const rateOffset = 2 * block + ((frequency >> (this.splitsBySecondBit ? 8 : 9)) & 1);
        const loss = Math.max(0, 4 * OplChip.PITCH_LOSSES[frequency >> 6]! - 32 * (8 - block));
        this.modulators[channel]!.setPitch(frequency, block, rateOffset, loss);
        this.carriers[channel]!.setPitch(frequency, block, rateOffset, loss);
    }

    /**
    Makes the next sample of both sides, the ones of `getLeft` and `getRight`
    */
    public advance(): void {
        const tremoloStep = Math.trunc(this.clock / OplChip.TREMOLO_STEP) % OplChip.TREMOLO_STEPS;
        const tremolo = Math.min(tremoloStep, OplChip.TREMOLO_STEPS - tremoloStep) >> (this.deepTremolo ? 2 : 4);
        const vibratoStep = (this.clock / OplChip.VIBRATO_STEP) & 7;
        const channels = this.opl3 ? OplChip.CHANNELS : OplChip.CHANNELS_OF_HALF;
        this.left = 0;
        this.right = 0;
        for (let i = 0; i < channels; i++) {
            const modulator = this.modulators[i]!;
            const carrier = this.carriers[i]!;
            modulator.advance(
                modulator.getFeedback(this.feedbacks[i]!),
                this.clock,
                tremolo,
                vibratoStep,
                this.deepVibrato,
            );
            carrier.advance(
                this.added[i]! ? 0 : modulator.getSample(),
                this.clock,
                tremolo,
                vibratoStep,
                this.deepVibrato,
            );
            const sample = carrier.getSample() + (this.added[i]! ? modulator.getSample() : 0);
            this.left += this.atLeft[i]! || !this.opl3 ? sample : 0;
            this.right += this.atRight[i]! || !this.opl3 ? sample : 0;
        }
        this.clock = (this.clock + 1) % OplChip.CLOCK_PERIOD;
    }

    /**
    Whether it is a YMF262, as the bit NEW says, and not a YM3812
    */
    public isOpl3(): boolean {
        return this.opl3;
    }

    /**
    Whether both operators of a channel ended their notes: as in the chip, its
    samples are then 0 and -1
    */
    public isSilent(channel: number): boolean {
        return this.modulators[channel]!.isOff() && this.carriers[channel]!.isOff();
    }

    /**
    The sample at the left, the sum of its channels: a channel alone goes from -8170 to 8168, and all of them may be out
    of 16 bits
    */
    public getLeft(): number {
        return this.left;
    }

    public getRight(): number {
        return this.right;
    }
}
