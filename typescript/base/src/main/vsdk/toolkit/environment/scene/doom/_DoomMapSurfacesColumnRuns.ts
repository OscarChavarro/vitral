import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { DoomPicture } from "../../../media/doom/DoomPicture.js";

/**
The C++ nested class `DoomMapSurfaces::ColumnRuns`.

The runs of opaque texels of each column of a texture, as pairs of first and past the last row
*/
export class _DoomMapSurfacesColumnRuns {
    private readonly name: string;
    private readonly columns: ArrayList<ArrayList<number>>;

    public constructor(inName = "", picture: DoomPicture | null = null) {
        this.name = inName;
        this.columns = new ArrayList<ArrayList<number>>();
        if (picture === null) {
            return;
        }
        for (let x = 0; x < picture.getWidth(); x++) {
            const runs = new ArrayList<number>();
            let y = 0;
            while (y < picture.getHeight()) {
                if (!picture.isOpaque(x, y)) {
                    y++;
                    continue;
                }
                const first = y;
                while (y < picture.getHeight() && picture.isOpaque(x, y)) {
                    y++;
                }
                runs.add(first);
                runs.add(y);
            }
            this.columns.add(runs);
        }
    }

    public getName(): string {
        return this.name;
    }

    public getWidth(): number {
        return this.columns.size();
    }

    public getRuns(column: number): ArrayList<number> {
        return this.columns.get(column);
    }

    public sameRuns(a: number, b: number): boolean {
        const first = this.columns.get(a);
        const second = this.columns.get(b);
        if (first.size() !== second.size()) {
            return false;
        }
        for (let i = 0; i < first.size(); i++) {
            if (first.get(i) !== second.get(i)) {
                return false;
            }
        }
        return true;
    }
}
