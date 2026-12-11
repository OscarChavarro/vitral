/**
The header of a WAD file: its type, how many lumps its directory has and
where the directory is in the file.
*/
export class WadHeader {
    // "IWAD" (the data of a game) or "PWAD" (a patch over it)
    private readonly identification: string;
    private readonly lumpCount: number;
    // Bytes from the start of the file
    private readonly directoryPosition: number;

    public constructor(inIdentification: string, inLumpCount: number, inDirectoryPosition: number) {
        this.identification = inIdentification;
        this.lumpCount = inLumpCount;
        this.directoryPosition = inDirectoryPosition;
    }

    public getIdentification(): string {
        return this.identification;
    }

    public getLumpCount(): number {
        return this.lumpCount;
    }

    public getDirectoryPosition(): number {
        return this.directoryPosition;
    }
}
