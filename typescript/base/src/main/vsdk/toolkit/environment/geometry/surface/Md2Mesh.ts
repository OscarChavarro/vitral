import type { Image } from "../../../media/image/Image.js";
import { ArithmeticException } from "../../../../../java/lang/ArithmeticException.js";
import { IndexOutOfBoundsException } from "../../../../../java/lang/IndexOutOfBoundsException.js";
import { _AnimationInfo } from "./_AnimationInfo.js";
import { TriangleMesh } from "./TriangleMesh.js";

/**
In-memory MD2 model data and animation-range metadata.

Java's `ArrayList<...>` fields are JavaScript arrays here, `float[]` /
`short[]` / `int[]` are `Float32Array` / `Int16Array` / `Int32Array`, and the
Java `short` and `float` fields keep their Java value ranges (`toShort`,
`Math.fround`).

@author
*/
export class Md2Mesh {
    private ident = 0; // magic number: "IDP2" (844121161)
    private version = 0; // version: must be 8
    private skinWidth = 0; // texture width
    private skinHeight = 0; // texture height
    private frameSize = 0; // size in bytes of a frame
    private numSkins = 0; // number of skins
    private numVertices = 0; // number of vertices per frame
    private numTexCoords = 0; // number of texture coordinates
    private numTriangles = 0; // number of triangles
    private numGlCommands = 0; // number of opengl commands
    private numFrames = 0; // number of frames
    private offsetSkins = 0; // offset skin data
    private offsetTexCoords = 0; // offset texture coordinate data
    private offsetTriangles = 0; // offset triangle data
    private offsetFrames = 0; // offset frame data
    private offsetGlCommands = 0; // offset OpenGL command data
    private offsetEnd = 0; // offset end of file

    private skinNames: string[] = [];
    /// OWN: elements (some may be null) released with this object
    private skins: Image[] | null = null;
    private frameNames: string[] = [];
    private frameVertices: Float32Array[] = [];
    private frameNormalIndices: Int16Array[] = [];
    private glCmdTexCoordsStrip: Float32Array[] = [];
    private glCmdVertIndexStrip: Int32Array[] = [];
    private glCmdTexCoordsFan: Float32Array[] = [];
    private glCmdVertIndexFan: Int32Array[] = [];
    /** One entry per OpenGL command, in the order of the file: true for a strip, false for a fan. */
    private glCmdIsStrip: boolean[] = [];
    private texCoords: Float32Array | null = null;
    private triangles: number[][] | null = null;
    private aniInfos: _AnimationInfo[] = [];
    private frameTimeSeg: number = Math.fround(0.25);
    private elapsedTimeSeg = 0;
    //    private int currentFrame=0;
    private currentAnimationInd = 0;
    private maxAnimationInd = 0;

    /** Java `(short)` narrowing conversion. */
    private static toShort(value: number): number {
        return (value << 16) >> 16;
    }

    public getMaxAnimationInd(): number {
        return this.maxAnimationInd;
    }
    public setMaxAnimationInd(maxAnimationInd: number): void {
        this.maxAnimationInd = Md2Mesh.toShort(maxAnimationInd);
    }
    public getCurrentAnimationInd(): number {
        return this.currentAnimationInd;
    }
    public setCurrentAnimationInd(currentAnimationInd: number): void {
        // Java int remainder: the sign of the dividend; division by zero throws.
        const divisor = this.maxAnimationInd + 1;
        if (divisor === 0) {
            throw new ArithmeticException("/ by zero");
        }
        this.currentAnimationInd = Md2Mesh.toShort(Md2Mesh.toShort(currentAnimationInd) % divisor);
    }
    public getFrameTimeSeg(): number {
        return this.frameTimeSeg;
    }
    public setFrameTimeSeg(frameTimeSeg: number): void {
        this.frameTimeSeg = Math.fround(frameTimeSeg);
    }
    public getElapsedTimeSeg(): number {
        return this.elapsedTimeSeg;
    }
    public setElapsedTimeSeg(elapsedTimeSeg: number): void {
        this.elapsedTimeSeg = Math.fround(elapsedTimeSeg);
    }
    //    public int getCurrentFrame() {
    //        return currentFrame;
    //    }
    //    public void setCurrentFrame(int currentFrame) {
    //        this.currentFrame = currentFrame % numFrames;
    //    }

