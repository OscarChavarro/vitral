import type { MidiEngine } from "./MidiEngine.js";
import type { MidiOutput } from "./MidiOutput.js";
import type { MidiSequence } from "./MidiSequence.js";
import { MidiSequencer } from "./MidiSequencer.js";
import type { MidiSynthesizer } from "./MidiSynthesizer.js";
import type { SoundDevice } from "../sound/SoundDevice.js";

/**
Port of `vsdk.toolkit.media.music.MidiDeviceOutput`.

A `MidiOutput` made of a synthesizer, and the device that asks for its samples
*/
export class MidiDeviceOutput implements MidiOutput {
    private readonly name: string;
    private readonly synthesizer: MidiSynthesizer;
    private readonly device: SoundDevice;

    public constructor(inName: string, inSynthesizer: MidiSynthesizer, inDevice: SoundDevice) {
        this.name = inName;
        this.synthesizer = inSynthesizer;
        this.device = inDevice;
    }

    public getName(): string {
        return this.name;
    }

    /// OWN (return): new object; the caller owns it
    public createEngine(sequence: MidiSequence): MidiEngine {
        return new MidiSequencer(sequence, this.synthesizer, this.device);
    }
}
