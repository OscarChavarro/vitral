import { FmEnvelopeStage } from "./FmEnvelopeStage.js";
import { OplWaveTable } from "./OplWaveTable.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.OplOperator`.

One of the operators of an `OplChip`: its registers, the phase of its wave and its envelope, which advance one sample at
a time with the numbers of the chip.

The envelope is an attenuation of 9 bits, in steps of 0.1875 dB. A rate has 6 bits: the 4 ones of the register and the 2
low ones that only the pitch gives. Each 4 rates go twice as fast.
*/
export class OplOperator {
    /// The attenuation of the silence
    private static readonly SILENCE = 511;
    /// From here an envelope that falls ends
    private static readonly NEARLY_SILENCE = 504;
    private static readonly LAST_RATE = 63;
    /// The rates (without their 2 low bits) that go with every sample, and the one whose attack takes no time
    private static readonly FIRST_FAST_RATE = 12;
    private static readonly INSTANT_RATE = 15;
    /// The bits of the phase under its step
    private static readonly PHASE_FRACTION = 9;
    private static readonly PHASE_MASK = (OplWaveTable.PERIOD << OplOperator.PHASE_FRACTION) - 1;
    /// Twice the times of the frequency for each value of their bits
    private static readonly FACTORS = [1, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 20, 24, 24, 30, 30];
    /// Which ones of 8 ticks move the envelope, for the 2 low bits of a slow rate
    private static readonly TICKS_THAT_MOVE = [0xaa, 0xba, 0xee, 0xfe];
    /// Which ones of 4 ticks move it twice, for the 2 low bits of a fast rate
    private static readonly TICKS_THAT_DOUBLE = [0x0, 0x1, 0x5, 0x7];

    // The registers
    private trembles = false;
    private vibrates = false;
    private held = false;
    private scaledByPitch = false;
    private factor = 0;
    private levelScaling = 0;
    private level = 0;
    private attackRate = 0;
    private decayRate = 0;
    private sustainLevel = 0;
    private releaseRate = 0;
    private waveform = 0;
    // What the pitch of its channel gives
    private frequency = 0;
    private block = 0;
    private rateOffset = 0;
    private pitchLoss = 0;

    private stage: FmEnvelopeStage = FmEnvelopeStage.OFF;
    private attenuation = 0;
    private pressed = false;
    /// The key was pressed again, and the next sample starts the note
    private starting = false;
    private phase = 0;
    private sample = 0;
    private sampleBefore = 0;

    public constructor() {
        this.reset();
    }

    public reset(): void {
        this.writeFlags(0);
        this.writeLevels(0);
        this.writeAttackAndDecay(0);
        this.writeSustainAndRelease(0);
        this.waveform = 0;
        this.setPitch(0, 0, 0, 0);
        this.stage = FmEnvelopeStage.OFF;
        this.attenuation = OplOperator.SILENCE;
        this.pressed = false;
        this.starting = false;
        this.phase = 0;
        this.sample = 0;
        this.sampleBefore = 0;
    }

    public writeFlags(value: number): void {
        this.trembles = (value & 0x80) !== 0;
        this.vibrates = (value & 0x40) !== 0;
        this.held = (value & 0x20) !== 0;
        this.scaledByPitch = (value & 0x10) !== 0;
        this.factor = OplOperator.FACTORS[value & 0x0f]!;
    }

    public writeLevels(value: number): void {
        this.levelScaling = (value >> 6) & 0x03;
        this.level = value & 0x3f;
    }

    public writeAttackAndDecay(value: number): void {
        this.attackRate = (value >> 4) & 0x0f;
        this.decayRate = value & 0x0f;
    }

    public writeSustainAndRelease(value: number): void {
        const steps = (value >> 4) & 0x0f;
        this.sustainLevel = steps === 0x0f ? 0x1f : steps;
        this.releaseRate = value & 0x0f;
    }

    public writeWaveform(value: number): void {
        this.waveform = value;
    }

    /**
    @param inFrequency the 10 bits of the channel
    @param inBlock its octave
    @param inRateOffset what it adds to the rates scaled by the pitch, of 63
    @param inPitchLoss the attenuation of 6 dB for each octave
    */
    public setPitch(inFrequency: number, inBlock: number, inRateOffset: number, inPitchLoss: number): void {
        this.frequency = inFrequency;
        this.block = inBlock;
        this.rateOffset = inRateOffset;
        this.pitchLoss = inPitchLoss;
    }

    /**
    The chip sees the keys when it makes a sample, so a program has to wait for one between a release and the next
    press; here it does not
    */
    public press(): void {
        this.starting = this.starting || !this.pressed;
        this.pressed = true;
    }

    public release(): void {
        this.pressed = false;
        this.starting = false;
    }

    public isOff(): boolean {
        return this.stage === FmEnvelopeStage.OFF && !this.starting;
    }

    public getSample(): number {
        return this.sample;
    }

    /**
    What the last two samples move the phase of the next one, in steps
    */
    public getFeedback(strength: number): number {
        return strength === 0 ? 0 : (this.sample + this.sampleBefore) >> (9 - strength);
    }

