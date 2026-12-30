import { AudioCompressed, ByteArraySource, WavPersistence, WebPersistenceElement, type PcmSound } from "@vitral/base";
import { WebAudioDecoder } from "@vitral/webgl";
import type { SoundEntry } from "./SoundEntry";

/**
Brings a sound of the folder, with its samples in memory: a wave file of linear PCM is read by `WavPersistence`, with
its samples as they are, and the others are decoded by the browser.
*/
export class SoundLoader {
    /** The largest files: a compressed one takes about ten times more when it is decoded */
    private static readonly MAXIMUM_WAVE_SIZE = 400.0e6;
    private static readonly MAXIMUM_COMPRESSED_SIZE = 40.0e6;

    private constructor() {}

    public static async load(entry: SoundEntry, signal: AbortSignal): Promise<PcmSound> {
        const isWave = entry.name.toLowerCase().endsWith(".wav");
        if (entry.size > (isWave ? SoundLoader.MAXIMUM_WAVE_SIZE : SoundLoader.MAXIMUM_COMPRESSED_SIZE)) {
            throw new Error(entry.name + " is too large to be loaded whole");
        }
        const response = await fetch("/sounds/file?" + new URLSearchParams({ path: entry.path }).toString(), {
            signal,
        });
        if (!response.ok) {
            throw new Error(entry.name + " could not be read: " + response.status);
        }
        const bytes = new Uint8Array(await response.arrayBuffer());
        const sound =
            (isWave ? await SoundLoader.readWave(bytes) : null) ??
            (await new WebAudioDecoder().decode(AudioCompressed.ofBytes(bytes)));
        signal.throwIfAborted();
        if (sound.getFrameCount() === 0) {
            throw new Error(entry.name + " has no sound");
        }
        return sound;
    }

    /** The sound of a wave file, or null when `WavPersistence` does not read it */
    private static async readWave(bytes: Uint8Array): Promise<PcmSound | null> {
        const element = await WebPersistenceElement.open(new ByteArraySource(bytes));
        try {
            return WavPersistence.importWav(element, bytes.length);
        } catch {
            return null;
        } finally {
            element.close();
        }
    }
}
