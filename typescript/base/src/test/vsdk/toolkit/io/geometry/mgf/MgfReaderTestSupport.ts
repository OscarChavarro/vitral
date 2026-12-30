// Port of java/base/src/test/vsdk/toolkit/io/geometry/mgf/MgfReaderTestSupport.java.
import { Cie } from "vsdk/toolkit/common/color/Cie.js";
import type { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import type { PersistenceElement } from "vsdk/toolkit/io/PersistenceElement.js";
import { MgfIncludeResolver } from "vsdk/toolkit/io/geometry/mgf/MgfIncludeResolver.js";
import { MgfMaterial } from "vsdk/toolkit/io/geometry/mgf/MgfMaterial.js";
import { MgfMaterialConverter } from "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.js";
import type { MgfMaterialDefinition } from "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.js";
import { MgfReader } from "vsdk/toolkit/io/geometry/mgf/MgfReader.js";
import { MgfReaderConfiguration } from "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.js";
import { MgfSceneBuilder } from "vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder.js";
import type { MgfWarningReporter } from "vsdk/toolkit/io/geometry/mgf/MgfWarningReporter.js";

/**
A material as the reader defined it: the MGF material of its
MgfMaterialDefinition, and the lobes the default MgfMaterialConverter makes
of it
*/
export class MgfMaterialRecord {
    name = "";
    mgf = new MgfMaterial();
    hasEmission = false;
    hasReflection = false;
    hasTransmission = false;
    // Diffuse and non diffuse RGB of each lobe, and its exponent
    emissionDiffuse = [0.0, 0.0, 0.0];
    reflectionDiffuse = [0.0, 0.0, 0.0];
    reflectionSpecular = [0.0, 0.0, 0.0];
    reflectionExponent = 0.0;
    transmissionDiffuse = [0.0, 0.0, 0.0];
    transmissionSpecular = [0.0, 0.0, 0.0];
    transmissionExponent = 0.0;
    refractionIndexReal = 1.0;
    refractionIndexImaginary = 0.0;
    sided = false;
}

/**
A face as the reader gave it: its vertex positions and normals (resolved from
the handles when the face was given), the mirroring flag, whether it has a
back face twin, and the material handle selected when it was given
*/
export class MgfFaceRecord {
    points: Vector3Dd[] = [];
    normals: Vector3Dd[] = [];
    hasNormal: boolean[] = [];
    reversed = false;
    withBackFace = false;
    material = -1;
}

// One open level: the scene or an object
class Level {
    hasList = false;
    geometries = 0;
}

/**
What the reader gave a scene builder while reading one scene: every call is
recorded. Its answers are those of RenderPark's builder, where the reader
comes from: vertex and material handles in creation order, a surface kept
when it has faces, objects nested at most MAXIMUM_OBJECT_DEPTH deep, and an
object closed with geometry when it kept a surface or an object and the
enclosing level has held one surface already (RenderPark creates the list of
a level at its first surface end).
*/
export class MgfSceneRecord implements MgfSceneBuilder {
    private static readonly MAXIMUM_OBJECT_DEPTH = 100;

    private readonly converter = new MgfMaterialConverter();
    private selectedMaterial = -1;
    private facesInSurface = 0;
    private currentLevel = new Level();
    private readonly openLevels: Level[] = [];
    // Vertex of each handle given
    private readonly handlePoints: Vector3Dd[] = [];
    private readonly handleNormals: Vector3Dd[] = [];
    private readonly handleHasNormal: boolean[] = [];

    materials: MgfMaterialRecord[] = [];
    faces: MgfFaceRecord[] = [];
    addedVertices = 0;
    keptSurfaces = 0;
    // Object name given with each kept surface
    keptSurfaceNames: string[] = [];
    openedObjects = 0;
    closedObjects = 0;

    private static copyColor(color: ColorRgb, out: number[]): void {
        out[0] = color.getR();
        out[1] = color.getG();
        out[2] = color.getB();
    }

    public defineMaterial(definition: MgfMaterialDefinition, _warnings: MgfWarningReporter): number {
        const record = new MgfMaterialRecord();
        record.name = definition.getName();
        record.mgf = new MgfMaterial(definition.getMaterial());
        const material = this.converter.convert(definition, null);
        const emission = material.getEmission();
        if (emission !== null) {
            record.hasEmission = true;
            MgfSceneRecord.copyColor(emission.getDiffuse(), record.emissionDiffuse);
        }
        const reflection = material.getReflection();
        if (reflection !== null) {
            record.hasReflection = true;
            MgfSceneRecord.copyColor(reflection.getDiffuse(), record.reflectionDiffuse);
            MgfSceneRecord.copyColor(reflection.getNonDiffuse(), record.reflectionSpecular);
            record.reflectionExponent = reflection.getExponent();
        }
        const transmission = material.getTransmission();
        if (transmission !== null) {
            record.hasTransmission = true;
            MgfSceneRecord.copyColor(transmission.getDiffuse(), record.transmissionDiffuse);
            MgfSceneRecord.copyColor(transmission.getNonDiffuse(), record.transmissionSpecular);
            record.transmissionExponent = transmission.getExponent();
        }
        record.refractionIndexReal = material.getStoredRefractionIndexReal();
        record.refractionIndexImaginary = material.getStoredRefractionIndexImaginary();
        record.sided = definition.isSided();
        this.materials.push(record);
        return this.materials.length - 1;
    }

    public selectMaterial(materialHandle: number): void {
        this.selectedMaterial = materialHandle;
    }

    public beginSurface(): void {
        this.facesInSurface = 0;
    }

    public endSurface(objectName: string): boolean {
        this.currentLevel.hasList = true;
        const kept = this.facesInSurface > 0;
        this.facesInSurface = 0;
        if (kept) {
            this.currentLevel.geometries++;
            this.keptSurfaces++;
            this.keptSurfaceNames.push(objectName);
        }
        return kept;
    }

    public beginObject(): boolean {
        this.openedObjects++;
        if (this.openLevels.length >= MgfSceneRecord.MAXIMUM_OBJECT_DEPTH) {
            return false;
        }
        this.openLevels.push(this.currentLevel);
        this.currentLevel = new Level();
        return true;
    }

    public endObject(): number {
        this.closedObjects++;
        const withGeometry = this.currentLevel.hasList && this.currentLevel.geometries > 0;
        if (this.openLevels.length === 0) {
            this.currentLevel = new Level();
            return MgfSceneBuilder.OBJECT_STACK_UNDERFLOW;
        }
        this.currentLevel = this.openLevels.pop()!;
        if (withGeometry && this.currentLevel.hasList) {
            this.currentLevel.geometries++;
            return MgfSceneBuilder.OBJECT_CLOSED_WITH_GEOMETRY;
        }
        return MgfSceneBuilder.OBJECT_CLOSED_EMPTY;
    }

    public beginScene(): void {
        this.currentLevel = new Level();
        this.currentLevel.hasList = true;
        this.openLevels.length = 0;
    }

    public endScene(): void {}

    public addVertex(point: Vector3Dd, normal: Vector3Dd | null): number {
        this.addedVertices++;
        this.handlePoints.push(point);
        this.handleNormals.push(normal !== null ? normal : new Vector3Dd(0.0, 0.0, 0.0));
        this.handleHasNormal.push(normal !== null);
        return this.handlePoints.length - 1;
    }

    public addBackVertex(_vertexHandle: number): void {}

    public addFace(numberOfVertices: number, vertexHandles: number[], reversed: boolean, withBackFace: boolean): void {
        const face = new MgfFaceRecord();
        for (let i = 0; i < numberOfVertices; i++) {
            face.points.push(this.handlePoints[vertexHandles[i]!]!);
            face.normals.push(this.handleNormals[vertexHandles[i]!]!);
            face.hasNormal.push(this.handleHasNormal[vertexHandles[i]!]!);
        }
        face.reversed = reversed;
        face.withBackFace = withBackFace;
        face.material = this.selectedMaterial;
        this.faces.push(face);
        this.facesInSurface++;
    }

    /** Vertex positions of a face, in the order of its orientation */
    facePoints(face: MgfFaceRecord): Vector3Dd[] {
        // A mirrored face is built with its orientation reversed
        const out = [...face.points];
        if (face.reversed) {
            out.reverse();
        }
        return out;
    }

    /** Unit normal of a face by the right hand rule over its oriented points */
    faceNormal(face: MgfFaceRecord): Vector3Dd {
        const p = this.facePoints(face);
        let sum = new Vector3Dd(0.0, 0.0, 0.0);
        for (let i = 1; i + 1 < p.length; i++) {
            sum = sum.add(p[i]!.subtract(p[0]!).crossProduct(p[i + 1]!.subtract(p[0]!)));
        }
        return sum.multiply(1.0 / sum.length());
    }

    faceArea(face: MgfFaceRecord): number {
        const p = this.facePoints(face);
        let sum = new Vector3Dd(0.0, 0.0, 0.0);
        for (let i = 1; i + 1 < p.length; i++) {
            sum = sum.add(p[i]!.subtract(p[0]!).crossProduct(p[i + 1]!.subtract(p[0]!)));
        }
        return 0.5 * sum.length();
    }

    totalArea(): number {
        let area = 0.0;
        for (const face of this.faces) {
            area += this.faceArea(face);
        }
        return area;
    }
}

/**
The files of a test, in memory: an "i" entity of one of them reads another
*/
class MemoryIncludeResolver extends MgfIncludeResolver {
    private readonly files: string[][];

    public constructor(inFiles: string[][]) {
        super();
        this.files = inFiles;
    }

    public open(name: string): PersistenceElement | null {
        for (const file of this.files) {
            if (name === file[0]) {
                const text = file[1]!;
                const bytes = new Uint8Array(text.length);
                for (let i = 0; i < text.length; i++) {
                    // ISO-8859-1
                    bytes[i] = text.charCodeAt(i) & 0xff;
                }
                return FilePersistenceElement.ofBytes(bytes);
            }
        }
        return null;
    }
}

/**
Reads MGF text, held in memory, with the reader's default configuration (or
the one given) into an MgfSceneRecord. The first file is read; the others are
there for its includes. Returns the record of the builder calls.
*/
export class MgfReaderTestSupport {
    /**
    @param files pairs [name, text], or the text of the one file "scene.mgf"
    */
    static read(files: string | string[][], configuration = new MgfReaderConfiguration()): MgfSceneRecord {
        // The reader's defaults: 4 quarter circle divisions, two-sided surfaces allowed
        const allFiles = typeof files === "string" ? [["scene.mgf", files]] : files;
        const resolver = new MemoryIncludeResolver(allFiles);
        const scene = resolver.open(allFiles[0]![0]!);
        const record = new MgfSceneRecord();
        MgfReader.read(scene, allFiles[0]![0]!, resolver, configuration, record);
        scene!.close();
        return record;
    }

    static gray(rgb: number[]): number {
        // Luminance weights of the reader's RGB space, as photometric
        // reflectances are measured
        const colorSpace = new Cie();
        return colorSpace.spectrumGray(rgb[0]!, rgb[1]!, rgb[2]!);
    }
}