    /**
    Makes the next sample
    @param modulation what is added to the phase, in steps
    @param clock the samples of the chip before this one
    @param tremolo the attenuation of the tremolo now
    @param vibratoStep the moment of the vibrato, from 0 to 7
    @param deepVibrato 14 cents instead of 7
    */
    public advance(
        modulation: number,
        clock: number,
        tremolo: number,
        vibratoStep: number,
        deepVibrato: boolean,
    ): void {
        this.sampleBefore = this.sample;
        const loss = Math.min(
            OplOperator.SILENCE,
            this.attenuation + (this.level << 2) + this.scalingLoss() + (this.trembles ? tremolo : 0),
        );
        this.sample = OplWaveTable.sampleOf(
            this.waveform,
            (this.phase >> OplOperator.PHASE_FRACTION) + modulation,
            loss,
        );
        if (this.starting) {
            this.phase = 0;
        }
        this.advanceEnvelope(clock);
        this.phase = (this.phase + this.phaseStep(vibratoStep, deepVibrato)) & OplOperator.PHASE_MASK;
    }

    private scalingLoss(): number {
        switch (this.levelScaling) {
            case 1:
                return this.pitchLoss >> 1;
            case 2:
                return this.pitchLoss >> 2;
            case 3:
                return this.pitchLoss;
            default:
                return 0;
        }
    }

    private phaseStep(vibratoStep: number, deepVibrato: boolean): number {
        let moved = this.frequency;
        if (this.vibrates) {
            // A wave of 8 steps: 0, 1/2, 1, 1/2, 0, -1/2, -1, -1/2 of the 3 high bits of the frequency
            let range = (vibratoStep & 3) === 0 ? 0 : (this.frequency >> 7) >> (vibratoStep & 1);
            range = deepVibrato ? range : range >> 1;
            moved += vibratoStep < 4 ? range : -range;
        }
        return (((moved << this.block) >> 1) * this.factor) >> 1;
    }

    //= The envelope ===========================================================

    private advanceEnvelope(clock: number): void {
        if (this.starting) {
            // It starts from where the note before left it
            this.attenuation = this.rateOf(this.attackRate) >> 2 === OplOperator.INSTANT_RATE ? 0 : this.attenuation;
            this.stage = FmEnvelopeStage.ATTACK;
            this.starting = false;
            return;
        }
        switch (this.stage) {
            case FmEnvelopeStage.ATTACK:
                if (this.attenuation === 0) {
                    this.stage = FmEnvelopeStage.DECAY;
                } else if (this.pressed && this.rateOf(this.attackRate) >> 2 !== OplOperator.INSTANT_RATE) {
                    // It approaches the maximum by a part of what is left
                    this.attenuation += (~this.attenuation * this.stepOf(this.attackRate, clock)) >> 3;
                }
                break;
            case FmEnvelopeStage.DECAY:
                if (this.attenuation >> 4 === this.sustainLevel) {
                    this.stage = FmEnvelopeStage.SUSTAIN;
                } else {
                    this.fall(this.decayRate, clock);
                }
                break;
            case FmEnvelopeStage.SUSTAIN:
                if (!this.held) {
                    this.fall(this.releaseRate, clock);
                }
                break;
            case FmEnvelopeStage.RELEASE:
                this.fall(this.releaseRate, clock);
                break;
            default:
                break;
        }
        if (!this.pressed && this.stage !== FmEnvelopeStage.OFF) {
            this.stage = FmEnvelopeStage.RELEASE;
        }
    }

    private fall(rate: number, clock: number): void {
        if (this.attenuation < OplOperator.NEARLY_SILENCE) {
            this.attenuation += this.stepOf(rate, clock);
            return;
        }
        this.attenuation = OplOperator.SILENCE;
        if (this.stage === FmEnvelopeStage.RELEASE) {
            this.stage = FmEnvelopeStage.OFF;
        }
    }

    private rateOf(rate: number): number {
        return Math.min(
            OplOperator.LAST_RATE,
            4 * rate + (this.scaledByPitch ? this.rateOffset : this.rateOffset >> 2),
        );
    }

    /**
    What a rate moves the envelope in this sample: the slow ones move it one step in some ticks of the clock of the
    envelopes, which goes once each two samples, and the fast ones up to 4 steps in every sample
    */
    private stepOf(rate: number, clock: number): number {
        if (rate === 0) {
            return 0;
        }
        const whole = this.rateOf(rate);
        const speed = whole >> 2;
        const part = whole & 3;
        // The chip uses in each tick what it computed in the one before
        const tick = (clock >> 1) - 1;
        const ticks = (clock & 1) !== 0;
        if (speed < OplOperator.FIRST_FAST_RATE) {
            const wait = OplOperator.FIRST_FAST_RATE - 1 - speed;
            return ticks && (tick & ((1 << wait) - 1)) === 0
                ? (OplOperator.TICKS_THAT_MOVE[part]! >> ((tick >> wait) & 7)) & 1
                : 0;
        }
        const twice = (OplOperator.TICKS_THAT_DOUBLE[part]! >> (tick & 3)) & 1;
        if (speed === OplOperator.FIRST_FAST_RATE) {
            return twice === 1 || ticks ? 1 : 0;
        }
        return Math.min(4, 1 << (speed - OplOperator.FIRST_FAST_RATE - 1 + twice));
    }
}
