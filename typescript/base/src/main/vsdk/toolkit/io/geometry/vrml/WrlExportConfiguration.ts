import { ArrayList } from "../../../../../java/util/ArrayList.js";

/**
Options of `WrlSceneExporter` and of the text it gives to `WriterWrl`.
*/
export class WrlExportConfiguration {
    private significantDigits: number;

    private zUpToYUp: boolean;

    private omittingDefaults: boolean;

    private title: string;

    private info: ArrayList<string>;

    private navigationTypes: ArrayList<string>;

    private headlight: boolean;

    /**
    Shortest numbers, Z up scenes written Y up, defaults omitted, no
    WorldInfo and no NavigationInfo
    */
    public constructor() {
        this.significantDigits = 0;
        this.zUpToYUp = true;
        this.omittingDefaults = true;
        this.title = "";
        this.info = new ArrayList<string>();
        this.navigationTypes = new ArrayList<string>();
        this.headlight = true;
    }

    /**
    0 for the shortest text that reads back as the same number, else 1 to 17
    */
    public getSignificantDigits(): number {
        return this.significantDigits;
    }

    public setSignificantDigits(digits: number): void {
        this.significantDigits = digits;
    }

    /**
    True to write a VITRAL scene (Z up) as VRML expects it (Y up): the
    inverse of the rotation that `WrlSceneImporter` applies
    */
    public isZUpToYUp(): boolean {
        return this.zUpToYUp;
    }

    public setZUpToYUp(convert: boolean): void {
        this.zUpToYUp = convert;
    }

    /**
    True to leave out the fields whose value is their default
    */
    public isOmittingDefaults(): boolean {
        return this.omittingDefaults;
    }

    public setOmittingDefaults(omitting: boolean): void {
        this.omittingDefaults = omitting;
    }

    /**
    WorldInfo is written when the title or the info is not empty
    */
    public getTitle(): string {
        return this.title;
    }

    public setTitle(text: string): void {
        this.title = text;
    }

    public getInfo(): ArrayList<string> {
        return this.info;
    }

    public setInfo(lines: ArrayList<string>): void {
        this.info = new ArrayList<string>(lines);
    }

    /**
    NavigationInfo is written when its types are not empty
    */
    public getNavigationTypes(): ArrayList<string> {
        return this.navigationTypes;
    }

    public setNavigationTypes(types: ArrayList<string>): void {
        this.navigationTypes = new ArrayList<string>(types);
    }

    public isHeadlight(): boolean {
        return this.headlight;
    }

    public setHeadlight(on: boolean): void {
        this.headlight = on;
    }
}
