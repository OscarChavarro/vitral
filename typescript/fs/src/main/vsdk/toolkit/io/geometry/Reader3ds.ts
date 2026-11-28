import type { InputStream } from "@vitral/base/java/io/InputStream";
import { Exception } from "@vitral/base/java/lang/Exception";
import { JavaArray } from "@vitral/base/java/lang/JavaArray";
import { platformErrorPrintln } from "@vitral/base/java/lang/_PlatformConsole";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Matrix4x4d";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { Geometry } from "@vitral/base/vsdk/toolkit/environment/geometry/Geometry";
import { Triangle } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Triangle";
import { Vertex } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Vertex";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { SimpleMaterial } from "@vitral/base/vsdk/toolkit/environment/material/SimpleMaterial";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { Image } from "@vitral/base/vsdk/toolkit/media/Image";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/RGBImageUncompressed";
import { File } from "../../../../java/io/File.js";
import { PersistenceElement } from "../PersistenceElement.js";
import { ImagePersistence } from "../image/ImagePersistence.js";
import { _Reader3dsChunk, _Reader3dsMaterialMapping } from "./_Reader3dsChunk.js";

/**
The class Reader3ds provides 3DStudio loading functionality.  The .3ds
fileformat was the original binary fileformat for ancient 3DStudio program
from Kinetix/Discreet originally deployed for the PC/DOS platform.  The
format was later upgraded to .MAX (not compatible) in windows version of
the program, known as "3DStudio MAX". However, current versions of 3DStudio
MAX support backward compatibility importing and exporting to old 3DStudio
format, and several files exists today persisted in this format.

This is currently a Java/VitralSDK based implementation of the algorithms
and data structures as described in [PITT1994], [FERC1996] and [VANV1997].

\todo  Perhaps "Reader3ds" is not the best name for this class, as in the
future should support exporting (writing) operations. It could be renamed
to something as "Persistence3ds". Some chunks are not being processed.

Port notes: Java's package-private chunk classes live in `_Reader3dsChunk.ts`.
The sub-chunk loop that eleven chunk kinds repeat in Java is
`processSubChunks`. Texture images load through the `@vitral/fs`
`ImagePersistence`.
*/
export class Reader3ds extends PersistenceElement {
    // Accumulated object parts
    private static currentVertexPositionArray: ArrayList<Vector3Dd> | null = null;
    private static currentMaterialMappingArray: ArrayList<_Reader3dsMaterialMapping> | null = null;
    private static currentTriangleMesh: TriangleMesh | null = null;
    private static currentTrianglesList: (Triangle | null)[] | null = null;
    private static currentUTextureMapping: Float64Array | null = null;
    private static currentVTextureMapping: Float64Array | null = null;

    // Current environment building elements
    private static currentBuildingMaterial: SimpleMaterial | null = null;
    private static currentTextureFilename: string | null = null;
    private static currentColor: ColorRgb | null = null;
    private static currentAmount = 0;
    private static currentMaterialArray: ArrayList<SimpleMaterial> | null = null;
    private static currentTextureFilenamesArray: ArrayList<string | null> | null = null;
    private static currentSimpleBodiesArray: ArrayList<SimpleBody> | null = null;
    private static workingDirectory: string | null = null;

    // Error reporting attributes
    private static bumpNotImplementedReported = false;
    private static t2NotImplementedReported = false;

    private static defaultMaterial(): SimpleMaterial {
        let m = new SimpleMaterial();

        m = m.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        m = m.withDiffuse(new ColorRgb(0.5, 0.9, 0.5));
        m = m.withSpecular(new ColorRgb(1, 1, 1));
        return m;
    }

    private static resolveMaterial(name: string | null): SimpleMaterial {
        let i: number;
        let m: SimpleMaterial;
        const materials = Reader3ds.currentMaterialArray!;

        for (i = 0; i < materials.size(); i++) {
            m = materials.get(i);
            if (name === m.getName()) {
                return m;
            }
        }
        return Reader3ds.defaultMaterial();
    }

    private static resolveMaterialIndex(name: string | null): number {
        let i: number;
        let m: SimpleMaterial;
        const materials = Reader3ds.currentMaterialArray!;

        for (i = 0; i < materials.size(); i++) {
            m = materials.get(i);
            if (name === m.getName()) {
                return i;
            }
        }
        return -1;
    }

