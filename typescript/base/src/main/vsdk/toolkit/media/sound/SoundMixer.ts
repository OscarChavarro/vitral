import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { PcmSound } from "./PcmSound.js";
import type { SoundDevice } from "./SoundDevice.js";
import type { SoundSource } from "./SoundSource.js";

/**
A sound that plays in a `SoundMixer` (a nested class of it in Java). The
panning is a floating point factor that is truncated, as in SDL_mixer
(_Eff_position_s16lsb in effect_position.c), and is not applied when both
sides are at FULL_PANNING.
*/
class Channel {
    /** The sound, or null when the channel is free */
    /// BORROW: sound of the caller, or null when free; must live until the channel stops
    private soundRef: PcmSound | null = null;
    private nextFrame = 0;
    private left = SoundMixer.FULL_PANNING;
    private right = SoundMixer.FULL_PANNING;

    /// BORROW: `inSoundRef`: sound of the caller; must live until the channel stops
    public play(inSoundRef: PcmSound): void {
        if (this.isPlaying()) {
            this.halt();
        }
        this.soundRef = inSoundRef.getFrameCount() > 0 ? inSoundRef : null;
        this.nextFrame = 0;
    }

    /** Stops the sound and forgets the panning */
    public halt(): void {
        this.soundRef = null;
        this.setPanning(SoundMixer.FULL_PANNING, SoundMixer.FULL_PANNING);
    }

    public isPlaying(): boolean {
        return this.soundRef !== null;
    }

    public setPanning(inLeft: number, inRight: number): void {
        this.left = inLeft;
        this.right = inRight;
    }

    /** Adds the next frames of the sound to stereo samples, and halts after the last one */
    /// BORROW: `samplesRef`: valid during the call
    public addTo(samplesRef: Int16Array, frames: number): void {
        if (this.soundRef === null) {
            return;
        }
        const frameCount = this.soundRef.getFrameCount();
        const frameSize = this.soundRef.getFrameSize();
        const count = Math.min(frameCount - this.nextFrame, frames);
        /// BORROW: result of `PcmSound.getData`; valid in this function
        const dataRef = this.soundRef.getData();
        // The bytes from a side to the other one: 0 for a mono sound
        const otherSide = frameSize - 2;
        const panned = this.left !== SoundMixer.FULL_PANNING || this.right !== SoundMixer.FULL_PANNING;
        const leftFactor = Math.fround(this.left / 255.0);
        const rightFactor = Math.fround(this.right / 255.0);
        let from = this.nextFrame * frameSize;
        for (let i = 0; i < count; i++) {
            let atLeft = Channel.sampleOf(dataRef, from);
            let atRight = Channel.sampleOf(dataRef, from + otherSide);
            if (panned) {
                // Floats of 32 bits, as the other ports multiply
                atLeft = Math.trunc(Math.fround(atLeft * leftFactor));
                atRight = Math.trunc(Math.fround(atRight * rightFactor));
            }
            samplesRef[2 * i] = Channel.saturate(samplesRef[2 * i]! + atLeft);
            samplesRef[2 * i + 1] = Channel.saturate(samplesRef[2 * i + 1]! + atRight);
            from += frameSize;
        }
        this.nextFrame += count;
        if (this.nextFrame >= frameCount) {
            this.halt();
        }
    }

    private static sampleOf(data: Uint8Array, at: number): number {
        return ((data[at]! | (data[at + 1]! << 8)) << 16) >> 16;
    }

    public static saturate(value: number): number {
        return Math.max(-32768, Math.min(32767, value));
    }
}

