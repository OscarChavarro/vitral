import { Integer } from "../../../../../java/lang/Integer.js";

/**
The indexes of a face corner of an OBJ file, as the file writes them: from
1, or negative to count back from the last element read, or 0 when the
corner does not give the element. Two corners with the same indexes become
one vertex of the mesh.
*/
export class _ReaderObjVertex {
    public constructor(
        private readonly position: number,
        private readonly textureCoordinate: number,
        private readonly normal: number,
    ) {}

    /**
    The corner of a face token: `v`, `v/vt`, `v/vt/vn` or `v//vn`. A missing
    or malformed index is 0.
    */
    public static parse(token: string): _ReaderObjVertex {
        const parts = token.split("/");
        return new _ReaderObjVertex(
            _ReaderObjVertex.index(parts, 0),
            _ReaderObjVertex.index(parts, 1),
            _ReaderObjVertex.index(parts, 2),
        );
    }

    private static index(parts: readonly string[], at: number): number {
        if (at >= parts.length) {
            return 0;
        }
        try {
            return Integer.parseInt(parts[at]!);
        } catch {
            return 0;
        }
    }

    /**
    The place in a list of `count` elements of a file index, or -1 when it is
    0 or out of the list.
    */
    public static resolve(index: number, count: number): number {
        const at = index > 0 ? index - 1 : count + index;
        return index === 0 || at < 0 || at >= count ? -1 : at;
    }

    /** The key of the corner, for the vertexes that the mesh shares. */
    public key(): string {
        return this.position + "/" + this.textureCoordinate + "/" + this.normal;
    }

    public getPosition(): number {
        return this.position;
    }

    public getTextureCoordinate(): number {
        return this.textureCoordinate;
    }

    public getNormal(): number {
        return this.normal;
    }
}
