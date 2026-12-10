/**
An operator of a voice of the OPL chip (a Yamaha YM3812) in an instrument of DMX: the values that DMX writes to its
registers, as the GENMIDI lump keeps them

Without arguments, a silent operator, for the lists.
*/
export class DmxOplOperator {
    private readonly tremolo: number;
    private readonly attack: number;
    private readonly sustain: number;
    private readonly waveform: number;
    private readonly scale: number;
    private readonly level: number;

    public constructor(inTremolo = 0, inAttack = 0, inSustain = 0, inWaveform = 0, inScale = 0, inLevel = 0) {
        this.tremolo = inTremolo;
        this.attack = inAttack;
        this.sustain = inSustain;
        this.waveform = inWaveform;
        this.scale = inScale;
        this.level = inLevel;
    }

    /**
    The register 0x20: tremolo, vibrato, sustain, key scaling and multiplier
    */
    public getTremolo(): number {
        return this.tremolo;
    }

    /**
    The register 0x60: attack and decay
    */
    public getAttack(): number {
        return this.attack;
    }

    /**
    The register 0x80: sustain and release
    */
    public getSustain(): number {
        return this.sustain;
    }

    /**
    The register 0xE0: the waveform
    */
    public getWaveform(): number {
        return this.waveform;
    }

    /**
    The key scaling of the level, the high bits of the register 0x40
    */
    public getScale(): number {
        return this.scale;
    }

    /**
    The output level, the low bits of the register 0x40
    */
    public getLevel(): number {
        return this.level;
    }
}