    private static loadImagefile(imageFilename: string | null): Image | null {
        //-----------------------------------------------------------------
        if (imageFilename === null || imageFilename.length < 1) {
            return null;
        }

        //-----------------------------------------------------------------
        let img: RGBImageUncompressed;
        const fullFilename = Reader3ds.workingDirectory + "/" + imageFilename.toLowerCase();

        try {
            img = ImagePersistence.importRGB<RGBImageUncompressed>(new File(fullFilename));
        } catch (e) {
            platformErrorPrintln('Error: could not read the image file "' + fullFilename + '".');
            platformErrorPrintln("Check you have access to that file from current working directory.");
            platformErrorPrintln(String(e));
            img = new RGBImageUncompressed();
            img.init(64, 64);
            img.createTestPattern();
        }
        return img;
    }

    private static addThing(g: Geometry, inoutSimpleBodiesArray: ArrayList<SimpleBody> | null): void {
        if (inoutSimpleBodiesArray === null) return;

        let thing: SimpleBody;

        thing = new SimpleBody();
        thing.setGeometry(g);
        thing.setPosition(new Vector3Dd());
        thing.setRotation(new Matrix4x4d());
        thing.setRotationInverse(new Matrix4x4d());
        thing.setMaterial(Reader3ds.defaultMaterial());
        inoutSimpleBodiesArray.add(thing);
    }

    /** Java's private `indent`, used only by commented-out diagnostics. */
    protected static indent(level: number): string {
        let tab: string;
        switch (level) {
            case 0:
                tab = "";
                break;
            case 1:
                tab = "  - ";
                break;
            case 2:
                tab = "    . ";
                break;
            default:
                tab = "      (" + level + ")-> ";
                break;
        }
        return tab;
    }

    private static checkChunkHierarchy(son: _Reader3dsChunk, father: _Reader3dsChunk | null): boolean {
        if (_Reader3dsChunk.acceptedUnder(son, father)) {
            return true;
        }

        Logger.reportMessage(
            null,
            VSDK.WARNING,
            "Reader3ds.checkChunkHierarchy",
            "" +
                _Reader3dsChunk.chunkToString(son.id) +
                " chunk is not supposed to be a level under a " +
                _Reader3dsChunk.chunkToString(father!.id) +
                " chunk",
        );
        return false;
    }

    /**
    The loop Java repeats for every chunk that holds sub-chunks: read and
    process sub-chunks while the stream has bytes and the counted bytes stay
    below the chunk length.
    */
    private static processSubChunks(
        is: InputStream,
        currentChunk: _Reader3dsChunk,
        level: number,
        internalBytes: number,
    ): void {
        // Processing of recursive chunks
        const subChunk = new _Reader3dsChunk();

        do {
            subChunk.readHeader(is);
            Reader3ds.processChunk(is, subChunk, currentChunk, level + 1);
            internalBytes += subChunk.length;
        } while (is.available() > 0 && internalBytes < currentChunk.length);
    }

