/**
The sky of a map. Floors and ceilings whose flat is `flat` show the sky
instead of a flat, and the sky shows `texture`. The sky is not in the map
lumps: the rules of each game choose it (<game>/environment/geometry/doom).
*/
export class DoomSkyBackground {
    private readonly flat: string;
    private readonly texture: string;

    public constructor(inFlat = "", inTexture = "") {
        this.flat = inFlat;
        this.texture = inTexture;
    }

    public getFlat(): string {
        return this.flat;
    }

    public getTexture(): string {
        return this.texture;
    }
}
