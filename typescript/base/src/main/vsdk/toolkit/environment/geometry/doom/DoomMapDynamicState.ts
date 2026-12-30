import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { FixedPointDefs } from "../../../mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.js";
import type { DoomMap } from "./DoomMap.js";

/**
The parts of a map of the Doom engine that change while it is played: the
heights of the floors and the ceilings of its sectors (in the fixed point
of the engine), their floor flats and their specials, the specials of its
lines and the textures of its sides.  It starts as the map is.  Each change
of a sector, or of the textures of one of its sides, counts in the version
of the sector, so that what is drawn of it can follow
*/
export class DoomMapDynamicState {
    // The parts of a side
    public static readonly UPPER = 0;
    public static readonly MIDDLE = 1;
    public static readonly LOWER = 2;

    private readonly floors: ArrayList<number>;
    private readonly ceilings: ArrayList<number>;
    private readonly floorFlats: ArrayList<string>;
    private readonly sectorSpecials: ArrayList<number>;
    private readonly versions: ArrayList<number>;
    private readonly lineSpecials: ArrayList<number>;
    // Three per side: upper, middle and lower
    private readonly textures: ArrayList<string>;
    private readonly sideSectors: ArrayList<number>;

    public constructor(map: DoomMap) {
        this.floors = new ArrayList<number>();
        this.ceilings = new ArrayList<number>();
        this.floorFlats = new ArrayList<string>();
        this.sectorSpecials = new ArrayList<number>();
        this.versions = new ArrayList<number>();
        this.lineSpecials = new ArrayList<number>();
        this.textures = new ArrayList<string>();
        this.sideSectors = new ArrayList<number>();
        for (let i = 0; i < map.getSectors().size(); i++) {
            const sector = map.getSectors().get(i);
            this.floors.add(sector.getFloorHeight() << FixedPointDefs.FRACBITS);
            this.ceilings.add(sector.getCeilingHeight() << FixedPointDefs.FRACBITS);
            this.floorFlats.add(sector.getFloorFlat());
            this.sectorSpecials.add(sector.getSpecial());
            this.versions.add(0);
        }
        for (let i = 0; i < map.getLines().size(); i++) {
            this.lineSpecials.add(map.getLines().get(i).getSpecial());
        }
        for (let i = 0; i < map.getLineSides().size(); i++) {
            const side = map.getLineSides().get(i);
            this.textures.add(side.getUpperTexture());
            this.textures.add(side.getMiddleTexture());
            this.textures.add(side.getLowerTexture());
            this.sideSectors.add(side.getSector());
        }
    }

    private markChanged(sector: number): void {
        if (sector >= 0 && sector < this.versions.size()) {
            this.versions.set(sector, (this.versions.get(sector) + 1) | 0);
        }
    }

    public getSectorCount(): number {
        return this.floors.size();
    }

    public getFloorZ(sector: number): number {
        return this.floors.get(sector);
    }

    public getCeilingZ(sector: number): number {
        return this.ceilings.get(sector);
    }

    public getFloorFlat(sector: number): string {
        return this.floorFlats.get(sector);
    }

    public getSectorSpecial(sector: number): number {
        return this.sectorSpecials.get(sector);
    }

    /**
    How many times the sector changed
    */
    public getVersion(sector: number): number {
        return this.versions.get(sector);
    }

    public getLineSpecial(line: number): number {
        return this.lineSpecials.get(line);
    }

    public getTexture(side: number, part: number): string {
        return this.textures.get(side * 3 + part);
    }

    public setFloorZ(sector: number, z: number): void {
        if (this.floors.get(sector) !== z) {
            this.floors.set(sector, z);
            this.markChanged(sector);
        }
    }

    public setCeilingZ(sector: number, z: number): void {
        if (this.ceilings.get(sector) !== z) {
            this.ceilings.set(sector, z);
            this.markChanged(sector);
        }
    }

    public setFloorFlat(sector: number, flat: string): void {
        if (this.floorFlats.get(sector) !== flat) {
            this.floorFlats.set(sector, flat);
            this.markChanged(sector);
        }
    }

    public setSectorSpecial(sector: number, special: number): void {
        this.sectorSpecials.set(sector, special);
    }

    public setLineSpecial(line: number, special: number): void {
        this.lineSpecials.set(line, special);
    }

    public setTexture(side: number, part: number, texture: string): void {
        if (this.textures.get(side * 3 + part) !== texture) {
            this.textures.set(side * 3 + part, texture);
            this.markChanged(this.sideSectors.get(side));
        }
    }
}
