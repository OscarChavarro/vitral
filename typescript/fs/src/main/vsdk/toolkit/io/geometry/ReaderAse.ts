import { BufferedReader } from "@vitral/base/java/io/BufferedReader";
import { StreamTokenizer } from "@vitral/base/java/io/StreamTokenizer";
import { Double } from "@vitral/base/java/lang/Double";
import { Integer } from "@vitral/base/java/lang/Integer";
import { NullPointerException } from "@vitral/base/java/lang/NullPointerException";
import type { Throwable } from "@vitral/base/java/lang/Throwable";
import { platformPrint, platformPrintln } from "@vitral/base/java/lang/_PlatformConsole";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Collections } from "@vitral/base/java/util/Collections";
import { IntegerKeyHashMap } from "@vitral/base/java/util/IntegerKeyHashMap";
import { StringTokenizer } from "@vitral/base/java/util/StringTokenizer";
import { VSDKFatalException } from "@vitral/base/vsdk/toolkit/common/VSDKFatalException";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { ArrayListOfDoubles } from "@vitral/base/vsdk/toolkit/common/dataStructures/ArrayListOfDoubles";
import { ArrayListOfInts } from "@vitral/base/vsdk/toolkit/common/dataStructures/ArrayListOfInts";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Matrix4x4d";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import type { Geometry } from "@vitral/base/vsdk/toolkit/environment/geometry/Geometry";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { TriangleMeshGroup } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup";
import { SimpleMaterial } from "@vitral/base/vsdk/toolkit/environment/material/SimpleMaterial";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { File } from "../../../../java/io/File.js";
import { FileReader } from "../../../../java/io/FileReader.js";
import { PersistenceElement } from "../PersistenceElement.js";

const QUOTE = 0x22; // '"'

/** Java's package-private `_ReaderAseTriangleCache`, ordered by material id. */
export class _ReaderAseTriangleCache extends PersistenceElement {
    public point0: number;
    public point1: number;
    public point2: number;
    public materialId: number;

    public constructor(point0: number, point1: number, point2: number, materialId: number) {
        super();
        this.point0 = point0;
        this.point1 = point1;
        this.point2 = point2;
        this.materialId = materialId;
    }

    public compareTo(other: _ReaderAseTriangleCache): number {
        if (this.materialId > other.materialId) {
            return 1;
        } else if (this.materialId < other.materialId) {
            return -1;
        }
        return 0;
    }
}

/** Java's package-private `_ReaderAseMeshCache`: the triangles of one smoothing group. */
export class _ReaderAseMeshCache extends PersistenceElement {
    public triangles: ArrayList<_ReaderAseTriangleCache>;

    public constructor() {
        super();
        this.triangles = new ArrayList<_ReaderAseTriangleCache>();
    }

    public addTriangle(p0: number, p1: number, p2: number, materialId: number): void {
        let elem: _ReaderAseTriangleCache;
        elem = new _ReaderAseTriangleCache(p0, p1, p2, materialId);
        this.triangles.add(elem);
    }

    public sort(): void {
        Collections.sort(this.triangles);
    }

    public exportToMesh(vertexData: ArrayListOfDoubles, vertexMap: Int32Array): TriangleMesh {
        let i: number;
        let mesh: TriangleMesh;

        mesh = new TriangleMesh();

        for (i = 0; i < vertexMap.length; i++) {
            vertexMap[i] = -1;
        }

        let elem: _ReaderAseTriangleCache;
        const n = vertexMap.length;
        let count = 0;
        const outside = (e: _ReaderAseTriangleCache): boolean =>
            e.point0 < 0 || e.point0 >= n || e.point1 < 0 || e.point1 >= n || e.point2 < 0 || e.point2 >= n;

        for (i = 0; i < this.triangles.size(); i++) {
            elem = this.triangles.get(i);
            if (outside(elem)) {
                continue;
            }
            if (vertexMap[elem.point0]! < 0) {
                vertexMap[elem.point0] = count;
                count++;
            }
            if (vertexMap[elem.point1]! < 0) {
                vertexMap[elem.point1] = count;
                count++;
            }
            if (vertexMap[elem.point2]! < 0) {
                vertexMap[elem.point2] = count;
                count++;
            }
        }

        mesh.initVertexPositionsArray(count);
        let v: Float64Array;
        v = mesh.getVertexPositions()!;
        let j: number;
        for (i = 0; i < n; i++) {
            if (vertexMap[i]! >= 0) {
                j = vertexMap[i]!;
                v[3 * j + 0] = vertexData.get(3 * i + 0) / 100.0;
                v[3 * j + 1] = vertexData.get(3 * i + 1) / 100.0;
                v[3 * j + 2] = vertexData.get(3 * i + 2) / 100.0;
            }
        }

        let t: Int32Array;
        mesh.initTriangleArrays(this.triangles.size());
        t = mesh.getTriangleIndexes()!;
        for (i = 0; i < this.triangles.size(); i++) {
            elem = this.triangles.get(i);
            if (outside(elem)) {
                continue;
            }
            t[3 * i + 0] = vertexMap[elem.point0]!;
            t[3 * i + 1] = vertexMap[elem.point1]!;
            t[3 * i + 2] = vertexMap[elem.point2]!;
        }

        mesh.calculateNormals();

        return mesh;
    }
}