    //    public int getCurrentFrameInc() {
    //        if(currentFrame == numFrames)// All the animations.
    //            currentFrame = 0;
    //        else
    //            ++currentFrame;
    //        return currentFrame;
    //    };

    /**
    The triangles of a key frame of the model (without interpolation between
    frames), as a triangle mesh with the positions of the frame.
    @param frame index of the frame, from 0 to `frameVertices.size() - 1`
    @return a new mesh with positions and triangles only, or null if the
    model has no such frame or no triangles
    */
    /// OWN (return): new object; the caller owns it
    public exportToTriangleMesh(frame: number): TriangleMesh | null {
        if (frame < 0 || frame >= this.frameVertices.length || this.triangles === null) {
            return null;
        }
        const vertices = this.frameVertices[frame]!;
        /// OWN: returned to the caller
        const mesh = new TriangleMesh();
        const count = Math.min(this.numTriangles, Math.trunc(this.triangles.length / 2));
        let i: number;
        let j: number;

        mesh.initVertexPositionsArray(Math.trunc(vertices.length / 3));
        const positions = mesh.getVertexPositions()!;
        for (i = 0; i < positions.length; i++) {
            positions[i] = vertices[i]!;
        }
        mesh.initTriangleArrays(count);
        const indexes = mesh.getTriangleIndexes()!;
        for (i = 0; i < count; i++) {
            // triangles[2*i] are the vertex indexes, triangles[2*i+1] the
            // texture coordinate indexes
            for (j = 0; j < 3; j++) {
                indexes[3 * i + j] = this.triangles[2 * i]![j]!;
            }
        }
        return mesh;
    }

    /**
    If frameNames is empty return 0 and 0 in outStartEnd array.
    Java overloads `returnStartEndAnim(short, short[])` and
    `returnStartEndAnim(String, short[])`; the index form reads
    `aniInfos.get(inIndex)`, so an index out of range throws.
    */
    /// BORROW: `outStartEndRef`: valid during the call
    public returnStartEndAnim(inIndex: number, outStartEndRef: Int16Array | number[]): void;
    /**
    If frameNames is empty or inNameAnim is not found, return 0 and 0 in
    in outStartEnd array.
    */
    /// BORROW: `outStartEndRef`: valid during the call
    public returnStartEndAnim(inNameAnim: string, outStartEndRef: Int16Array | number[]): void;
    public returnStartEndAnim(query: number | string, outStartEndRef: Int16Array | number[]): void {
        if (this.frameNames.length === 0) {
            outStartEndRef[0] = 0;
            outStartEndRef[1] = 0;
            return;
        }
        if (this.aniInfos.length === 0) {
            this.fillAniInfo();
        }
        if (typeof query === "number") {
            /// BORROW: result of `Md2Mesh.listGet`; valid in this function
            const infoRef = Md2Mesh.listGet(this.aniInfos, Md2Mesh.toShort(query));
            outStartEndRef[0] = infoRef.getStart();
            outStartEndRef[1] = infoRef.getEnd();
            return;
        }
        /// BORROW: result of `Md2Mesh.getAniInfo`; valid in this function
        const aiRef = this.getAniInfo(query);
        if (aiRef !== null) {
            outStartEndRef[0] = aiRef.getStart();
            outStartEndRef[1] = aiRef.getEnd();
        } else {
            outStartEndRef[0] = 0;
            outStartEndRef[1] = 0;
        }
    }

    public getAnimationName(index: number): string {
        if (this.frameNames.length === 0) {
            return "";
        }
        if (this.aniInfos.length === 0) {
            this.fillAniInfo();
        }
        if (this.aniInfos.length === 0) {
            return "";
        }

        let safeIndex = Md2Mesh.toShort(index);
        if (safeIndex < 0) {
            safeIndex = 0;
        }
        if (safeIndex >= this.aniInfos.length) {
            safeIndex = this.aniInfos.length - 1;
        }
        // fillAniInfo names every entry it adds.
        return this.aniInfos[safeIndex]!.getName() as string;
    }

    /// BORROW (return): `aiRef`
    private getAniInfo(nameAnim: string): _AnimationInfo | null {
        /// BORROW: element of `aniInfos`; valid in this function
        for (const aiRef of this.aniInfos) {
            if (aiRef.getName() === Md2Mesh.javaTrim(nameAnim)) return aiRef;
        }
        return null;
    }

