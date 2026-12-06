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
        public readonly kind: Md2ViewerSelectionKind,
        public readonly index: number,
        public readonly corner: number,
        public readonly elementName: string,
        public readonly type: string,
    ) {}
}
