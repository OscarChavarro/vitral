import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { SampledRegion } from "./SampledRegion.js";

/**
Port of `vsdk.toolkit.media.music.synthesis.SampledInstrument`.

An instrument made of recorded sounds, one for each part of the keyboard: a patch of the Gravis UltraSound, for example.
*/
export class SampledInstrument {
    private readonly name: string;
    private readonly regions: ArrayList<SampledRegion>;

    /**
    @param inRegions at least one
    */
    public constructor(inName: string, inRegions: ArrayList<SampledRegion>) {
        this.name = inName;
        this.regions = inRegions;
    }

    public getName(): string {
        return this.name;
    }

    public getRegionCount(): number {
        return this.regions.size();
    }

    public getRegion(index: number): SampledRegion {
        return this.regions.get(index);
    }

    /**
    The region of a key: the first one with its pitch, or else the one whose own pitch is the nearest
    */
    public getRegionOfKey(key: number): SampledRegion {
        return this.regions.get(this.getRegionIndexOfKey(key));
    }

    public getRegionIndexOfKey(key: number): number {
        let nearest = 0;
        for (let i = 0; i < this.getRegionCount(); i++) {
            const region = this.regions.get(i);
            if (key >= region.getLowPitch() && key <= region.getHighPitch()) {
                return i;
            }
            if (Math.abs(region.getRootPitch() - key) < Math.abs(this.regions.get(nearest).getRootPitch() - key)) {
                nearest = i;
            }
        }
        return nearest;
    }
}