    private fillAniInfo(): void {
        let i: number;
        let pos: number;
        let fName: string;
        let aniInfoT: _AnimationInfo;

        aniInfoT = new _AnimationInfo();
        // aniInfoT.name initially must be different from any frame name,
        // this is guaranteed with a length superior to 16.
        aniInfoT.setName("12345678901234567890");
        for (i = 0; i < this.frameNames.length; i = Md2Mesh.toShort(i + 1)) {
            fName = this.frameNames[i]!;
            fName = Md2Mesh.javaTrim(fName);
            pos = Md2Mesh.toShort(fName.indexOf("\u0000")); // \u0000 = null character.
            if (pos === -1) pos = Md2Mesh.toShort(fName.length);
            fName = fName.substring(0, pos);
            pos--;
            while (pos !== -1 && Md2Mesh.javaIsDigit(fName.charAt(pos))) --pos;
            fName = fName.substring(0, pos + 1);
            if (fName !== aniInfoT.getName()) {
                if (i !== 0) {
                    aniInfoT.setEnd(Md2Mesh.toShort(i - 1));
                    this.aniInfos.push(aniInfoT);
                }
                aniInfoT = new _AnimationInfo();
                aniInfoT.setName(fName);
                aniInfoT.setStart(i);
            }
        }
        // The last animation(needs the 'i' final value).
        aniInfoT.setEnd(Md2Mesh.toShort(i - 1));
        this.aniInfos.push(aniInfoT);
        this.maxAnimationInd = Md2Mesh.toShort(this.aniInfos.length - 1);
    }

    /** Java `String.trim()`: removes the leading and trailing chars <= ' '. */
    private static javaTrim(text: string): string {
        let start = 0;
        let end = text.length;
        while (start < end && text.charCodeAt(start) <= 0x20) start++;
        while (end > start && text.charCodeAt(end - 1) <= 0x20) end--;
        return text.substring(start, end);
    }

    /** Java `Character.isDigit(char)`: Unicode decimal digits. */
    private static javaIsDigit(c: string): boolean {
        return /^\p{Nd}$/u.test(c);
    }

