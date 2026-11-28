import { BufferedReader } from "@vitral/base/java/io/BufferedReader";
import { InputStreamReader } from "@vitral/base/java/io/InputStreamReader";
import { StreamTokenizer } from "@vitral/base/java/io/StreamTokenizer";
import { Double } from "@vitral/base/java/lang/Double";
import { Integer } from "@vitral/base/java/lang/Integer";
import { platformPrintln } from "@vitral/base/java/lang/_PlatformConsole";
import type { ArrayList } from "@vitral/base/java/util/ArrayList";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { ArrayListOfDoubles } from "@vitral/base/vsdk/toolkit/common/dataStructures/ArrayListOfDoubles";
import { ArrayListOfInts } from "@vitral/base/vsdk/toolkit/common/dataStructures/ArrayListOfInts";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Matrix4x4d";
import type { Geometry } from "@vitral/base/vsdk/toolkit/environment/geometry/Geometry";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { SimpleMaterial } from "@vitral/base/vsdk/toolkit/environment/material/SimpleMaterial";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { FileReader } from "../../../../java/io/FileReader.js";
import { GZIPInputStream } from "../../../../java/util/zip/GZIPInputStream.js";
import { PersistenceElement } from "../PersistenceElement.js";

const QUOTE = 0x22; // '"'

/**
Port of `vsdk.toolkit.io.geometry.ReaderVrml`, the reader of VRML 2.0
`IndexedFaceSet` shapes, plain or gzipped. Java's light, background and
camera lists travel through the group handlers without being used; they are
not passed here. Every handler of Java inspects a delimiter token by the
eighth character of `StreamTokenizer.toString()` (`Token['{'], line n`);
`delimiterOf` is that shared expression.
*/
export class ReaderVrml extends PersistenceElement {
    private static processHeader(inSceneFileFd: File): BufferedReader | null {
        let br: BufferedReader;

        //-----------------------------------------------------------------
        let fis = new FileInputStream(inSceneFileFd);
        let magic: Uint8Array;
        magic = new Uint8Array(1);
        PersistenceElement.readBytes(fis, magic);
        if (magic[0] !== 0x23 /* '#' */) {
            // Trying to process file as gzipped wrl
            fis.close();
            try {
                fis = new FileInputStream(inSceneFileFd);
                const gis = new GZIPInputStream(fis);
                PersistenceElement.readBytes(gis, magic);
                if (magic[0] !== 0x23 /* '#' */) {
                    return null;
                }
                br = new BufferedReader(new InputStreamReader(gis));
                return br;
            } catch {
                platformPrintln(
                    inSceneFileFd.getAbsolutePath().toCString() + "*** - ERROR: Wrong format (not a gzipped file)!",
                );
                return null;
            }
        }
        fis.close();

        //-----------------------------------------------------------------
        br = new BufferedReader(new FileReader(inSceneFileFd));
        return br;
    }

    /**
    The delimiter a non-word token carries: `report.charAt(7)` of
    `parser.toString()` when the report has at least 8 characters, null
    otherwise, and null for a quoted string (`parser.ttype == '"'`).
    */
    private static delimiterOf(parser: StreamTokenizer): string | null {
        if (parser.ttype !== QUOTE) {
            // Only supposed to contain '{' or '}'
            let report: string;
            report = parser.toString();
            if (report.length >= 8) {
                return report.charAt(7);
            }
        }
        return null;
    }

    /** `parser.nextToken()`, or null where Java catches its exception. */
    private static nextTokenOrNull(parser: StreamTokenizer): number | null {
        try {
            return parser.nextToken();
        } catch {
            return null;
        }
    }

    private static sval(parser: StreamTokenizer): string {
        return parser.sval!;
    }