/**
Port of `vsdk.toolkit.media.sound.SoundMixer`.

The mixer of the sounds of a game: what a `SoundDevice` plays when several
sounds are heard at once. It mixes in stereo, with the arithmetic of
SDL_mixer 2.0.4 (mix_channels in mixer.c): the music first, then each playing
channel through its panning, added with saturation, and then the effects in
the order in which they were added.

- The music and the effects are sources of signed samples of 16 bits in
  stereo, at the sample rate of the mixer, whatever the device has.
- A channel plays a `PcmSound` of 16 bits, mono or stereo, one frame for each
  frame of the device: a sound of another format is converted before with
  `PcmSoundConverter`.
- A mono device hears the mean of both sides; one with more than two channels
  has the two sides in the first ones.

TypeScript port note: the device asks in the same thread as the other methods
are called, so there is no lock, nor the `lock` and `unlock` of Java.
*/
export class SoundMixer implements SoundSource {
    public static readonly CHANNELS = 16;
    /** The channels of the music, of the effects and of what is mixed */
    public static readonly STEREO = 2;
    /** The panning that leaves a side as it is */
    public static readonly FULL_PANNING = 255;
    /** The volume that leaves the samples as they are */
    public static readonly MAX_VOLUME = 128;

    /// OWN: part of this object; released with it
    private readonly device: SoundDevice;
    /** The calls to open that were not closed */
    private openCount = 0;
    private readonly channels: readonly Channel[];
    /// BORROW: source of the caller, or null; must live until it is replaced or the mixer closes
    private musicRef: SoundSource | null = null;
    /// BORROW: elements owned by the caller; each must live until `removeEffect` or the mixer closes
    private readonly effects = new ArrayList<SoundSource>();
    /** The stereo samples of an effect, and the ones of a device that is not stereo */
    private effectSamples = new Int16Array(0);
    private mixedSamples = new Int16Array(0);

    /** The mixer of a device, closed, which nothing else uses */
    /// OWN: `inDevice`: ownership passes to this mixer; released with it
    public constructor(inDevice: SoundDevice) {
        this.device = inDevice;
        this.channels = Array.from({ length: SoundMixer.CHANNELS }, () => new Channel());
    }

    /**
    Opens the device the first time, near a sample rate and in periods of some
    frames; the next calls only count. False when the device does not open.
    */
    public open(sampleRate: number, framesPerPeriod: number): boolean {
        if (this.openCount === 0 && !this.device.open(sampleRate, SoundMixer.STEREO, framesPerPeriod, this)) {
            return false;
        }
        this.openCount++;
        return true;
    }

    /**
    Each open needs a close. The last one closes the device and forgets the
    channels, the music and the effects.
    */
    public close(): void {
        if (this.openCount === 0) {
            return;
        }
        this.openCount--;
        if (this.openCount > 0) {
            return;
        }
        this.device.close();
        for (const channel of this.channels) {
            channel.halt();
        }
        this.musicRef = null;
        this.effects.clear();
    }

    public isOpen(): boolean {
        return this.openCount > 0;
    }

    /** The sample rate of the device, 0 when it is closed */
    public getSampleRate(): number {
        return this.isOpen() ? this.device.getSampleRate() : 0;
    }

    /** The frames of a period of the device, 0 when it is closed */
    public getFramesPerPeriod(): number {
        return this.isOpen() ? this.device.getFramesPerPeriod() : 0;
    }

    /**
    Plays a sound from its start in a channel, instead of the one that it had.
    Throws IllegalArgumentException when it has not 16 bits, or one or two
    channels.
    */
    public playChannel(channel: number, sound: PcmSound): void {
        if (sound.getBitsPerSample() !== 16 || sound.getChannels() < 1 || sound.getChannels() > SoundMixer.STEREO) {
            throw new IllegalArgumentException("SoundMixer: a sound has to be of 16 bits, mono or stereo");
        }
        this.channels[channel]!.play(sound);
    }

    public haltChannel(channel: number): void {
        if (this.channels[channel]!.isPlaying()) {
            this.channels[channel]!.halt();
        }
    }

    public isPlaying(channel: number): boolean {
        return this.channels[channel]!.isPlaying();
    }

    /** How much of a channel is heard at each side, from 0 (nothing) to FULL_PANNING */
    public setPanning(channel: number, left: number, right: number): void {
        this.channels[channel]!.setPanning(left, right);
    }

    /** The music, or null */
    /// BORROW: `inMusicRef`: source of the caller, or null; must live until it is replaced or the mixer closes
    public setMusic(inMusicRef: SoundSource | null): void {
        this.musicRef = inMusicRef;
    }