    /** `ArrayList.get` */
    private static listGet<T>(list: T[], index: number): T {
        if (index < 0 || index >= list.length) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for length " + list.length);
        }
        return list[index]!;
    }

    /** Java `float[][]`: every value is a float. */
    public static readonly anorms: number[][] = [
        [Math.fround(-0.525731), Math.fround(0.0), Math.fround(0.850651)],
        [Math.fround(-0.442863), Math.fround(0.238856), Math.fround(0.864188)],
        [Math.fround(-0.295242), Math.fround(0.0), Math.fround(0.955423)],
        [Math.fround(-0.309017), Math.fround(0.5), Math.fround(0.809017)],
        [Math.fround(-0.16246), Math.fround(0.262866), Math.fround(0.951056)],
        [Math.fround(0.0), Math.fround(0.0), Math.fround(1.0)],
        [Math.fround(0.0), Math.fround(0.850651), Math.fround(0.525731)],
        [Math.fround(-0.147621), Math.fround(0.716567), Math.fround(0.681718)],
        [Math.fround(0.147621), Math.fround(0.716567), Math.fround(0.681718)],
        [Math.fround(0.0), Math.fround(0.525731), Math.fround(0.850651)],
        [Math.fround(0.309017), Math.fround(0.5), Math.fround(0.809017)],
        [Math.fround(0.525731), Math.fround(0.0), Math.fround(0.850651)],
        [Math.fround(0.295242), Math.fround(0.0), Math.fround(0.955423)],
        [Math.fround(0.442863), Math.fround(0.238856), Math.fround(0.864188)],
        [Math.fround(0.16246), Math.fround(0.262866), Math.fround(0.951056)],
        [Math.fround(-0.681718), Math.fround(0.147621), Math.fround(0.716567)],
        [Math.fround(-0.809017), Math.fround(0.309017), Math.fround(0.5)],
        [Math.fround(-0.587785), Math.fround(0.425325), Math.fround(0.688191)],
        [Math.fround(-0.850651), Math.fround(0.525731), Math.fround(0.0)],
        [Math.fround(-0.864188), Math.fround(0.442863), Math.fround(0.238856)],
        [Math.fround(-0.716567), Math.fround(0.681718), Math.fround(0.147621)],
        [Math.fround(-0.688191), Math.fround(0.587785), Math.fround(0.425325)],
        [Math.fround(-0.5), Math.fround(0.809017), Math.fround(0.309017)],
        [Math.fround(-0.238856), Math.fround(0.864188), Math.fround(0.442863)],
        [Math.fround(-0.425325), Math.fround(0.688191), Math.fround(0.587785)],
        [Math.fround(-0.716567), Math.fround(0.681718), Math.fround(-0.147621)],
        [Math.fround(-0.5), Math.fround(0.809017), Math.fround(-0.309017)],
        [Math.fround(-0.525731), Math.fround(0.850651), Math.fround(0.0)],
        [Math.fround(0.0), Math.fround(0.850651), Math.fround(-0.525731)],
        [Math.fround(-0.238856), Math.fround(0.864188), Math.fround(-0.442863)],
        [Math.fround(0.0), Math.fround(0.955423), Math.fround(-0.295242)],
        [Math.fround(-0.262866), Math.fround(0.951056), Math.fround(-0.16246)],
        [Math.fround(0.0), Math.fround(1.0), Math.fround(0.0)],
        [Math.fround(0.0), Math.fround(0.955423), Math.fround(0.295242)],
        [Math.fround(-0.262866), Math.fround(0.951056), Math.fround(0.16246)],
        [Math.fround(0.238856), Math.fround(0.864188), Math.fround(0.442863)],
        [Math.fround(0.262866), Math.fround(0.951056), Math.fround(0.16246)],
        [Math.fround(0.5), Math.fround(0.809017), Math.fround(0.309017)],
        [Math.fround(0.238856), Math.fround(0.864188), Math.fround(-0.442863)],
        [Math.fround(0.262866), Math.fround(0.951056), Math.fround(-0.16246)],
        [Math.fround(0.5), Math.fround(0.809017), Math.fround(-0.309017)],
        [Math.fround(0.850651), Math.fround(0.525731), Math.fround(0.0)],
        [Math.fround(0.716567), Math.fround(0.681718), Math.fround(0.147621)],
        [Math.fround(0.716567), Math.fround(0.681718), Math.fround(-0.147621)],
        [Math.fround(0.525731), Math.fround(0.850651), Math.fround(0.0)],
        [Math.fround(0.425325), Math.fround(0.688191), Math.fround(0.587785)],
        [Math.fround(0.864188), Math.fround(0.442863), Math.fround(0.238856)],
        [Math.fround(0.688191), Math.fround(0.587785), Math.fround(0.425325)],
        [Math.fround(0.809017), Math.fround(0.309017), Math.fround(0.5)],
        [Math.fround(0.681718), Math.fround(0.147621), Math.fround(0.716567)],
        [Math.fround(0.587785), Math.fround(0.425325), Math.fround(0.688191)],
        [Math.fround(0.955423), Math.fround(0.295242), Math.fround(0.0)],
        [Math.fround(1.0), Math.fround(0.0), Math.fround(0.0)],
        [Math.fround(0.951056), Math.fround(0.16246), Math.fround(0.262866)],
        [Math.fround(0.850651), Math.fround(-0.525731), Math.fround(0.0)],
        [Math.fround(0.955423), Math.fround(-0.295242), Math.fround(0.0)],
        [Math.fround(0.864188), Math.fround(-0.442863), Math.fround(0.238856)],
        [Math.fround(0.951056), Math.fround(-0.16246), Math.fround(0.262866)],
        [Math.fround(0.809017), Math.fround(-0.309017), Math.fround(0.5)],
        [Math.fround(0.681718), Math.fround(-0.147621), Math.fround(0.716567)],
        [Math.fround(0.850651), Math.fround(0.0), Math.fround(0.525731)],
        [Math.fround(0.864188), Math.fround(0.442863), Math.fround(-0.238856)],
        [Math.fround(0.809017), Math.fround(0.309017), Math.fround(-0.5)],
        [Math.fround(0.951056), Math.fround(0.16246), Math.fround(-0.262866)],
        [Math.fround(0.525731), Math.fround(0.0), Math.fround(-0.850651)],
        [Math.fround(0.681718), Math.fround(0.147621), Math.fround(-0.716567)],
        [Math.fround(0.681718), Math.fround(-0.147621), Math.fround(-0.716567)],
        [Math.fround(0.850651), Math.fround(0.0), Math.fround(-0.525731)],
        [Math.fround(0.809017), Math.fround(-0.309017), Math.fround(-0.5)],
        [Math.fround(0.864188), Math.fround(-0.442863), Math.fround(-0.238856)],
        [Math.fround(0.951056), Math.fround(-0.16246), Math.fround(-0.262866)],
        [Math.fround(0.147621), Math.fround(0.716567), Math.fround(-0.681718)],
        [Math.fround(0.309017), Math.fround(0.5), Math.fround(-0.809017)],
        [Math.fround(0.425325), Math.fround(0.688191), Math.fround(-0.587785)],
        [Math.fround(0.442863), Math.fround(0.238856), Math.fround(-0.864188)],
        [Math.fround(0.587785), Math.fround(0.425325), Math.fround(-0.688191)],
        [Math.fround(0.688191), Math.fround(0.587785), Math.fround(-0.425325)],
        [Math.fround(-0.147621), Math.fround(0.716567), Math.fround(-0.681718)],
        [Math.fround(-0.309017), Math.fround(0.5), Math.fround(-0.809017)],
        [Math.fround(0.0), Math.fround(0.525731), Math.fround(-0.850651)],
        [Math.fround(-0.525731), Math.fround(0.0), Math.fround(-0.850651)],
        [Math.fround(-0.442863), Math.fround(0.238856), Math.fround(-0.864188)],
        [Math.fround(-0.295242), Math.fround(0.0), Math.fround(-0.955423)],
        [Math.fround(-0.16246), Math.fround(0.262866), Math.fround(-0.951056)],
        [Math.fround(0.0), Math.fround(0.0), Math.fround(-1.0)],
        [Math.fround(0.295242), Math.fround(0.0), Math.fround(-0.955423)],
        [Math.fround(0.16246), Math.fround(0.262866), Math.fround(-0.951056)],
        [Math.fround(-0.442863), Math.fround(-0.238856), Math.fround(-0.864188)],
        [Math.fround(-0.309017), Math.fround(-0.5), Math.fround(-0.809017)],
        [Math.fround(-0.16246), Math.fround(-0.262866), Math.fround(-0.951056)],
        [Math.fround(0.0), Math.fround(-0.850651), Math.fround(-0.525731)],
        [Math.fround(-0.147621), Math.fround(-0.716567), Math.fround(-0.681718)],
        [Math.fround(0.147621), Math.fround(-0.716567), Math.fround(-0.681718)],
        [Math.fround(0.0), Math.fround(-0.525731), Math.fround(-0.850651)],
        [Math.fround(0.309017), Math.fround(-0.5), Math.fround(-0.809017)],
        [Math.fround(0.442863), Math.fround(-0.238856), Math.fround(-0.864188)],
        [Math.fround(0.16246), Math.fround(-0.262866), Math.fround(-0.951056)],
        [Math.fround(0.238856), Math.fround(-0.864188), Math.fround(-0.442863)],
        [Math.fround(0.5), Math.fround(-0.809017), Math.fround(-0.309017)],
        [Math.fround(0.425325), Math.fround(-0.688191), Math.fround(-0.587785)],
        [Math.fround(0.716567), Math.fround(-0.681718), Math.fround(-0.147621)],
        [Math.fround(0.688191), Math.fround(-0.587785), Math.fround(-0.425325)],
        [Math.fround(0.587785), Math.fround(-0.425325), Math.fround(-0.688191)],
        [Math.fround(0.0), Math.fround(-0.955423), Math.fround(-0.295242)],
        [Math.fround(0.0), Math.fround(-1.0), Math.fround(0.0)],
        [Math.fround(0.262866), Math.fround(-0.951056), Math.fround(-0.16246)],
        [Math.fround(0.0), Math.fround(-0.850651), Math.fround(0.525731)],
        [Math.fround(0.0), Math.fround(-0.955423), Math.fround(0.295242)],
        [Math.fround(0.238856), Math.fround(-0.864188), Math.fround(0.442863)],
        [Math.fround(0.262866), Math.fround(-0.951056), Math.fround(0.16246)],
        [Math.fround(0.5), Math.fround(-0.809017), Math.fround(0.309017)],
        [Math.fround(0.716567), Math.fround(-0.681718), Math.fround(0.147621)],
        [Math.fround(0.525731), Math.fround(-0.850651), Math.fround(0.0)],
        [Math.fround(-0.238856), Math.fround(-0.864188), Math.fround(-0.442863)],
        [Math.fround(-0.5), Math.fround(-0.809017), Math.fround(-0.309017)],
        [Math.fround(-0.262866), Math.fround(-0.951056), Math.fround(-0.16246)],
        [Math.fround(-0.850651), Math.fround(-0.525731), Math.fround(0.0)],
        [Math.fround(-0.716567), Math.fround(-0.681718), Math.fround(-0.147621)],
        [Math.fround(-0.716567), Math.fround(-0.681718), Math.fround(0.147621)],
        [Math.fround(-0.525731), Math.fround(-0.850651), Math.fround(0.0)],
        [Math.fround(-0.5), Math.fround(-0.809017), Math.fround(0.309017)],
        [Math.fround(-0.238856), Math.fround(-0.864188), Math.fround(0.442863)],
        [Math.fround(-0.262866), Math.fround(-0.951056), Math.fround(0.16246)],
        [Math.fround(-0.864188), Math.fround(-0.442863), Math.fround(0.238856)],
        [Math.fround(-0.809017), Math.fround(-0.309017), Math.fround(0.5)],
        [Math.fround(-0.688191), Math.fround(-0.587785), Math.fround(0.425325)],
        [Math.fround(-0.681718), Math.fround(-0.147621), Math.fround(0.716567)],
        [Math.fround(-0.442863), Math.fround(-0.238856), Math.fround(0.864188)],
        [Math.fround(-0.587785), Math.fround(-0.425325), Math.fround(0.688191)],
        [Math.fround(-0.309017), Math.fround(-0.5), Math.fround(0.809017)],
        [Math.fround(-0.147621), Math.fround(-0.716567), Math.fround(0.681718)],
        [Math.fround(-0.425325), Math.fround(-0.688191), Math.fround(0.587785)],
        [Math.fround(-0.16246), Math.fround(-0.262866), Math.fround(0.951056)],
        [Math.fround(0.442863), Math.fround(-0.238856), Math.fround(0.864188)],
        [Math.fround(0.16246), Math.fround(-0.262866), Math.fround(0.951056)],
        [Math.fround(0.309017), Math.fround(-0.5), Math.fround(0.809017)],
        [Math.fround(0.147621), Math.fround(-0.716567), Math.fround(0.681718)],
        [Math.fround(0.0), Math.fround(-0.525731), Math.fround(0.850651)],
        [Math.fround(0.425325), Math.fround(-0.688191), Math.fround(0.587785)],
        [Math.fround(0.587785), Math.fround(-0.425325), Math.fround(0.688191)],
        [Math.fround(0.688191), Math.fround(-0.587785), Math.fround(0.425325)],
        [Math.fround(-0.955423), Math.fround(0.295242), Math.fround(0.0)],
        [Math.fround(-0.951056), Math.fround(0.16246), Math.fround(0.262866)],
        [Math.fround(-1.0), Math.fround(0.0), Math.fround(0.0)],
        [Math.fround(-0.850651), Math.fround(0.0), Math.fround(0.525731)],
        [Math.fround(-0.955423), Math.fround(-0.295242), Math.fround(0.0)],
        [Math.fround(-0.951056), Math.fround(-0.16246), Math.fround(0.262866)],
        [Math.fround(-0.864188), Math.fround(0.442863), Math.fround(-0.238856)],
        [Math.fround(-0.951056), Math.fround(0.16246), Math.fround(-0.262866)],
        [Math.fround(-0.809017), Math.fround(0.309017), Math.fround(-0.5)],
        [Math.fround(-0.864188), Math.fround(-0.442863), Math.fround(-0.238856)],
        [Math.fround(-0.951056), Math.fround(-0.16246), Math.fround(-0.262866)],
        [Math.fround(-0.809017), Math.fround(-0.309017), Math.fround(-0.5)],
        [Math.fround(-0.681718), Math.fround(0.147621), Math.fround(-0.716567)],
        [Math.fround(-0.681718), Math.fround(-0.147621), Math.fround(-0.716567)],
        [Math.fround(-0.850651), Math.fround(0.0), Math.fround(-0.525731)],
        [Math.fround(-0.688191), Math.fround(0.587785), Math.fround(-0.425325)],
        [Math.fround(-0.587785), Math.fround(0.425325), Math.fround(-0.688191)],
        [Math.fround(-0.425325), Math.fround(0.688191), Math.fround(-0.587785)],
        [Math.fround(-0.425325), Math.fround(-0.688191), Math.fround(-0.587785)],
        [Math.fround(-0.587785), Math.fround(-0.425325), Math.fround(-0.688191)],
        [Math.fround(-0.688191), Math.fround(-0.587785), Math.fround(-0.425325)],
    ];

    public getIdent(): number {
        return this.ident;
    }

    public setIdent(value: number): void {
        this.ident = value;
    }

    public getVersion(): number {
        return this.version;
    }

    public setVersion(value: number): void {
        this.version = value;
    }

    public getSkinWidth(): number {
        return this.skinWidth;
    }

    public setSkinWidth(value: number): void {
        this.skinWidth = value;
    }

    public getSkinHeight(): number {
        return this.skinHeight;
    }

    public setSkinHeight(value: number): void {
        this.skinHeight = value;
    }

    public getFrameSize(): number {
        return this.frameSize;
    }

    public setFrameSize(value: number): void {
        this.frameSize = value;
    }

    public getNumSkins(): number {
        return this.numSkins;
    }

    public setNumSkins(value: number): void {
        this.numSkins = value;
    }

    public getNumVertices(): number {
        return this.numVertices;
    }

    public setNumVertices(value: number): void {
        this.numVertices = value;
    }

    public getNumTexCoords(): number {
        return this.numTexCoords;
    }

    public setNumTexCoords(value: number): void {
        this.numTexCoords = value;
    }

    public getNumTriangles(): number {
        return this.numTriangles;
    }

    public setNumTriangles(value: number): void {
        this.numTriangles = value;
    }

    public getNumGlCommands(): number {
        return this.numGlCommands;
    }

    public setNumGlCommands(value: number): void {
        this.numGlCommands = value;
    }

    public getNumFrames(): number {
        return this.numFrames;
    }

    public setNumFrames(value: number): void {
        this.numFrames = value;
    }

    public getOffsetSkins(): number {
        return this.offsetSkins;
    }

    public setOffsetSkins(value: number): void {
        this.offsetSkins = value;
    }

    public getOffsetTexCoords(): number {
        return this.offsetTexCoords;
    }

    public setOffsetTexCoords(value: number): void {
        this.offsetTexCoords = value;
    }

    public getOffsetTriangles(): number {
        return this.offsetTriangles;
    }

    public setOffsetTriangles(value: number): void {
        this.offsetTriangles = value;
    }

    public getOffsetFrames(): number {
        return this.offsetFrames;
    }

    public setOffsetFrames(value: number): void {
        this.offsetFrames = value;
    }

    public getOffsetGlCommands(): number {
        return this.offsetGlCommands;
    }

    public setOffsetGlCommands(value: number): void {
        this.offsetGlCommands = value;
    }

    public getOffsetEnd(): number {
        return this.offsetEnd;
    }

    public setOffsetEnd(value: number): void {
        this.offsetEnd = value;
    }

    public getSkinNames(): string[] {
        return this.skinNames;
    }

    public getSkins(): Image[] | null {
        return this.skins;
    }

    public setSkins(value: Image[] | null): void {
        this.skins = value;
    }

    public getFrameNames(): string[] {
        return this.frameNames;
    }

    public getFrameVertices(): Float32Array[] {
        return this.frameVertices;
    }

    public getFrameNormalIndices(): Int16Array[] {
        return this.frameNormalIndices;
    }

    public getGlCmdTexCoordsStrip(): Float32Array[] {
        return this.glCmdTexCoordsStrip;
    }

    public getGlCmdVertIndexStrip(): Int32Array[] {
        return this.glCmdVertIndexStrip;
    }

    public getGlCmdTexCoordsFan(): Float32Array[] {
        return this.glCmdTexCoordsFan;
    }

    public getGlCmdVertIndexFan(): Int32Array[] {
        return this.glCmdVertIndexFan;
    }

    public getGlCmdIsStrip(): boolean[] {
        return this.glCmdIsStrip;
    }

    public getTexCoords(): Float32Array | null {
        return this.texCoords;
    }

    public setTexCoords(value: Float32Array | null): void {
        this.texCoords = value;
    }

    public getTriangles(): number[][] | null {
        return this.triangles;
    }

    public setTriangles(value: number[][] | null): void {
        this.triangles = value;
    }
}
