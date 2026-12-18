/**
Port of `vsdk.toolkit.media.music.synthesis.FmEnvelope`.

How the sound of an `FmOperator` starts and ends: it grows at the attack rate
to its maximum, falls at the decay rate to the sustain level, and, when the key
is released, falls to silence at the release rate. The rates go from 0, which
does not move, to 15, the fastest one, as the ones of the chips of the OPL
family: each one is twice as fast as the one before.
*/
export class FmEnvelope {
    private readonly attackRate: number;
    private readonly decayRate: number;
    private readonly sustainLevel: number;
    private readonly releaseRate: number;
    private readonly held: boolean;
    private readonly scaledByPitch: boolean;

    /**
    @param inSustainLevel in decibels under the maximum
    @param inHeld whether it stays at the sustain level while the key is pressed; if not, it goes on with the release
    @param inScaledByPitch whether the rates grow much with the pitch, as the ones of a string; they grow a little in
    any case
    */
    public constructor(
        inAttackRate: number,
        inDecayRate: number,
        inSustainLevel: number,
        inReleaseRate: number,
        inHeld: boolean,
        inScaledByPitch: boolean,
    ) {
        this.attackRate = inAttackRate;
        this.decayRate = inDecayRate;
        this.sustainLevel = inSustainLevel;
        this.releaseRate = inReleaseRate;
        this.held = inHeld;
        this.scaledByPitch = inScaledByPitch;
    }

    public getAttackRate(): number {
        return this.attackRate;
    }

    public getDecayRate(): number {
        return this.decayRate;
    }

    public getSustainLevel(): number {
        return this.sustainLevel;
    }

    public getReleaseRate(): number {
        return this.releaseRate;
    }

    public isHeld(): boolean {
        return this.held;
    }

    public isScaledByPitch(): boolean {
        return this.scaledByPitch;
    }
}