    /** A source heard over the channels */
    /// BORROW: `effectRef`: source of the caller; must live until `removeEffect` or the mixer closes
    public addEffect(effectRef: SoundSource): void {
        this.effects.add(effectRef);
    }

    /// BORROW: `effectRef`: valid during the call
    public removeEffect(effectRef: SoundSource): void {
        const index = this.effects.indexOf(effectRef);
        if (index >= 0) {
            this.effects.remove(index);
        }
    }

    /// BORROW: `samplesRef`: valid during the call
    public fill(samplesRef: Int16Array, frames: number): void {
        const deviceChannels = this.device.getChannels();
        if (deviceChannels === SoundMixer.STEREO) {
            this.mixStereo(samplesRef, frames);
            return;
        }
        this.mixedSamples = SoundMixer.roomFor(this.mixedSamples, frames);
        this.mixStereo(this.mixedSamples, frames);
        SoundMixer.spread(this.mixedSamples, samplesRef, frames, deviceChannels);
    }

    /** The sounds of a game start while they are heard */
    public isLive(): boolean {
        return true;
    }

    /// BORROW: `samplesRef`: valid during the call
    private mixStereo(samplesRef: Int16Array, frames: number): void {
        if (this.musicRef !== null) {
            this.musicRef.fill(samplesRef, frames);
        } else {
            SoundMixer.silence(samplesRef, frames * SoundMixer.STEREO);
        }
        for (const channel of this.channels) {
            if (channel.isPlaying()) {
                channel.addTo(samplesRef, frames);
            }
        }
        /// BORROW: element of `effects`; valid in this function
        for (const effectRef of this.effects) {
            this.effectSamples = SoundMixer.roomFor(this.effectSamples, frames);
            effectRef.fill(this.effectSamples, frames);
            for (let i = 0; i < frames * SoundMixer.STEREO; i++) {
                samplesRef[i] = Channel.saturate(samplesRef[i]! + this.effectSamples[i]!);
            }
        }
    }

    /// BORROW: `stereoRef`, `samplesRef`: valid during the call
    private static spread(stereoRef: Int16Array, samplesRef: Int16Array, frames: number, deviceChannels: number): void {
        for (let i = 0; i < frames; i++) {
            const left = stereoRef[2 * i]!;
            const right = stereoRef[2 * i + 1]!;
            for (let channel = 0; channel < deviceChannels; channel++) {
                let value = 0;
                if (deviceChannels === 1) {
                    value = Math.trunc((left + right) / 2);
                } else if (channel < SoundMixer.STEREO) {
                    value = channel === 0 ? left : right;
                }
                samplesRef[i * deviceChannels + channel] = value;
            }
        }
    }

    /// BORROW (return): storage of the given buffer, or null; valid until the buffer changes its size
    private static roomFor(buffer: Int16Array<ArrayBuffer>, frames: number): Int16Array<ArrayBuffer> {
        return buffer.length < frames * SoundMixer.STEREO ? new Int16Array(frames * SoundMixer.STEREO) : buffer;
    }

    /**
    The frames of a period of at most some milliseconds: the greatest power of
    two that fits, at least 1
    */
    public static framesOfPeriod(sampleRate: number, milliseconds: number): number {
        const most = Math.trunc((sampleRate * milliseconds) / 1000);
        let frames = 1;
        while (frames * 2 <= most) {
            frames *= 2;
        }
        return frames;
    }

    /** Multiplies samples by volume / MAX_VOLUME */
    /// BORROW: `samplesRef`: valid during the call
    public static scale(samplesRef: Int16Array, count: number, volume: number): void {
        if (volume === SoundMixer.MAX_VOLUME) {
            return;
        }
        for (let i = 0; i < count; i++) {
            samplesRef[i] = Math.trunc((samplesRef[i]! * volume) / SoundMixer.MAX_VOLUME);
        }
    }

    /** Writes the silence */
    /// BORROW: `samplesRef`: valid during the call
    public static silence(samplesRef: Int16Array, count: number): void {
        samplesRef.fill(0, 0, count);
    }
}
