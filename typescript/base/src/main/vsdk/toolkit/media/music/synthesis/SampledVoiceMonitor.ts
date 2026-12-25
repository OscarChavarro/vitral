import { SampledEnvelopeState } from "./SampledEnvelopeState.js";
import type { SampledRegion } from "./SampledRegion.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.SampledVoiceMonitor`.

Follows the envelope of a note of a `SampledRegion`, and the place of its samples that is heard, without its sound, so
that a view shows them while a synthesizer plays the note in another thread
*/
export class SampledVoiceMonitor {
    private static readonly KEYS_OF_OCTAVE = 12.0;
    private static readonly LONGEST_ADVANCE = 0.25;

    /// BORROW: region of an instrument of the caller, or null; must live while the note is followed
    private regionRef: SampledRegion | null;
    private readonly state: SampledEnvelopeState;
    private keyEndsIt: boolean;
    private active: boolean;
    private released: boolean;
    /// The frames of the region that are heard in a second, and the ones that were heard, as if the loops were not
    /// there
    private speed: number;
    private position: number;
    /// The seconds since the key was pressed, and since it was released
    private pressedSeconds: number;
    private releasedSeconds: number;

    public constructor() {
        this.regionRef = null;
        this.state = new SampledEnvelopeState();
        this.keyEndsIt = true;
        this.active = false;
        this.released = false;
        this.speed = 0.0;
        this.position = 0.0;
        this.pressedSeconds = 0.0;
        this.releasedSeconds = 0.0;
    }

    /**
    Whether the release of a key is heard in a region: a percussion without a loop sounds until its end
    */
    public static endsWithKey(region: SampledRegion, percussion: boolean): boolean {
        return !percussion || region.hasLoop();
    }

    /**
    The frames of a region that a key plays in a second
    */
    public static speedOf(region: SampledRegion, key: number): number {
        return (
            region.getSampleRate() *
            Math.pow(2.0, (region.pitchOf(key) - region.getRootPitch()) / SampledVoiceMonitor.KEYS_OF_OCTAVE)
        );
    }

    public start(inRegion: SampledRegion, key: number, percussion: boolean): void {
        this.regionRef = inRegion;
        this.state.start(inRegion.getEnvelope());
        this.keyEndsIt = SampledVoiceMonitor.endsWithKey(inRegion, percussion);
        this.active = true;
        this.released = false;
        this.speed = SampledVoiceMonitor.speedOf(inRegion, key);
        this.position = 0.0;
        this.pressedSeconds = 0.0;
        this.releasedSeconds = 0.0;
    }

    public release(): void {
        this.released = true;
        if (this.active && this.keyEndsIt) {
            this.state.release();
        }
    }

    public stop(): void {
        this.active = false;
    }

    /**
    Goes on with the note. A pause of who calls it is not seen as a jump of the note
    */
    public advance(seconds: number): void {
        const advanced = Math.min(seconds, SampledVoiceMonitor.LONGEST_ADVANCE);
        if (this.released) {
            this.releasedSeconds += advanced;
        } else {
            this.pressedSeconds += advanced;
        }
        if (!this.active) {
            return;
        }
        this.state.advance(advanced);
        this.position += this.speed * advanced;
        this.active =
            !this.state.isEnded() && (this.regionRef!.hasLoop() || this.position < this.regionRef!.getSamples().length);
    }

    /**
    Whether the note is heard still
    */
    public isActive(): boolean {
        return this.active;
    }

    public isReleased(): boolean {
        return this.released;
    }

    public getPressedSeconds(): number {
        return this.pressedSeconds;
    }

    public getReleasedSeconds(): number {
        return this.releasedSeconds;
    }

    /**
    The decibels that the envelope takes from the note, up to SampledEnvelope.SILENCE
    */
    public getLoss(): number {
        return this.state.getLoss();
    }

    /**
    The frames heard since the start, as the ones of `SampledRegion.getPlayedSample`
    */
    public getPosition(): number {
        return this.position;
    }
}
