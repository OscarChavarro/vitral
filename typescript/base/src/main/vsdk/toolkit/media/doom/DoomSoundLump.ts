import type { PcmSound } from "../sound/PcmSound.js";

/**
Port of `vsdk.toolkit.media.doom.DoomSoundLump`.

A sound of a WAD file of the Doom engine seen as its lump, ready to be played
or saved: the name of the lump, its samples and its format in words. A
digitized sound (DS*) has its own samples, and a sound of the PC speaker (DP*)
the square waves of its tones.
*/
export class DoomSoundLump {
    private readonly name: string;
    private readonly sound: PcmSound;
    private readonly description: string;

    public constructor(inName: string, inSound: PcmSound, inDescription: string) {
        this.name = inName;
        this.sound = inSound;
        this.description = inDescription;
    }

    public getName(): string {
        return this.name;
    }

    public getSound(): PcmSound {
        return this.sound;
    }

    /** The format of the lump: `11025 Hz, 8 bits, mono`, or `PC speaker, 27 tones` */
    public getDescription(): string {
        return this.description;
    }

    /** The name and the format, as a player shows them */
    public describe(): string {
        return this.name + "  " + this.description;
    }
}