/**
Port of `vsdk.toolkit.io.geometry.ReaderAse`, the reader of 3D Studio MAX
ASCII export files. The smoothing groups are a `HashMap<Integer, ...>` whose
iteration order fixes the order of the meshes, so they live in an
`IntegerKeyHashMap`, which iterates as the JVM does. Every handler inspects
a delimiter token by the eighth character of `StreamTokenizer.toString()`;
`delimiterOf` is that shared expression. Java's light, background and camera
lists travel through the group handlers without being used; they are not
passed here. (The Java source lists, in a comment, the identifiers found in
a test set of 7588 files; that list is not repeated here.)
*/
export class ReaderAse extends PersistenceElement {
    private static ids = new ArrayList<string>();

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

    private static skipGroup(parser: StreamTokenizer, debug: boolean): void {
        let tokenType: number | null;
        let level = 0;

        if (debug) {
            platformPrintln("Skipping group " + parser.sval);
        }

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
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
                    const content = ReaderAse.delimiterOf(parser);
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

    private static readColorRgb(parser: StreamTokenizer): ColorRgb {
        let tokenType: number | null;
        const c = new ColorRgb(1, 1, 1);
        let i = 0;
        let vals: number[];
        vals = [0, 0, 0];

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
            if (tokenType === null) {
                return c;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD: {
                    let val: number;
                    try {
                        val = Double.parseDouble(ReaderAse.sval(parser));
                    } catch {
                        platformPrintln(
                            'Parse error trying to read double at readColorRgb, number expected, recieved "' +
                                parser.sval +
                                '".',
                        );
                        return c;
                    }
                    vals[i] = val;
                    break;
                }
                default:
                    return c;
            }
            i++;
        } while (tokenType !== StreamTokenizer.TT_EOF && i <= 2);
        return new ColorRgb(vals[0]!, vals[1]!, vals[2]!);
    }

    private static defaultMaterial(): SimpleMaterial {
        let m = new SimpleMaterial();
        m = m.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        m = m.withDiffuse(new ColorRgb(0.5, 0.9, 0.5));
        m = m.withSpecular(new ColorRgb(1, 1, 1));
        m = m.withDoubleSided(false);
        return m;
    }

    private static readVertex(parser: StreamTokenizer, vertexData: ArrayListOfDoubles): void {
        let tokenType: number | null;
        let i = 0;
        let vals: number[];
        vals = [0, 0, 0, 0];
        let index: number;

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
            if (tokenType === null) {
                return;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD: {
                    let val = 0;
                    try {
                        if (i === 0) {
                            index = Integer.parseInt(ReaderAse.sval(parser));
                            if (index !== Math.trunc(vertexData.size() / 3)) {
                                platformPrintln("readVertex: non consecutive vertex list!");
                                throw new VSDKFatalException("readVertex: non consecutive vertex list!");
                            }
                        } else {
                            val = Double.parseDouble(ReaderAse.sval(parser));
                        }
                    } catch {
                        platformPrintln(
                            'Parse error trying to read double at readVertex, number expected, recieved "' +
                                parser.sval +
                                '".',
                        );
                        return;
                    }
                    vals[i] = val;
                    break;
                }
                default:
                    return;
            }
            i++;
        } while (tokenType !== StreamTokenizer.TT_EOF && i <= 3);

