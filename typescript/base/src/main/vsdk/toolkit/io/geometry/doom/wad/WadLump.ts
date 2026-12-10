/**
An entry of the directory of a WAD file: the name of a lump and where its
bytes are in the file.
*/
export class WadLump {
    // Up to 8 characters, without the null characters of the file
    private readonly name: string;
    // Bytes from the start of the file
    private readonly position: number;
    private readonly size: number;

    public constructor(inName = "", inPosition = 0, inSize = 0) {
        this.name = inName;
        this.position = inPosition;
        this.size = inSize;
    }

    public getName(): string {
        return this.name;
    }

    public getPosition(): number {
        return this.position;
    }

    public getSize(): number {
        return this.size;
    }
}
