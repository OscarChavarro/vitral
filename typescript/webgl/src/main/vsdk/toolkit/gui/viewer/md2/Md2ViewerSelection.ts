/** What a selection of `Md2AssetViewer` points at: a triangle of the list, or an OpenGL command. */
export type Md2ViewerSelectionKind = "triangle" | "glCommand";

/**
An element of an MD2 model selected in the host of `Md2AssetViewer`: a
triangle of the triangle list, or an OpenGL command (a strip or a fan), with
an optional corner of a triangle to emphasize.
*/
export class Md2ViewerSelection {
    /**
    @param kind what the selection points at
    @param index the index of the triangle, or of the OpenGL command in the
    order of the file
    @param corner the corner of the triangle to emphasize (0 to 2), or -1
    @param elementName the path the host gave
    @param type the type the host gave
    */
    public constructor(
        private readonly kind: Md2ViewerSelectionKind,
        private readonly index: number,
        private readonly corner: number,
        private readonly elementName: string,
        private readonly type: string,
    ) {}

    public getKind(): Md2ViewerSelectionKind {
        return this.kind;
    }

    public getIndex(): number {
        return this.index;
    }

    public getCorner(): number {
        return this.corner;
    }

    public getElementName(): string {
        return this.elementName;
    }

    public getType(): string {
        return this.type;
    }
}