        vertexData.add(vals[1]!);
        vertexData.add(vals[2]!);
        vertexData.add(vals[3]!);
    }

    private static parseGroupsIds(groups: string | null): Int32Array {
        if (groups === null) {
            // new StringTokenizer(null, ",")
            throw new NullPointerException();
        }
        let auxStringTokenizer: StringTokenizer;
        auxStringTokenizer = new StringTokenizer(groups, ",");
        const count = auxStringTokenizer.countTokens();
        const g = new Int32Array(count);
        let i: number;
        for (i = 0; i < count; i++) {
            g[i] = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
        }
        return g;
    }

    private static readTriangle(parser: StreamTokenizer, triangleData: ArrayListOfInts): void {
        let tokenType: number | null;
        let i = 0;
        let vals: number[];
        vals = [0, 0, 0, 0, 0]; // p0, p1, p2, smothgroupid, materialid
        let groups: string | null = null;
        const comma = ",".charCodeAt(0);

        parser.wordChars(comma, comma);

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
            if (tokenType === null) {
                return;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD: {
                    const sval = ReaderAse.sval(parser);
                    try {
                        // Smooth group
                        if (i === 15 && sval !== "*MESH_MTLID") {
                            groups = "-1";
                        } else if (i === 14) {
                            groups = sval;
                        }
                        if (
                            (i === 1 && sval !== "A:") ||
                            (i === 3 && sval !== "B:") ||
                            (i === 5 && sval !== "C:") ||
                            (i === 7 && sval !== "AB:") ||
                            (i === 9 && sval !== "BC:") ||
                            (i === 11 && sval !== "CA:") ||
                            (i === 13 && sval !== "*MESH_SMOOTHING")
                        ) {
                            platformPrintln("Error in triangle format!");
                            platformPrintln("  - Line " + parser.lineno());
                            platformPrintln("  - Token " + i);
                            throw new VSDKFatalException(
                                "Error in triangle format! Line " + parser.lineno() + ", token " + i,
                            );
                        } else if (i === 2) {
                            // P0
                            vals[0] = Integer.parseInt(sval);
                        } else if (i === 4) {
                            // P1
                            vals[1] = Integer.parseInt(sval);
                        } else if (i === 6) {
                            // P2
                            vals[2] = Integer.parseInt(sval);
                        } else if (i === 16) {
                            // SimpleMaterial ID
                            vals[4] = Integer.parseInt(sval);
                        }
                    } catch {
                        platformPrintln(
                            'Parse error trying to read int at readTriangle, number expected, recieved "' +
                                parser.sval +
                                '", token ' +
                                i +
                                ".",
                        );
                        return;
                    }
                    break;
                }
                default:
                    i = 666;
                    break;
            }
            i++;
        } while (tokenType !== StreamTokenizer.TT_EOF && i <= 16);

        parser.whitespaceChars(comma, comma);

        //-----------------------------------------------------------------
        let g: Int32Array;
        try {
            g = ReaderAse.parseGroupsIds(groups);
        } catch (e) {
            platformPrintln("Error reading smoothing groups!");
            throw new VSDKFatalException("Error reading smoothing groups!", e as Throwable);
        }

        let j: number;
        for (i = 0; i < g.length; i++) {
            vals[3] = g[i]!;
            for (j = 0; j < 5; j++) {
                triangleData.add(vals[j]!);
            }
        }
    }

    private static processMeshVertexListGroup(parser: StreamTokenizer, vertexData: ArrayListOfDoubles): void {
        //-----------------------------------------------------------------
        let tokenType: number | null;
        let level = 0;

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderAse.sval(parser).startsWith("*")) {
                        const node = ReaderAse.sval(parser).toUpperCase();
                        if (node === "*MESH_VERTEX") {
                            ReaderAse.readVertex(parser, vertexData);
                        } else {
                            // Unknown unhandled cases
                            ReaderAse.skipGroup(parser, true);
                        }
                    } else {
                        platformPrintln("UNMANAGED WORD " + parser.sval);
                    }
                    break;
                default: {
                    const content = ReaderAse.delimiterOf(parser);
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
    }

    private static processMeshFaceListGroup(parser: StreamTokenizer, triangleData: ArrayListOfInts): void {
        //-----------------------------------------------------------------
        let tokenType: number | null;
        let level = 0;

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderAse.sval(parser).startsWith("*")) {
                        const node = ReaderAse.sval(parser).toUpperCase();
                        if (node === "*MESH_FACE") {
                            ReaderAse.readTriangle(parser, triangleData);
                        } else {
                            // Unknown unhandled cases
                            ReaderAse.skipGroup(parser, true);
                        }
                    } else {
                        platformPrintln("UNMANAGED WORD " + parser.sval);
                    }
                    break;
                default: {
                    const content = ReaderAse.delimiterOf(parser);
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
    }

    private static processMeshGroup(parser: StreamTokenizer): TriangleMeshGroup {
        //-----------------------------------------------------------------
        let tokenType: number | null;
        let level = 0;
        const vertexData = new ArrayListOfDoubles(1000000);
        const triangleData = new ArrayListOfInts(1000000);

        platformPrintln("--- Processing mesh group " + parser.sval);

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderAse.sval(parser).startsWith("*")) {
                        const node = ReaderAse.sval(parser).toUpperCase();
                        if (node === "*MESH_NUMVERTEX" || node === "*MESH_NUMFACES") {
                            // Redundant blocks explicity ignored
                            ReaderAse.skipGroup(parser, false);
                        } else if (node === "*MESH_VERTEX_LIST") {
                            ReaderAse.processMeshVertexListGroup(parser, vertexData);
                        } else if (node === "*MESH_FACE_LIST") {
                            ReaderAse.processMeshFaceListGroup(parser, triangleData);
                        } else if (node === "*TIMEVALUE") {
                            // Known unhandled cases
                            ReaderAse.skipGroup(parser, false);
                        } else {
                            // Unknown unhandled cases
                            ReaderAse.skipGroup(parser, true);
                        }
                    } else {
                        platformPrintln("UNMANAGED WORD " + parser.sval);
                    }
                    break;
                default: {
                    const content = ReaderAse.delimiterOf(parser);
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
        let mg: TriangleMeshGroup;
        mg = new TriangleMeshGroup();

        //-----------------------------------------------------------------
        // Place each triangle in a set. There is a set for each smooth
        // group identifier.
        let smoothGroups: IntegerKeyHashMap<_ReaderAseMeshCache>;
        smoothGroups = new IntegerKeyHashMap<_ReaderAseMeshCache>();
        let i: number;
        let p0: number;
        let p1: number;
        let p2: number;
        let smoothGroupId: number;
        let materialId: number;

        for (i = 0; i < Math.trunc(triangleData.size() / 5); i++) {
            let group: _ReaderAseMeshCache | undefined;
            p0 = triangleData.get(5 * i + 0);
            p1 = triangleData.get(5 * i + 1);
            p2 = triangleData.get(5 * i + 2);
            smoothGroupId = triangleData.get(5 * i + 3);
            materialId = triangleData.get(5 * i + 4);
            group = smoothGroups.get(smoothGroupId);
            if (group === undefined) {
                group = new _ReaderAseMeshCache();
                smoothGroups.put(smoothGroupId, group);
            }
            group.addTriangle(p0, p1, p2, materialId);
        }

        //-----------------------------------------------------------------
        // Sort each set by material id, in preparation for material range
        // subgrouping inside each triangle mesh.
        const set = smoothGroups.values();
        for (const e of set) {
            e.sort();
        }

        //-----------------------------------------------------------------
        // Export each smoothing group as a triangle mesh
        let mesh: TriangleMesh | null;
        let vertexIndexMap: Int32Array;

        platformPrintln("Resulting hashmap size: " + smoothGroups.size());

        vertexIndexMap = new Int32Array(Math.trunc(vertexData.size() / 3));
        for (const e of set) {
            mesh = e.exportToMesh(vertexData, vertexIndexMap);
            if (mesh !== null) {
                mg.addMesh(mesh);
            }
        }

        //-----------------------------------------------------------------
        //System.exit(0);
        return mg;
    }

    private static processGeomobjectGroup(parser: StreamTokenizer, simpleBodiesArray: ArrayList<SimpleBody>): void {
        let tokenType: number | null;
        let level = 0;
        let thing: SimpleBody;
        const position = new Vector3Dd();
        const R = new Matrix4x4d();
        let g: Geometry | null = null;
        const material = ReaderAse.defaultMaterial();

        thing = new SimpleBody();

        platformPrintln("=== Processing body:");

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderAse.sval(parser).startsWith("*")) {
                        const node = ReaderAse.sval(parser).toUpperCase();
                        if (node === "*MESH") {
                            g = ReaderAse.processMeshGroup(parser);
                        } else if (node === "*WIREFRAME_COLOR") {
                            let c: ColorRgb;
                            c = ReaderAse.readColorRgb(parser);
                            void c;
                            // Unhandled color!
                        } else if (node === "*NODE_NAME") {
                            try {
                                parser.nextToken();
                            } catch {
                                // Java ignores the exception
                            }
                            thing.setName(parser.sval ?? (null as unknown as string));
                        } else {
                            ReaderAse.skipGroup(parser, true);
                        }
                    } else {
                        platformPrintln("UNMANAGED WORD " + parser.sval);
                    }
                    break;
                default:
                    if (parser.ttype === QUOTE) {
                        //System.out.println("STRING " + parser.sval);
                    } else {
                        const content = ReaderAse.delimiterOf(parser);
                        if (content === "{") {
                            level++;
                        } else if (content === "}") {
                            level--;
                        } else {
                            // Nothing is done, as this is and unknown token,
                            // posibly corresponding to an empty token (i.e.
                            // a comment line with no real information)
                        }
                    }
                    break;
            }
            if (level === 0) {
                break;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);

        //-----------------------------------------------------------------
        if (g !== null) {
            thing.setPosition(position);
            thing.setRotation(R);
            thing.setRotationInverse(R.inverse());
            thing.setMaterial(material);
            thing.setGeometry(g);
            simpleBodiesArray.add(thing);
        }
        platformPrintln("===");
    }

    private static processGroupGroup(parser: StreamTokenizer, simpleBodiesArray: ArrayList<SimpleBody>): void {
        let tokenType: number | null;
        let level = 0;

        platformPrintln("*** PROCESSING GROUP!");

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderAse.sval(parser).startsWith("*")) {
                        ReaderAse.processGroup(parser, simpleBodiesArray);
                    } else {
                        platformPrintln("UNMANAGED WORD " + parser.sval);
                    }
                    break;
                default:
                    if (parser.ttype === QUOTE) {
                        //System.out.println("STRING " + parser.sval);
                    } else {
                        const content = ReaderAse.delimiterOf(parser);
                        if (content === "{") {
                            level++;
                        } else if (content === "}") {
                            level--;
                        }
                    }
                    break;
            }
        } while (tokenType !== StreamTokenizer.TT_EOF);
        void level;

        platformPrintln("*** END PROCESSING GROUP!");

        //-----------------------------------------------------------------
        // Java's local body is never given a geometry, so it is never added
        platformPrintln("===");
    }

    private static processGroup(parser: StreamTokenizer, simpleBodiesArray: ArrayList<SimpleBody>): void {
        if (ReaderAse.sval(parser) === "*GEOMOBJECT") {
            ReaderAse.processGeomobjectGroup(parser, simpleBodiesArray);
        } else if (ReaderAse.sval(parser) === "*GROUP") {
            ReaderAse.processGroupGroup(parser, simpleBodiesArray);
        } else {
            ReaderAse.skipGroup(parser, true);
        }
    }

    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        //-----------------------------------------------------------------
        const simpleBodiesArray = inoutSimpleScene.getSimpleBodies();
        void ReaderAse.ids;

        //System.out.println("Reading " + inSceneFileFd.getAbsolutePath());

        //-----------------------------------------------------------------
        const br = new BufferedReader(new FileReader(inSceneFileFd));
        const parser = new StreamTokenizer(br);
        const ch = (c: string): number => c.charCodeAt(0);

        parser.resetSyntax();
        parser.eolIsSignificant(true);
        parser.quoteChar(ch('"'));
        parser.slashSlashComments(false);
        parser.slashStarComments(false);
        parser.whitespaceChars(ch(" "), ch(" "));
        parser.whitespaceChars(ch(","), ch(","));
        parser.whitespaceChars(ch("\t"), ch("\t"));
        parser.whitespaceChars(ch("\n"), ch("\n"));
        parser.whitespaceChars(ch("\r"), ch("\r"));
        parser.wordChars(ch("*"), ch("*"));
        parser.wordChars(ch("0"), ch("9"));
        parser.wordChars(ch("."), ch("."));
        parser.wordChars(ch("A"), ch("Z"));
        parser.wordChars(ch("a"), ch("z"));
        for (const c of "_`()'+?!=&/#\\:-") {
            parser.wordChars(ch(c), ch(c));
        }
        // Important: do not use parsenumbers, as this functionality doesn't
        // recognize numbers in scientific notation (with exponents)
        //parser.parseNumbers();

        let tokenType: number | null;
        let level = 0;

        do {
            tokenType = ReaderAse.nextTokenOrNull(parser);
            if (tokenType === null) {
                break;
            }
            switch (tokenType) {
                case StreamTokenizer.TT_EOL:
                    break;
                case StreamTokenizer.TT_EOF:
                    break;
                case StreamTokenizer.TT_WORD:
                    if (ReaderAse.sval(parser).startsWith("*")) {
                        ReaderAse.processGroup(parser, simpleBodiesArray);
                    } else {
                        platformPrintln("UNMANAGED WORD " + parser.sval);
                    }
                    break;
                default:
                    if (parser.ttype === QUOTE) {
                        //System.out.println("STRING " + parser.sval);
                    } else {
                        const content = ReaderAse.delimiterOf(parser);
                        if (content === "{") {
                            level++;
                        } else if (content === "}") {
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

        platformPrint(inSceneFileFd.getAbsolutePath().toCString());
        if (level === 0) {
            platformPrintln(" OKOK!");
        } else {
            platformPrintln(" BADBAD: Final level " + level);
        }
        //System.exit(0);
    }
}
