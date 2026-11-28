import { BufferedInputStream } from "@vitral/base/java/io/BufferedInputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import { platformErrorPrint, platformErrorPrintln, platformPrintln } from "@vitral/base/java/lang/_PlatformConsole";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Matrix4x4d";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { SimpleMaterial } from "@vitral/base/vsdk/toolkit/environment/material/SimpleMaterial";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { Image } from "@vitral/base/vsdk/toolkit/media/Image";
import { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/RGBAImageUncompressed";
import { RGBAPixel } from "@vitral/base/vsdk/toolkit/media/RGBAPixel";
import type { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { PersistenceElement } from "../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.geometry.ReaderBinNeedForSpeed`, the reader of the
Need for Speed Underground binary car models. Java's `long` chunk keys are
the unsigned 32-bit values `readLongLE` answers, so they are exact numbers;
`System.out` and `System.err` are the platform console streams.
*/
export class ReaderBinNeedForSpeed extends PersistenceElement {
    private static readonly MAGIC_ZEROES = 0x00000000;
    private static readonly MAGIC_FILESTART = 0x00134002;
    private static readonly MAGIC_OBJECTINIT = 0x00134011;
    private static readonly MAGIC_OBJECTSTART = 0x0012f800;
    private static readonly MAGIC_MESHTEXTURES = 0x00134012;
    private static readonly MAGIC_MESHNUMS = 0x00134900;
    private static readonly MAGIC_MESHVERTICES = 0x00134b01;
    private static readonly MAGIC_MESHTRIANGLES = 0x00134b03;
    private static readonly MAGIC_MESHBITMASKS = 0x00134b02;
    private static readonly MAGIC_MESHUNKNOWN4 = 0x00134017;
    private static readonly MAGIC_MESHUNKNOWN5 = 0x00134018; // related to V
    private static readonly MAGIC_MESHUNKNOWN6 = 0x00134019;
    private static readonly MAGIC_TABLEUNKNOWN1 = 0x00134003;
    private static readonly MAGIC_TABLEUNKNOWN2 = 0x00134004;

    private static skippedKeys = 0;

    private static images: ArrayList<RGBAImageUncompressed> | null = null;
    private static ids: ArrayList<number> | null = null;
    private static labels: ArrayList<string> | null = null;

    public static setTextures(
        a: ArrayList<RGBAImageUncompressed> | null,
        b: ArrayList<number> | null,
        c: ArrayList<string> | null,
    ): void {
        ReaderBinNeedForSpeed.images = a;
        ReaderBinNeedForSpeed.ids = b;
        ReaderBinNeedForSpeed.labels = c;
        void ReaderBinNeedForSpeed.labels;
    }

    private static readChunkStart(is: InputStream, arr: Uint8Array): number {
        const param = PersistenceElement.readLongLE(is); // Typically size in bytes of current chunk data
        do {
            PersistenceElement.readBytes(is, arr);
            ReaderBinNeedForSpeed.skippedKeys++;
        } while (ReaderBinNeedForSpeed.isFill(arr));
        return param;
    }

    private static isFill(arr: Uint8Array): boolean {
        let i: number;
        for (i = 0; i < arr.length; i++) {
            if (arr[i] !== 0x11) {
                return false;
            }
        }
        return true;
    }

    private static defaultMaterial(): SimpleMaterial {
        let m = new SimpleMaterial();
        m = m.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        m = m.withDiffuse(new ColorRgb(0.9, 0.9, 0.9));
        m = m.withSpecular(new ColorRgb(1, 1, 1));
        m = m.withDoubleSided(true);
        return m;
    }

    private static fillImageWithColor(img: RGBAImageUncompressed, p: RGBAPixel): void {
        let xxx: number;
        let yyy: number;
        for (xxx = 0; xxx < img.getXSize(); xxx++) {
            for (yyy = 0; yyy < img.getYSize(); yyy++) {
                img.putPixel(xxx, yyy, p);
            }
        }
    }

    public static classifyTextureColor(id: number): RGBAPixel {
        let p: RGBAPixel;
        // Java's (byte)0xff and (byte)0x00, stored as the unsigned pixel components
        const maxp = 0xff;
        const minp = 0x00;

        p = new RGBAPixel();
        if (id === 0x5dd503ad) {
            p.r = minp;
            p.g = maxp;
            p.b = minp;
        } else if (id === 0x96d34d66) {
            p.r = minp;
            p.g = minp;
            p.b = maxp;
        } else if (id === 0x18e440e0) {
            p.r = maxp;
            p.g = maxp;
            p.b = minp;
        } else if (id === 0x71abc1b9) {
            p.r = minp;
            p.g = maxp;
            p.b = maxp;
        } else if (id === 0xa2bf8e18) {
            // Car body color on PEAUGEOT
            p.r = maxp;
            p.g = maxp;
            p.b = minp;
        }
        // Known common texture identifiers from Need for Speed Underground
        // (the Java source keeps a commented-out list of them)
        else {
            p.r = maxp;
            p.g = maxp;
            p.b = maxp;
        }
        p.a = maxp;
        return p;
    }

    /** `Collections.binarySearch` over an ascending list of distinct values. */
    private static binarySearch(list: ArrayList<number>, key: number): number {
        let low = 0;
        let high = list.size() - 1;
        while (low <= high) {
            const mid = (low + high) >>> 1;
            const midVal = list.get(mid);
            if (midVal < key) low = mid + 1;
            else if (midVal > key) high = mid - 1;
            else return mid;
        }
        return -(low + 1);
    }

    private static readBody(is: InputStream): SimpleBody | null {
        const arr4 = new Uint8Array(4);
        let nt: number;
        let nv: number;
        let size: number;
        let i: number;

        //-----------------------------------------------------------------
        if (
            !ReaderBinNeedForSpeed.skipKeysUntil(is, ReaderBinNeedForSpeed.MAGIC_OBJECTSTART) ||
            !ReaderBinNeedForSpeed.skipKeysUntil(is, ReaderBinNeedForSpeed.MAGIC_OBJECTSTART) ||
            !ReaderBinNeedForSpeed.skipKeysUntil(is, ReaderBinNeedForSpeed.MAGIC_ZEROES)
        ) {
            platformPrintln("Bad body start! Aborting.");
            throw new IOException("Bad body start! Aborting.");
        }

        let name: string;
        name = PersistenceElement.readAsciiFixedSizeString(is, 28);

        //-----------------------------------------------------------------
        let key: number;
        key = PersistenceElement.readLongLE(is);
        if (key !== ReaderBinNeedForSpeed.MAGIC_MESHTEXTURES) {
            platformPrintln("Bad name end! Aborting.");
            throw new IOException("Bad name end! Aborting.");
        }

        let ntextures: number;
        ntextures = Math.floor(PersistenceElement.readLongLE(is) / 8) | 0;

        const debug = true;

        if (debug) {
            platformErrorPrintln("Part " + name + " with " + ntextures + " textures");
        }

        let textureid: number;
        let skip: number;
        const localTextures = new ArrayList<RGBAImageUncompressed>();

        for (i = 0; i < ntextures; i++) {
            textureid = PersistenceElement.readLongLE(is);
            if (debug) {
                platformErrorPrint("  - " + VSDK.formatIntAsHex(textureid | 0));
            }
            skip = PersistenceElement.readLongLE(is);
            if (skip !== 0) {
                platformPrintln("Texture chunk error!");
                throw new IOException("Texture chunk error!");
            }
            let img: RGBAImageUncompressed | null = null;
            const ids = ReaderBinNeedForSpeed.ids;
            if (ids !== null) {
                for (let j = 0; j < ids.size(); j++) {
                    const id = ids.get(j);
                    if (id === textureid) {
                        if (debug) {
                            platformErrorPrintln(" OK");
                        }
                        img = ReaderBinNeedForSpeed.images!.get(j);
                        j = ids.size() + 1;
                    }
                }
            }
            if (img === null) {
                img = new RGBAImageUncompressed();
                img.init(64, 64);
                //img.createTestPattern();
                let p: RGBAPixel;
                p = ReaderBinNeedForSpeed.classifyTextureColor(textureid);
                ReaderBinNeedForSpeed.fillImageWithColor(img, p);
                if (debug) {
                    platformErrorPrintln(" NOT FOUND");
                }
            }
            localTextures.add(img);
        }

        let textures: Image[] | null = null;
        if (localTextures.size() > 0) {
            textures = new Array<Image>(localTextures.size());
            for (i = 0; i < localTextures.size(); i++) {
                textures[i] = localTextures.get(i);
            }
        }

        //-----------------------------------------------------------------
        if (!ReaderBinNeedForSpeed.skipKeysUntil(is, ReaderBinNeedForSpeed.MAGIC_MESHNUMS)) {
            platformPrintln("No mesh found! Aborting.");
            throw new IOException("No mesh found! Aborting.");
        }

        ReaderBinNeedForSpeed.readChunkStart(is, arr4);
        ReaderBinNeedForSpeed.skipKeys(is, 8); // ??
        nt = PersistenceElement.readLongLE(is);
        ReaderBinNeedForSpeed.skipKeys(is, 3); // ??
        nv = PersistenceElement.readLongLE(is);
        ReaderBinNeedForSpeed.skipKeys(is, 2); // ??

        if (!ReaderBinNeedForSpeed.skipKeysUntil(is, ReaderBinNeedForSpeed.MAGIC_MESHVERTICES)) {
            platformPrintln("No mesh found! Aborting.");
            throw new IOException("No mesh found! Aborting.");
        }

        //-----------------------------------------------------------------
        const mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(nv | 0);
        mesh.initVertexNormalsArray();
        mesh.initVertexUvsArray();
        let vp: Float64Array;
        let vt: Float64Array;
        let vn: Float64Array;
        vp = mesh.getVertexPositions()!;
        vt = mesh.getVertexUvs()!;
        vn = mesh.getVertexNormals()!;

        if (nv === 0) {
            return null;
        }

        ReaderBinNeedForSpeed.readChunkStart(is, arr4);
        vp[0] = PersistenceElement.byteArray2floatLE(arr4, 0);

        /////
        let val: number;
        const vals = new ArrayList<number>();
        /////

        for (i = 0; i < nv; i++) {
            // x
            if (i !== 0) {
                vp[3 * i + 0] = PersistenceElement.readFloatLE(is);
            }
            vp[3 * i + 1] = PersistenceElement.readFloatLE(is); // y
            vp[3 * i + 2] = PersistenceElement.readFloatLE(is); // z
            vn[3 * i + 0] = PersistenceElement.readFloatLE(is); // nx
            vn[3 * i + 1] = PersistenceElement.readFloatLE(is); // ny
            vn[3 * i + 2] = PersistenceElement.readFloatLE(is); // nz
            val = PersistenceElement.readLongLE(is); // ??

            /////
            let index: number;
            index = ReaderBinNeedForSpeed.binarySearch(vals, val);
            if (index < 0) {
                vals.add(-index - 1, val);
            }
            /////

            vt[2 * i + 0] = PersistenceElement.readFloatLE(is); // u
            vt[2 * i + 1] = Math.fround(1 - PersistenceElement.readFloatLE(is)); // v (Java float arithmetic)
        }

        /////
        for (i = 0; debug && i < vals.size(); i++) {
            platformErrorPrintln("  - Part flags: " + VSDK.formatIntAsHex(vals.get(i) | 0) + "\n");
        }
        /////

        //-----------------------------------------------------------------
        key = PersistenceElement.readLongLE(is);
        if (key !== ReaderBinNeedForSpeed.MAGIC_MESHBITMASKS) {
            platformPrintln("Warning: missed binary stream! Check model" + name + "!");
            return null;
        }
        size = ReaderBinNeedForSpeed.readChunkStart(is, arr4);
        void size;

        let j: number;
        for (i = 0; i < ntextures; i++) {
            for (j = 0; j < 15; j++) {
                if (j === 0 && i === 0) {
                    PersistenceElement.byteArray2signedShortLE(arr4, 0);
                } else {
                    PersistenceElement.readLongLE(is);
                }
            }
        }

        //-----------------------------------------------------------------
        //key = readLongLE(is);
        //if ( key != MAGIC_MESHTRIANGLES ) {
        if (!ReaderBinNeedForSpeed.skipKeysUntil(is, ReaderBinNeedForSpeed.MAGIC_MESHTRIANGLES)) {
            platformPrintln("No mesh found! Aborting.");
            throw new IOException("No mesh found! Aborting.");
        }

        //-----------------------------------------------------------------
        mesh.initTriangleArrays(nt | 0);
        let t: Int32Array;
        t = mesh.getTriangleIndexes()!;

        ReaderBinNeedForSpeed.readChunkStart(is, arr4);
        t[0] = PersistenceElement.byteArray2signedShortLE(arr4, 0);
        t[1] = PersistenceElement.byteArray2signedShortLE(arr4, 2);

        for (i = 0; i < nt; i++) {
            if (i !== 0) {
                t[3 * i + 0] = PersistenceElement.readSignedShortLE(is);
                t[3 * i + 1] = PersistenceElement.readSignedShortLE(is);
            }
            t[3 * i + 2] = PersistenceElement.readSignedShortLE(is);
        }
        if (nt % 2 !== 0) {
            PersistenceElement.readSignedShortLE(is);
        }

        //-----------------------------------------------------------------
        if (localTextures.size() > 0) {
            mesh.setTextures(textures);
            if (name.includes("PEUGOT_KIT00_HEADLIGHT_A")) {
                const ranges: number[][] = [
                    [0, 0],
                    [0, 0],
                    [0, 0],
                ];
                ranges[1]![0] = (nt | 0) - 142;
                ranges[1]![1] = 1;
                ranges[0]![0] = (nt | 0) - 284;
                ranges[0]![1] = 2;
                ranges[2]![0] = nt | 0;
                ranges[2]![1] = 3;
                mesh.setTextureRanges(ranges);
            } else {
                const ranges: number[][] = [[0, 0]];
                ranges[0]![0] = nt | 0;
                ranges[0]![1] = 1;
                mesh.setTextureRanges(ranges);
            }
            const ma: SimpleMaterial[] = [ReaderBinNeedForSpeed.defaultMaterial()];
            const mranges: number[][] = [[0, 0]];
            mranges[0]![0] = nt | 0;
            mranges[0]![1] = 0;
            mesh.setMaterials(ma);
            mesh.setMaterialRanges(mranges);
        }
        //mesh.calculateNormals();

        //-----------------------------------------------------------------
        let endIt = false;
        do {
            const surpriseMe = PersistenceElement.readLongLE(is);
            if (
                surpriseMe === ReaderBinNeedForSpeed.MAGIC_MESHUNKNOWN4 ||
                surpriseMe === ReaderBinNeedForSpeed.MAGIC_MESHUNKNOWN5 ||
                surpriseMe === ReaderBinNeedForSpeed.MAGIC_MESHUNKNOWN6
            ) {
                ReaderBinNeedForSpeed.skippedKeys = 0;
                size = ReaderBinNeedForSpeed.readChunkStart(is, arr4);
                ReaderBinNeedForSpeed.skipKeys(is, (Math.floor(size / 4) | 0) - 1);
            } else {
                endIt = true;
            }
        } while (!endIt);

        //-----------------------------------------------------------------
        let thing: SimpleBody;
        const position = new Vector3Dd();
        const R = new Matrix4x4d();
        const material = ReaderBinNeedForSpeed.defaultMaterial();

        thing = new SimpleBody();
        thing.setName(name);
        thing.setPosition(position);
        thing.setRotation(R);
        thing.setRotationInverse(R.inverse());
        thing.setMaterial(material);
        thing.setGeometry(mesh);

        //-----------------------------------------------------------------
        return thing;
    }

    private static skipKeysUntil(is: InputStream, key: number): boolean {
        let i: number;

        do {
            try {
                i = PersistenceElement.readLongLE(is);
                ReaderBinNeedForSpeed.skippedKeys++;
            } catch {
                return false;
            }
        } while (i !== key);
        return true;
    }

    private static skipKeys(is: InputStream, n: number): void {
        let i: number;
        for (i = 0; i < n; i++) {
            PersistenceElement.readLongLE(is);
        }
    }

    private static processHeader(is: InputStream): number {
        //-----------------------------------------------------------------
        PersistenceElement.readLongLE(is); // magic_chunk_id
        PersistenceElement.readLongLE(is); // size

        //-----------------------------------------------------------------
        ReaderBinNeedForSpeed.skipKeys(is, 4);
        const headerChunkKey = PersistenceElement.readLongLE(is);
        if (headerChunkKey !== ReaderBinNeedForSpeed.MAGIC_FILESTART) {
            platformPrintln("Wrong header!");
            return 0;
        }
        const count = PersistenceElement.readLongLE(is);
        if (count !== 128) {
            platformPrintln("Wrong header!");
            return 0;
        }
        ReaderBinNeedForSpeed.skipKeys(is, 3);
        let n: number;
        n = PersistenceElement.readLongLE(is);

        //-----------------------------------------------------------------
        if (!ReaderBinNeedForSpeed.skipKeysUntil(is, ReaderBinNeedForSpeed.MAGIC_TABLEUNKNOWN1)) {
            platformPrintln("Wrong header!");
            return 0;
        }
        let ntable = Math.floor(PersistenceElement.readLongLE(is) / 8);
        if (n !== ntable) {
            platformPrintln("Wrong header!");
            return 0;
        }
        let i: number;
        let b: number;
        for (i = 0; i < ntable; i++) {
            PersistenceElement.readLongLE(is);
            b = PersistenceElement.readLongLE(is);
            if (b !== 0) {
                platformPrintln("Warning: wrong table entry!");
            }
        }

        //-----------------------------------------------------------------
        let key: number;
        key = PersistenceElement.readLongLE(is);
        if (key !== ReaderBinNeedForSpeed.MAGIC_TABLEUNKNOWN2) {
            platformPrintln("Wrong header!");
            return 0;
        }
        ntable = Math.floor(PersistenceElement.readLongLE(is) / 8);
        for (i = 0; i < ntable; i++) {
            PersistenceElement.readLongLE(is);
            PersistenceElement.readLongLE(is);
        }

        //-----------------------------------------------------------------
        return n;
    }

    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        //-----------------------------------------------------------------
        const simpleBodiesArray = inoutSimpleScene.getSimpleBodies();

        platformPrintln("Reading " + inSceneFileFd.getAbsolutePath().toCString());

        //-----------------------------------------------------------------
        const fis = new FileInputStream(inSceneFileFd);
        const bis = new BufferedInputStream(fis);

        //-----------------------------------------------------------------
        const n = ReaderBinNeedForSpeed.processHeader(bis);
        let i: number;
        let thing: SimpleBody | null;
        let started = false;

        for (i = 0; i < n; i++) {
            if (started || ReaderBinNeedForSpeed.skipKeysUntil(bis, ReaderBinNeedForSpeed.MAGIC_OBJECTINIT)) {
                thing = ReaderBinNeedForSpeed.readBody(bis);
                if (thing !== null) {
                    simpleBodiesArray.add(thing);
                } else {
                    platformPrintln("Error!");
                    throw new IOException("Error!");
                }
                started = false;
            }
        }

        //-----------------------------------------------------------------
        bis.close();
        fis.close();
        //System.exit(0);
    }
}
