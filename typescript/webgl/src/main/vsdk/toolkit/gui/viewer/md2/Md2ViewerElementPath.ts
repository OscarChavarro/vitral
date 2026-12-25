import type { Md2Mesh } from "@vitral/base";
import { Md2ViewerSelection, type Md2ViewerSelectionKind } from "./Md2ViewerSelection.js";

interface Segment {
    readonly name: string;
    readonly index: number;
}

/**
The element paths `Md2AssetViewer` understands (see `GuiViewerController`):

| Path (prefix) | Selection |
|---|---|
| `md2` | the whole model (nothing to highlight) |
| `md2.triangles.triangle[k]`, `md2.triangles[k]` | triangle k |
| `md2.triangles.triangle[k].vertexIndices.<any>[j]`, `...texCoordIndices.<any>[j]` | triangle k, corner j |
| `md2.glCommands.glCommand[k]`, `md2.glCommands[k]` | OpenGL command k, in the order of the file |

A path that goes deeper than a triangle or a command selects that triangle or
command; any other path selects nothing.
*/
export class Md2ViewerElementPath {
    public static readonly ROOT = "md2";

    private static readonly SEGMENT = /^([A-Za-z_]\w*)(?:\[(\d+)\])?$/;
    private static readonly CORNER_ARRAYS = ["vertexIndices", "texCoordIndices"];

    private constructor() {}

    /** True for the path of the whole model. */
    public static isRoot(elementName: string): boolean {
        return elementName === Md2ViewerElementPath.ROOT;
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @param mesh the model, to check the indices
    @return the selection the path names, or null when it names nothing the
    viewer can show
    */
    public static parse(elementName: string, type: string, mesh: Md2Mesh): Md2ViewerSelection | null {
        const segments = Md2ViewerElementPath.segments(elementName);
        if (segments === null || segments.length < 2 || segments[0]!.name !== Md2ViewerElementPath.ROOT) {
            return null;
        }
        const element = Md2ViewerElementPath.element(segments, "triangles", "triangle");
        if (element !== null) {
            if (element.index >= mesh.getNumTriangles() || mesh.getTriangles() === null) {
                return null;
            }
            const corner = Md2ViewerElementPath.corner(element.rest);
            return new Md2ViewerSelection("triangle", element.index, corner, elementName, type);
        }
        const command = Md2ViewerElementPath.element(segments, "glCommands", "glCommand");
        if (command !== null && command.index < mesh.getGlCmdIsStrip().length) {
            return Md2ViewerElementPath.selection("glCommand", command.index, elementName, type);
        }
        return null;
    }

    private static selection(
        kind: Md2ViewerSelectionKind,
        index: number,
        elementName: string,
        type: string,
    ): Md2ViewerSelection {
        return new Md2ViewerSelection(kind, index, -1, elementName, type);
    }

    private static segments(elementName: string): Segment[] | null {
        const segments: Segment[] = [];
        for (const text of elementName.split(".")) {
            const match = Md2ViewerElementPath.SEGMENT.exec(text);
            if (match === null) {
                return null;
            }
            segments.push({ name: match[1]!, index: match[2] === undefined ? -1 : Number(match[2]) });
        }
        return segments;
    }

    /** The index of `md2.<list>.<element>[k]` or `md2.<list>[k]`, and the segments after it. */
    private static element(
        segments: readonly Segment[],
        list: string,
        element: string,
    ): { index: number; rest: readonly Segment[] } | null {
        const first = segments[1]!;
        if (first.name !== list) {
            return null;
        }
        if (first.index >= 0) {
            return { index: first.index, rest: segments.slice(2) };
        }
        const second = segments[2];
        if (second === undefined || second.name !== element || second.index < 0) {
            return null;
        }
        return { index: second.index, rest: segments.slice(3) };
    }

    private static corner(rest: readonly Segment[]): number {
        const array = rest[0];
        if (array === undefined || !Md2ViewerElementPath.CORNER_ARRAYS.includes(array.name)) {
            return -1;
        }
        const index = array.index >= 0 ? array.index : (rest[1]?.index ?? -1);
        return index >= 0 && index < 3 ? index : -1;
    }
}
