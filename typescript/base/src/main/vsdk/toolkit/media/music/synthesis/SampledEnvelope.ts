/**
Port of `vsdk.toolkit.media.music.synthesis.SampledEnvelope`.

How loud a `SampledRegion` is along a note: the decibels that it loses, which go from silence to six levels, one after
the other, each one at its own speed. While the key of the note is pressed, a held envelope stays at its third level;
when the key is released, every envelope goes on to the fourth one. After the last level, the note ends if its key is
released or if the level is silence.
*/
export class SampledEnvelope {
    public static readonly LEVELS = 6;
    /// The level where a held envelope waits for the release of the key
    public static readonly HELD_LEVEL = 2;
    /// The level where the release of the key goes
    public static readonly RELEASED_LEVEL = 3;
    /// The decibels of the silence
    public static readonly SILENCE = 96.0;
    /// The decibels where a note that goes on by itself is not heard any more
    public static readonly UNHEARD = 72.0;

    /// The decibels of a second of an envelope that is not heard as one
    private static readonly AT_ONCE = 60000.0;
    /// A release without a click
    private static readonly RELEASE_SPEED = 1000.0;

    private readonly levels: number[];
    private readonly speeds: number[];
    private readonly held: boolean;

    /**
    @param inLevelsRef the decibels that are lost in each level, from 0 to SILENCE
    @param inSpeedsRef the decibels of a second in the way to each level
    */
    /// BORROW: `inLevelsRef`, `inSpeedsRef`: valid during the call
    public constructor(inLevelsRef: number[], inSpeedsRef: number[], inHeld: boolean) {
        this.levels = new Array<number>(SampledEnvelope.LEVELS).fill(0);
        this.speeds = new Array<number>(SampledEnvelope.LEVELS).fill(0);
        this.held = inHeld;
        for (let i = 0; i < SampledEnvelope.LEVELS; i++) {
            this.levels[i] = inLevelsRef[i]!;
            this.speeds[i] = inSpeedsRef[i]!;
        }
    }

    /**
    The envelope of a sound without one: as loud as its samples until the key is released
    */
    public static flat(): SampledEnvelope {
        const flatLevels: number[] = [
            0.0,
            0.0,
            0.0,
            SampledEnvelope.SILENCE,
            SampledEnvelope.SILENCE,
            SampledEnvelope.SILENCE,
        ];
        const flatSpeeds: number[] = [
            SampledEnvelope.AT_ONCE,
            SampledEnvelope.AT_ONCE,
            SampledEnvelope.AT_ONCE,
            SampledEnvelope.RELEASE_SPEED,
            SampledEnvelope.RELEASE_SPEED,
            SampledEnvelope.RELEASE_SPEED,
        ];
        return new SampledEnvelope(flatLevels, flatSpeeds, true);
    }

    /**
    The same levels and speeds, held or not
    */
    public withHold(inHeld: boolean): SampledEnvelope {
        return new SampledEnvelope(this.levels, this.speeds, inHeld);
    }

    public getLevel(index: number): number {
        return this.levels[index]!;
    }

    public getSpeed(index: number): number {
        return this.speeds[index]!;
    }

    public isHeld(): boolean {
        return this.held;
    }
}