    /**
    \todo  Process missing chunks. (skipped)
    */
    private static processChunk(
        is: InputStream,
        currentChunk: _Reader3dsChunk,
        parentChunk: _Reader3dsChunk | null,
        level: number,
    ): void {
        //-----------------------------------------------------------------
        let skipChunk = false;

        if (!Reader3ds.checkChunkHierarchy(currentChunk, parentChunk)) {
            skipChunk = true;
        }

        //-----------------------------------------------------------------
        let i: number;
        const id = currentChunk.id;

        if (
            id === _Reader3dsChunk.ID_MAIN ||
            id === _Reader3dsChunk.ID_MESH ||
            id === _Reader3dsChunk.ID_OBJECT_BLOCK ||
            id === _Reader3dsChunk.ID_MATERIAL ||
            id === _Reader3dsChunk.ID_TRIANGLE_MESH
        ) {
            //-------------------------------------------------------------
            let internalBytes = 6; // skip current chunk header

            // Build operations preprocessing phase
            if (id === _Reader3dsChunk.ID_OBJECT_BLOCK) {
                // Object block starts with a name string
                const cad = PersistenceElement.readAsciiString(is);
                internalBytes += cad.length + 1;
            }
            if (id === _Reader3dsChunk.ID_TRIANGLE_MESH) {
                Reader3ds.currentTriangleMesh = new TriangleMesh();
                Reader3ds.currentMaterialMappingArray = new ArrayList<_Reader3dsMaterialMapping>();
            }
            if (id === _Reader3dsChunk.ID_MATERIAL) {
                Reader3ds.currentTextureFilename = null;
                Reader3ds.currentBuildingMaterial = new SimpleMaterial();
                Reader3ds.currentBuildingMaterial = Reader3ds.currentBuildingMaterial.withDoubleSided(false);
            }

            // Generic recursive block processing
            Reader3ds.processSubChunks(is, currentChunk, level, internalBytes);

            // Build operations postprocessing phase
            if (id === _Reader3dsChunk.ID_MATERIAL) {
                Reader3ds.currentMaterialArray!.add(Reader3ds.currentBuildingMaterial!);
                Reader3ds.currentTextureFilenamesArray!.add(Reader3ds.currentTextureFilename);
            }
            if (id === _Reader3dsChunk.ID_TRIANGLE_MESH) {
                Reader3ds.finishTriangleMesh();
            }
        } else if (id === _Reader3dsChunk.ID_VERTEX_LIST) {
            //-------------------------------------------------------------
            const numVertexes = PersistenceElement.readSignedShortLE(is);

            Reader3ds.currentVertexPositionArray = new ArrayList<Vector3Dd>();
            let p: Vector3Dd;
            for (i = 0; i < numVertexes; i++) {
                const x = PersistenceElement.readFloatLE(is);
                const y = PersistenceElement.readFloatLE(is);
                const z = PersistenceElement.readFloatLE(is);
                p = new Vector3Dd(x, y, z);
                Reader3ds.currentVertexPositionArray.add(p);
            }
            if (currentChunk.length - 8 - numVertexes * 12 > 0) {
                is.skip(currentChunk.length - 8 - numVertexes * 12);
            }
        } else if (id === _Reader3dsChunk.ID_TRIANGLE_LIST) {
            //-------------------------------------------------------------
            const numTriangles = PersistenceElement.readSignedShortLE(is);

            let a: number;
            let b: number;
            let c: number;
            let flags: number;

            Reader3ds.currentTrianglesList = new Array<Triangle | null>(JavaArray.checkLength(numTriangles)).fill(null);
            for (i = 0; i < numTriangles; i++) {
                a = PersistenceElement.readSignedShortLE(is);
                b = PersistenceElement.readSignedShortLE(is);
                c = PersistenceElement.readSignedShortLE(is);
                flags = PersistenceElement.readSignedShortLE(is) & 0x07;
                /* Warning: dont know how to process this! */
                if (
                    (flags & 0x07) === 0x00 ||
                    (flags & 0x07) === 0x01 ||
                    (flags & 0x07) === 0x02 ||
                    (flags & 0x07) === 0x03 ||
                    (flags & 0x07) === 0x04 ||
                    (flags & 0x07) === 0x05 ||
                    (flags & 0x07) === 0x06 ||
                    (flags & 0x07) === 0x07
                ) {
                    Reader3ds.currentTrianglesList[i] = new Triangle(a, b, c);
                } else {
                    Reader3ds.currentTrianglesList[i] = new Triangle(a, c, b);
                }
            }

            //----
            // skip current chunk header AND triangles
            const internalBytes = 8 + numTriangles * 8;
            Reader3ds.processSubChunks(is, currentChunk, level, internalBytes);
        } else if (id === _Reader3dsChunk.ID_MATRIX) {
            //-------------------------------------------------------------
            is.skip(12 * 4);
        } else if (id === _Reader3dsChunk.ID_MATERIAL_NAME) {
            //-------------------------------------------------------------
            const materialName = PersistenceElement.readAsciiString(is);
            if (Reader3ds.currentBuildingMaterial !== null) {
                Reader3ds.currentBuildingMaterial = Reader3ds.currentBuildingMaterial.withName(materialName);
            }
        } else if (id === _Reader3dsChunk.ID_COLOR_RGB2) {
            //-------------------------------------------------------------
            const r = new Uint8Array(1);
            const g = new Uint8Array(1);
            const b = new Uint8Array(1);
            PersistenceElement.readBytes(is, r);
            PersistenceElement.readBytes(is, g);
            PersistenceElement.readBytes(is, b);
            if (Reader3ds.currentColor !== null) {
                Reader3ds.currentColor = new ColorRgb(r[0]! / 255.0, g[0]! / 255.0, b[0]! / 255.0);
            }
        } else if (id === _Reader3dsChunk.ID_AMOUNT) {
            //-------------------------------------------------------------
            Reader3ds.currentAmount = PersistenceElement.readSignedShortLE(is);
        } else if (id === _Reader3dsChunk.ID_MATERIAL_MAPFILENAME) {
            //-------------------------------------------------------------
            Reader3ds.currentTextureFilename = PersistenceElement.readAsciiString(is);
        } else if (id === _Reader3dsChunk.ID_MATERIAL_SHININESS_KTE) {
            Reader3ds.currentAmount = 0;
            Reader3ds.processSubChunks(is, currentChunk, level, 6); // Skip current chunk header
            // Warning: don't know well how to handle this (percent over
            // specular color?)
        } else if (id === _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY) {
            Reader3ds.currentAmount = 0;
            Reader3ds.processSubChunks(is, currentChunk, level, 6); // Skip current chunk header
            if (Reader3ds.currentBuildingMaterial !== null && Reader3ds.currentAmount > 0) {
                if (Reader3ds.currentAmount > 100) Reader3ds.currentAmount = 100;
                // Warning: not verified yet
                Reader3ds.currentBuildingMaterial = Reader3ds.currentBuildingMaterial.withOpacity(
                    1.0 - Reader3ds.currentAmount / 100.0,
                );
            }
        } else if (id === _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY_F) {
            Reader3ds.currentAmount = 0;
            Reader3ds.processSubChunks(is, currentChunk, level, 6); // Skip current chunk header
            // Warning: don't know well how to handle this
        } else if (id === _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY_FI) {
            // Warning: don't know well how to handle this
        } else if (id === _Reader3dsChunk.ID_MATERIAL_TWOSIDED) {
            if (Reader3ds.currentBuildingMaterial !== null) {
                Reader3ds.currentBuildingMaterial = Reader3ds.currentBuildingMaterial.withDoubleSided(true);
            }
        } else if (id === _Reader3dsChunk.ID_MATERIAL_REFLECT_BLUR) {
            Reader3ds.currentAmount = 0;
            Reader3ds.processSubChunks(is, currentChunk, level, 6); // Skip current chunk header
            // Warning: don't know well how to handle this
        } else if (id === _Reader3dsChunk.ID_MATERIAL_SHININESS_EXP) {
            Reader3ds.currentAmount = 0;
            Reader3ds.processSubChunks(is, currentChunk, level, 6); // Skip current chunk header
            if (Reader3ds.currentBuildingMaterial !== null) {
                Reader3ds.currentBuildingMaterial = Reader3ds.currentBuildingMaterial.withPhongExponent(
                    Reader3ds.currentAmount,
                );
            }
        } else if (
            id === _Reader3dsChunk.ID_MATERIAL_AMBIENT ||
            id === _Reader3dsChunk.ID_MATERIAL_DIFFUSE ||
            id === _Reader3dsChunk.ID_MATERIAL_SPECULAR
        ) {
            //-------------------------------------------------------------
            Reader3ds.currentColor = new ColorRgb();
            Reader3ds.processSubChunks(is, currentChunk, level, 6); // Skip current chunk header
            // Set color in the material
            if (Reader3ds.currentBuildingMaterial !== null) {
                const color = Reader3ds.currentColor;
                const m = Reader3ds.currentBuildingMaterial;
                if (id === _Reader3dsChunk.ID_MATERIAL_AMBIENT) {
                    Reader3ds.currentBuildingMaterial = m.withAmbient(color);
                } else if (id === _Reader3dsChunk.ID_MATERIAL_DIFFUSE) {
                    Reader3ds.currentBuildingMaterial = m.withDiffuse(color);
                } else {
                    Reader3ds.currentBuildingMaterial = m.withSpecular(color);
                }
            }
        } else if (id === _Reader3dsChunk.ID_MATERIAL_MAPPING_TABLE) {
            //-------------------------------------------------------------
            const range = new _Reader3dsMaterialMapping();
            range.materialName = PersistenceElement.readAsciiString(is);
            const numMappings = PersistenceElement.readSignedShortLE(is);
            range.associatedTriangles = new Int32Array(JavaArray.checkLength(numMappings));
            for (i = 0; i < numMappings; i++) {
                range.associatedTriangles[i] = PersistenceElement.readSignedShortLE(is);
            }
            Reader3ds.currentMaterialMappingArray!.add(range);
        } else if (id === _Reader3dsChunk.ID_MAP_LIST) {
            //-------------------------------------------------------------
            const numVerticesUVMaps = PersistenceElement.readSignedShortLE(is);
            Reader3ds.currentUTextureMapping = new Float64Array(JavaArray.checkLength(numVerticesUVMaps));
            Reader3ds.currentVTextureMapping = new Float64Array(numVerticesUVMaps);
            for (i = 0; i < Reader3ds.currentVTextureMapping.length; i++) {
                Reader3ds.currentUTextureMapping[i] = PersistenceElement.readFloatLE(is);
                Reader3ds.currentVTextureMapping[i] = PersistenceElement.readFloatLE(is);
            }
        } else if (id === _Reader3dsChunk.ID_MATERIAL_TEXTURE1) {
            //-------------------------------------------------------------
            // Prepare values
            Reader3ds.currentAmount = 0;
            Reader3ds.processSubChunks(is, currentChunk, level, 6); // Skip current chunk header

            // Texture building
            // Consider currentAmount
        } else if (id === _Reader3dsChunk.ID_MATERIAL_BUMPMAP) {
            //-------------------------------------------------------------
            // WARNING: Not implemented feature!
            if (!Reader3ds.bumpNotImplementedReported) {
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "Reader3ds.processChunk",
                    "Chunk ID_MATERIAL_BUMPMAP not implemented! " + "Further error reporting disabled.",
                );
                Reader3ds.bumpNotImplementedReported = true;
            }
            skipChunk = true;
        } else if (id === _Reader3dsChunk.ID_MATERIAL_TEXTURE2) {
            //-------------------------------------------------------------
            // WARNING: Not implemented feature!
            if (!Reader3ds.t2NotImplementedReported) {
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "Reader3ds.processChunk",
                    "Chunk ID_MATERIAL_TEXTURE2 not implemented! " + "Further error reporting disabled.",
                );
                Reader3ds.t2NotImplementedReported = true;
            }
            skipChunk = true;
        } else if (id === _Reader3dsChunk.ID_MATERIAL_WIREON) {
            //-------------------------------------------------------------
            // WARNING: Not implemented feature!
        } else if (id === _Reader3dsChunk.ID_MATERIAL_MAPOPTIONS) {
            //-------------------------------------------------------------
            // WARNING: Not implemented feature!
            PersistenceElement.readSignedShortLE(is); // dummyOptions
        } else if (
            id === _Reader3dsChunk.ID_MATERIAL_MAPFILTERBLUR ||
            id === _Reader3dsChunk.ID_MATERIAL_MAPUOFFSET ||
            id === _Reader3dsChunk.ID_MATERIAL_MAPVOFFSET
        ) {
            //-------------------------------------------------------------
            // WARNING: Not implemented feature! (blur, U and V offsets)
            PersistenceElement.readFloatLE(is);
        } else {
            //-------------------------------------------------------------
            // Trivial case: unknown chunk
            skipChunk = true;
        }

        //-----------------------------------------------------------------
        if (skipChunk) {
            if (currentChunk.length - 6 > 0) {
                is.skip(currentChunk.length - 6);
            }
        }
    }

    /** The postprocessing phase of an `ID_TRIANGLE_MESH` chunk. */
    private static finishTriangleMesh(): void {
        let i: number;
        const mesh = Reader3ds.currentTriangleMesh!;
        const positions = Reader3ds.currentVertexPositionArray!;
        const mappings = Reader3ds.currentMaterialMappingArray!;

        // Vertex processing
        const v: Vertex[] = new Array<Vertex>(positions.size());
        for (i = 0; i < v.length; i++) {
            v[i] = new Vertex(new Vector3Dd(positions.get(i)));
        }
        const uMapping = Reader3ds.currentUTextureMapping;
        for (i = 0; i < v.length && uMapping !== null && i < uMapping.length; i++) {
            v[i]!.u = uMapping[i]!;
            v[i]!.v = JavaArray.get(Reader3ds.currentVTextureMapping, i);
        }
        mesh.setVertexes(v, true, false, false, true);

        // Triangle processing
        let numMappedTriangles = 0;
        let map_i: _Reader3dsMaterialMapping;
        for (i = 0; i < mappings.size(); i++) {
            map_i = mappings.get(i);
            numMappedTriangles += map_i.associatedTriangles!.length;
        }

        if (numMappedTriangles <= 0) {
            mesh.setTriangles(Reader3ds.currentTrianglesList as Triangle[]);
        } else {
            let newTrianglesList: (Triangle | null)[];
            let newMaterials: SimpleMaterial[];
            let newTextures: (Image | null)[];
            let newMaterialRanges: number[][];
            let newTextureRanges: number[][];
            let j: number;
            let k: number;
            let textureIndex: number;
            const n = mappings.size();

            newTrianglesList = new Array<Triangle | null>(numMappedTriangles).fill(null);
            newMaterials = new Array<SimpleMaterial>(n);
            newTextures = new Array<Image | null>(n).fill(null);
            newMaterialRanges = Array.from({ length: n }, () => [0, 0]);
            newTextureRanges = Array.from({ length: n }, () => [0, 0]);

            for (i = 0, k = 0; i < n; i++) {
                map_i = mappings.get(i);
                newMaterials[i] = Reader3ds.resolveMaterial(map_i.materialName);
                textureIndex = Reader3ds.resolveMaterialIndex(map_i.materialName);
                if (textureIndex >= 0) {
                    newTextures[i] = Reader3ds.loadImagefile(Reader3ds.currentTextureFilenamesArray!.get(textureIndex));
                } else {
                    newTextures[i] = null;
                }

                // This is checkpoint A
                if (Reader3ds.currentTrianglesList === null) {
                    Logger.reportMessage(
                        null,
                        VSDK.WARNING,
                        "Reader3ds.processChunk",
                        "null currentTrianglesList at checkpoint A.",
                    );
                }

                const associated = map_i.associatedTriangles!;
                for (j = 0; j < associated.length; j++) {
                    if (k >= newTrianglesList.length) {
                        Logger.reportMessage(
                            null,
                            VSDK.WARNING,
                            "Reader3ds.processChunk",
                            "k to large at checkpoint A.",
                        );
                    }
                    const triangles = Reader3ds.currentTrianglesList;
                    if (triangles === null) {
                        // currentTrianglesList.length on a null array
                        JavaArray.get(triangles, 0);
                    }
                    if (associated[j]! >= triangles!.length) {
                        Logger.reportMessage(
                            null,
                            VSDK.WARNING,
                            "Reader3ds.processChunk",
                            "map to large at checkpoint A.",
                        );
                    }
                    JavaArray.set(newTrianglesList, k, JavaArray.get(triangles, associated[j]!));
                    k++;
                }
                newMaterialRanges[i]![0] = k;
                newMaterialRanges[i]![1] = i;
                newTextureRanges[i]![0] = k;
                if (newTextures[i] === null) {
                    newTextureRanges[i]![1] = 0;
                } else {
                    newTextureRanges[i]![1] = i + 1;
                }
            }
            mesh.setTriangles(newTrianglesList as Triangle[]);
            mesh.setMaterials(newMaterials);
            mesh.setTextures(newTextures as Image[]);
            mesh.setMaterialRanges(newMaterialRanges);
            mesh.setTextureRanges(newTextureRanges);
            Reader3ds.currentTrianglesList = null;
        }

        // Mesh adition to environment
        mesh.calculateNormals();
        Reader3ds.addThing(mesh, Reader3ds.currentSimpleBodiesArray);
    }

    public static importEnvironment(
        is: InputStream,
        pathname: string,
        sourcename: string,
        inoutSimpleScene: SimpleScene,
    ): void {
        //-----------------------------------------------------------------
        const simpleBodiesArray = inoutSimpleScene.getSimpleBodies();

        //-----------------------------------------------------------------
        const chunk = new _Reader3dsChunk();

        Reader3ds.currentSimpleBodiesArray = simpleBodiesArray;
        Reader3ds.currentMaterialArray = new ArrayList<SimpleMaterial>();
        Reader3ds.currentTextureFilenamesArray = new ArrayList<string | null>();

        Reader3ds.workingDirectory = pathname;

        //- Main level chunk hierarchy processing -------------------------
        chunk.readHeader(is);

        if (chunk.id !== _Reader3dsChunk.ID_MAIN) {
            const e = new Exception(
                '"' + sourcename + "\" is not a 3DS format file, doesn't start with 0x4D4D " + "header chunk.",
            );
            throw e;
        }

        Reader3ds.processChunk(is, chunk, null, 0);

        //- Free resources and mark unused memory area for garbage collection
        is.close();
        Reader3ds.currentVertexPositionArray = null;
        Reader3ds.currentMaterialMappingArray = null;
        Reader3ds.currentTriangleMesh = null;
        Reader3ds.currentTrianglesList = null;
        Reader3ds.currentBuildingMaterial = null;
        Reader3ds.currentTextureFilename = null;
        Reader3ds.currentColor = null;
        Reader3ds.currentMaterialArray = null;
        Reader3ds.currentTextureFilenamesArray = null;
        Reader3ds.currentSimpleBodiesArray = null;
        Reader3ds.workingDirectory = null;
    }
}