    private static skipGroup(parser: StreamTokenizer): void {
        let tokenType: number | null;
        let level = 0;

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    break;
                default: {
                    const content = ReaderVrml.delimiterOf(parser);
                    if (content === "{") {
                        level++;
                    } else if (content === "}") {
                        level--;
                    }
                    break;
                }
            }
            if (level === 0) {
                return;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);
    }

    private static readVertexPositions(parser: StreamTokenizer, mesh: TriangleMesh): boolean {
        //-----------------------------------------------------------------
        let tokenType: number | null;
        let level = 0;
        let inside = false;
        const vals = new ArrayListOfDoubles(100000);

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderVrml.sval(parser).toLowerCase() === "point") {
                        inside = true;
                    } else if (inside) {
                        let val: number;
                        try {
                            val = Double.parseDouble(ReaderVrml.sval(parser));
                        } catch {
                            platformPrintln(
                                'Parse error trying to read double at readVertexPositions, number expected, recieved "' +
                                    parser.sval +
                                    '".',
                            );
                            return false;
                        }
                        vals.add(val);
                    }
                    break;
                default: {
                    const content = ReaderVrml.delimiterOf(parser);
                    if (content === "{") {
                        level++;
                    } else if (content === "}") {
                        level--;
                    }
                    break;
                }
            }
            if (level === 0 && inside) {
                break;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);

        //-----------------------------------------------------------------
        let i: number;
        let v: Float64Array;
        mesh.initVertexPositionsArray(vals.size());
        v = mesh.getVertexPositions()!;
        for (i = 0; i < vals.size(); i++) {
            v[i] = vals.get(i);
        }
        return true;
    }

    private static readVertexColors(parser: StreamTokenizer, mesh: TriangleMesh): boolean {
        //-----------------------------------------------------------------
        let tokenType: number | null;
        let level = 0;
        let i = 0;
        let inside = false;
        const vals = new ArrayListOfDoubles(100000);

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderVrml.sval(parser).toLowerCase() === "color" && i > 1) {
                        inside = true;
                    } else if (inside && ReaderVrml.sval(parser).charAt(0) === "e") {
                        // Exponent!
                    } else if (inside) {
                        let val: number;
                        try {
                            val = Double.parseDouble(ReaderVrml.sval(parser));
                        } catch {
                            platformPrintln(
                                'Parse error trying to read double at readVertexColors, number expected, recieved "' +
                                    parser.sval +
                                    '".',
                            );
                            return false;
                        }
                        vals.add(val);
                    }
                    break;
                default: {
                    const content = ReaderVrml.delimiterOf(parser);
                    if (content === "{") {
                        level++;
                    } else if (content === "}") {
                        level--;
                    }
                    break;
                }
            }
            if (level === 0 && inside) {
                break;
            }
            i++;
        } while (tokenType !== StreamTokenizer.TT_EOF);

        //-----------------------------------------------------------------
        mesh.initVertexColorsArray();
        let c: Float64Array;
        c = mesh.getVertexColors()!;
        for (i = 0; i < vals.size() && i < c.length; i++) {
            c[i] = vals.get(i);
        }
        return true;
    }

    private static readPolygons(parser: StreamTokenizer, mesh: TriangleMesh): boolean {
        //-----------------------------------------------------------------
        let tokenType: number | null;
        let level = 0;
        const inside = false;
        const vals = new ArrayListOfInts(100000);

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD: {
                    let val: number;
                    try {
                        val = Integer.parseInt(ReaderVrml.sval(parser));
                    } catch {
                        platformPrintln(
                            'Parse error trying to read integer at readPolygons, number expected, recieved "' +
                                parser.sval +
                                '".',
                        );
                        return false;
                    }
                    vals.add(val);
                    break;
                }
                default: {
                    const content = ReaderVrml.delimiterOf(parser);
                    if (content === "[") {
                        level++;
                    } else if (content === "]") {
                        level--;
                    }
                    break;
                }
            }
            if (level === 0 && inside) {
                break;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);

        //-----------------------------------------------------------------
        let i: number;
        let n: number;
        let triangleCount: number;
        let index: number;

        for (i = 0, n = 0, triangleCount = 0; i < vals.size(); i++) {
            index = vals.get(i);
            if (index === -1) {
                if (n >= 3) {
                    triangleCount += n - 2;
                }
                n = 0;
            } else {
                n++;
            }
        }

        let t: Int32Array;
        let p0 = 0;
        let p1 = 0;
        let p2: number;
        let j: number;
        let k: number;
        let tindex: number;

        mesh.initTriangleArrays(triangleCount);
        t = mesh.getTriangleIndexes()!;

        for (i = 0, n = 0, tindex = 0; i < vals.size(); i++) {
            index = vals.get(i);
            if (index === -1) {
                for (j = n, k = 0; n >= 3 && j > 0; j--, k++) {
                    index = vals.get(i - j);
                    if (k === 0) {
                        p0 = index;
                    } else if (k === 1) {
                        p1 = index;
                    } else {
                        p2 = index;
                        // Add a triangle over <p0, p1, p2>
                        t[3 * tindex + 0] = p0;
                        t[3 * tindex + 1] = p1;
                        t[3 * tindex + 2] = p2;
                        tindex++;
                        //
                        p1 = index;
                    }
                }
                n = 0;
            } else {
                n++;
            }
        }
        return true;
    }

    private static processTransformationChildren(
        parser: StreamTokenizer,
        simpleBodiesArray: ArrayList<SimpleBody>,
        M: Matrix4x4d,
    ): void {
        let tokenType: number | null;
        let level = 0;

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    ReaderVrml.processGroup(parser, simpleBodiesArray, M);
                    break;
                default: {
                    const content = ReaderVrml.delimiterOf(parser);
                    if (content === "[") {
                        level++;
                    } else if (content === "]") {
                        level--;
                    }
                    break;
                }
            }
            if (level === 0) {
                return;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);
    }

    private static processRotation(parser: StreamTokenizer): Matrix4x4d | null {
        let R = new Matrix4x4d();
        let i = 0;
        let vals: number[];
        vals = [0, 0, 0, 0];
        let tokenType: number | null;

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                return R;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD: {
                    let val: number;
                    try {
                        val = Double.parseDouble(ReaderVrml.sval(parser));
                    } catch {
                        platformPrintln(
                            'Parse error trying to read double at processRotation, number expected, recieved "' +
                                parser.sval +
                                '".',
                        );
                        return null;
                    }
                    vals[i] = val;
                    break;
                }
                default:
                    return R;
            }
            i++;
        } while (tokenType !== StreamTokenizer.TT_EOF && i <= 3);
        R = R.axisRotation(vals[3]!, vals[0]!, vals[1]!, vals[2]!);
        return R;
    }

    private static processTransformGroup(
        parser: StreamTokenizer,
        simpleBodiesArray: ArrayList<SimpleBody>,
        M: Matrix4x4d,
    ): void {
        let tokenType: number | null;
        let level = 0;

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderVrml.sval(parser) === "rotation") {
                        let R: Matrix4x4d | null;
                        R = ReaderVrml.processRotation(parser);
                        if (R === null) {
                            return;
                        }
                        M = M.multiply(R);
                    } else if (ReaderVrml.sval(parser) === "children") {
                        ReaderVrml.processTransformationChildren(parser, simpleBodiesArray, M);
                    }
                    break;
                default: {
                    const content = ReaderVrml.delimiterOf(parser);
                    if (content === "{") {
                        level++;
                    } else if (content === "}") {
                        level--;
                    }
                    break;
                }
            }
            if (level === 0) {
                return;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);
    }

    private static readBoolean(parser: StreamTokenizer): boolean {
        let tokenType: number | null;
        let val = false;

        tokenType = ReaderVrml.nextTokenOrNull(parser);
        if (tokenType === null) {
            return false;
        }

        switch (tokenType) {
            case StreamTokenizer.TT_EOL:
                break;
            case StreamTokenizer.TT_EOF:
                break;
            case StreamTokenizer.TT_WORD:
                if (ReaderVrml.sval(parser).toLowerCase() === "true") {
                    val = true;
                }
                break;
            default:
                return false;
        }
        return val;
    }

    private static defaultMaterial(): SimpleMaterial {
        let m = new SimpleMaterial();
        m = m.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        m = m.withDiffuse(new ColorRgb(0.5, 0.9, 0.5));
        m = m.withSpecular(new ColorRgb(1, 1, 1));
        m = m.withDoubleSided(false);
        return m;
    }

    private static processIndexedFaceGroup(parser: StreamTokenizer): TriangleMesh | null {
        let tokenType: number | null;
        let level = 0;
        let mesh: TriangleMesh;

        mesh = new TriangleMesh();

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderVrml.sval(parser) === "solid") {
                        // Value ignored!
                        ReaderVrml.readBoolean(parser);
                    }
                    if (ReaderVrml.sval(parser) === "colorPerVertex") {
                        // Value ignored!
                        ReaderVrml.readBoolean(parser);
                    } else if (ReaderVrml.sval(parser) === "coord") {
                        if (!ReaderVrml.readVertexPositions(parser, mesh)) {
                            return null;
                        }
                    } else if (ReaderVrml.sval(parser) === "color") {
                        if (!ReaderVrml.readVertexColors(parser, mesh)) {
                            return null;
                        }
                    } else if (ReaderVrml.sval(parser) === "coordIndex") {
                        if (!ReaderVrml.readPolygons(parser, mesh)) {
                            return null;
                        }
                    } else {
                        ReaderVrml.skipGroup(parser);
                    }
                    break;
                default: {
                    const content = ReaderVrml.delimiterOf(parser);
                    if (content === "{") {
                        level++;
                    } else if (content === "}") {
                        level--;
                    }
                    break;
                }
            }
            if (level === 0) {
                break;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);

        //-----------------------------------------------------------------
        return mesh;
    }

    private static processGeometryGroup(parser: StreamTokenizer): Geometry | null {
        let tokenType: number | null;
        let level = 0;
        let g: Geometry | null = null;

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderVrml.sval(parser) === "IndexedFaceSet") {
                        g = ReaderVrml.processIndexedFaceGroup(parser);
                    } else {
                        ReaderVrml.skipGroup(parser);
                    }
                    break;
                default: {
                    const content = ReaderVrml.delimiterOf(parser);
                    if (content === "{") {
                        level++;
                    } else if (content === "}") {
                        level--;
                    }
                    break;
                }
            }
            if (level === 0) {
                break;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);

        //-----------------------------------------------------------------
        return g;
    }

    private static processShapeGroup(
        parser: StreamTokenizer,
        simpleBodiesArray: ArrayList<SimpleBody>,
        M: Matrix4x4d,
    ): void {
        let tokenType: number | null;
        let level = 0;
        let thing: SimpleBody;
        let R = new Matrix4x4d(M);
        const position = M.extractTranslation();
        let g: Geometry | null = null;

        R = R.withoutTranslation();

        thing = new SimpleBody();
        thing.setPosition(position);
        thing.setRotation(R);
        thing.setRotationInverse(R.inverse());
        thing.setMaterial(ReaderVrml.defaultMaterial());

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderVrml.sval(parser) === "geometry") {
                        g = ReaderVrml.processGeometryGroup(parser);
                    } else {
                        ReaderVrml.processGroup(parser, simpleBodiesArray, M);
                    }
                    break;
                default: {
                    const content = ReaderVrml.delimiterOf(parser);
                    if (content === "{") {
                        level++;
                    } else if (content === "}") {
                        level--;
                    }
                    break;
                }
            }
            if (level === 0) {
                break;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);

        //-----------------------------------------------------------------
        if (g !== null) {
            thing.setGeometry(g);
            simpleBodiesArray.add(thing);
        }
    }

    private static processGroup(
        parser: StreamTokenizer,
        simpleBodiesArray: ArrayList<SimpleBody>,
        M: Matrix4x4d,
    ): void {
        if (ReaderVrml.sval(parser) === "WorldInfo") {
            ReaderVrml.skipGroup(parser);
        } else if (ReaderVrml.sval(parser) === "Transform") {
            ReaderVrml.processTransformGroup(parser, simpleBodiesArray, M);
        } else if (ReaderVrml.sval(parser) === "Shape") {
            ReaderVrml.processShapeGroup(parser, simpleBodiesArray, M);
        } else {
            ReaderVrml.skipGroup(parser);
        }
    }

    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        let br: BufferedReader | null;

        br = ReaderVrml.processHeader(inSceneFileFd);
        if (br === null) {
            return;
        }

        //-----------------------------------------------------------------
        let simpleBodiesArray: ArrayList<SimpleBody>;

        simpleBodiesArray = inoutSimpleScene.getSimpleBodies();

        //-----------------------------------------------------------------
        const parser = new StreamTokenizer(br);
        const ch = (c: string): number => c.charCodeAt(0);

        parser.resetSyntax();
        parser.eolIsSignificant(true);
        parser.slashSlashComments(false);
        parser.slashStarComments(false);
        parser.commentChar(ch("#"));
        parser.quoteChar(ch('"'));
        parser.whitespaceChars(ch(" "), ch(" "));
        parser.whitespaceChars(ch(","), ch(","));
        parser.whitespaceChars(ch("\t"), ch("\t"));
        parser.whitespaceChars(ch("\n"), ch("\n"));
        parser.whitespaceChars(ch("\r"), ch("\r"));
        parser.wordChars(ch("A"), ch("Z"));
        parser.wordChars(ch("a"), ch("z"));
        parser.wordChars(ch("0"), ch("9"));
        for (const c of "&()-_./!$%'*+:;<=>?@|\\~") {
            parser.wordChars(ch(c), ch(c));
        }
        parser.wordChars(169, 169); // Copyright
        parser.wordChars(ch("`"), ch("`"));
        // Note that following delimiters are outsiders: '{', '}', '[', ']'.
        // Important: do not use parsenumbers, as this functionality doesn't
        // recognize numbers in scientific notation (with exponents)
        //parser.parseNumbers();

        let tokenType: number | null;
        let level = 0;

        do {
            tokenType = ReaderVrml.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD: {
                    let M: Matrix4x4d;
                    M = new Matrix4x4d();
                    ReaderVrml.processGroup(parser, simpleBodiesArray, M);
                    break;
                }
                default:
                    if (parser.ttype === QUOTE) {
                        //System.out.println("STRING " + parser.sval);
                    } else {
                        const content = ReaderVrml.delimiterOf(parser);
                        if (content === "{") {
                            //System.out.println("{ MARK");
                            level++;
                        } else if (content === "}") {
                            //System.out.println("} MARK");
                            level--;
                        } else {
                            // Nothing is done, as this is and unknown token,
                            // posibly corresponding to an empty token (i.e.
                            // a comment line with no real information)
                        }
                    }
                    break;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);
        void level;
    }
}
