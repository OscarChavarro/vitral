import { DmxOplVoice } from "./DmxOplVoice.js";

/**
An instrument of the OPL music of DMX: one or two voices, the flags that choose how they play, and its name

Without arguments, a silent instrument without a name, for the lists.
*/
export class DmxInstrument {
    /// The flag of the instruments that always play the same note (most of the percussion)
    public static readonly FIXED_NOTE = 0x0001;
    /// The flag of the instruments that play their two voices
    public static readonly DOUBLE_VOICE = 0x0004;

    private readonly flags: number;
    private readonly fineTuning: number;
    private readonly fixedNote: number;
    private readonly firstVoice: DmxOplVoice;
    private readonly secondVoice: DmxOplVoice;
    private readonly name: string;

    public constructor(
        inFlags = 0,
        inFineTuning = 0,
        inFixedNote = 0,
        inFirstVoice: DmxOplVoice = new DmxOplVoice(),
        inSecondVoice: DmxOplVoice = new DmxOplVoice(),
        inName = "",
    ) {
        this.flags = inFlags;
        this.fineTuning = inFineTuning;
        this.fixedNote = inFixedNote;
        this.firstVoice = inFirstVoice;
        this.secondVoice = inSecondVoice;
        this.name = inName;
    }

    public getFlags(): number {
        return this.flags;
    }

    public isFixedNote(): boolean {
        return (this.flags & DmxInstrument.FIXED_NOTE) !== 0;
    }

    public isDoubleVoice(): boolean {
        return (this.flags & DmxInstrument.DOUBLE_VOICE) !== 0;
    }

    /**
    The tuning of the second voice: 128 is the same pitch as the first one
    */
    public getFineTuning(): number {
        return this.fineTuning;
    }

    /**
    The note of an instrument with FIXED_NOTE
    */
    public getFixedNote(): number {
        return this.fixedNote;
    }

    public getFirstVoice(): DmxOplVoice {
        return this.firstVoice;
    }

    /**
    The voice played too by an instrument with DOUBLE_VOICE
    */
    public getSecondVoice(): DmxOplVoice {
        return this.secondVoice;
    }

    public getName(): string {
        return this.name;
    }
}
