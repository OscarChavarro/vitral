import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Triangle } from "../../../environment/geometry/element/Triangle.js";
import { Vertex } from "../../../environment/geometry/element/Vertex.js";
import { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";
import { SimpleMaterial } from "../../../environment/material/SimpleMaterial.js";
import type { RGBAImageUncompressed } from "../../../media/image/RGBAImageUncompressed.js";
import type { _ReaderObjMaterialLibrary } from "./_ReaderObjMaterialLibrary.js";
import { _ReaderObjVertex } from "./_ReaderObjVertex.js";

/**
What an OBJ file gives for one object (`o` or `g`) up to the next one: the
triangles of its faces, the materials it selects and the textures it maps.
The positions, normals and texture coordinates belong to the whole file.

The material ranges of the mesh are pairs (triangle, material): the first is
(0, 0), and each later one gives the triangle where a selection ends and the
material that was selected. The texture ranges are a pair (0, texture) for
each `usemap` of the object, with 0 for no texture, after a first (0, 0), in
the order of the textures: the triangle where a texture starts is not kept.
*/
export class _ReaderObjMeshBuilder {
    private static readonly Y_UP_TO_Z_UP = new Matrix4x4d().axisRotation(
        JavaMath.toRadians(90),
        new Vector3Dd(1, 0, 0),
    );

    private readonly triangles: _ReaderObjVertex[][] = [];
    /// SHARED: materials of the material libraries read, or null for one not found; shared with the mesh of `build`
    private readonly materials: (SimpleMaterial | null)[] = [];
    /** Pairs (first triangle, material) of each material selection. */
    private readonly materialSelections: number[][] = [];
    /// BORROW: elements are textures of the OBJ read; owned at its end by the mesh group
    private readonly textures: RGBAImageUncompressed[] = [];
    /** The number of `usemap` of each texture, with 0 for no texture. */
    private readonly textureSelections: number[] = [1];

    public constructor(private name: string) {}

    public getName(): string {
        return this.name;
    }

    public setName(name: string): void {
        this.name = name;
    }

    /** Adds the fan of triangles of a polygon: (0, i - 1, i) for each i. */
    public addPolygon(corners: readonly _ReaderObjVertex[]): void {
        for (let i = 2; i < corners.length; i++) {
            this.triangles.push([corners[0]!, corners[i - 1]!, corners[i]!]);
        }
    }

    /** Selects a material from the next triangle on; null for a default. */
    /// SHARED: `materialRef`: material of a material library, or null; kept in `materials`
    public useMaterial(materialRef: SimpleMaterial | null): void {
        this.materials.push(materialRef);
        this.materialSelections.push([this.triangles.length, this.materials.length - 1]);
    }

    /**
    When the object selects no material, selects the first one of the library
    for all of it.
    */
    public useFirstMaterialOf(library: _ReaderObjMaterialLibrary): void {
        if (this.materials.length === 0 && !library.isEmpty()) {
            this.materials.push(library.first());
            this.materialSelections.push([0, 0]);
        }
    }

    /** Maps a texture from the next triangle on; null for none. */
    /// BORROW: `textureRef`: texture of the OBJ read, or null; owned at its end by the mesh group
    public useTexture(textureRef: RGBAImageUncompressed | null): void {
        let index = 0;
        if (textureRef !== null) {
            index = this.textures.indexOf(textureRef) + 1;
            if (index === 0) {
                this.textures.push(textureRef);
                this.textureSelections.push(0);
                index = this.textures.length;
            }
        }
        this.textureSelections[index]!++;
    }

    /**
    The mesh, with a vertex for each distinct corner, turned as the other
    readers turn their models: the y axis of the file becomes the z axis.
    */
    public build(
        positions: readonly Vector3Dd[],
        normals: readonly Vector3Dd[],
        textureCoordinates: readonly Vector3Dd[],
    ): TriangleMesh {
        const vertexIndexes = new Map<string, number>();
        const vertexes: Vertex[] = [];
        const meshTriangles = this.triangles.map((corners) => {
            const points = corners.map((corner) => {
                let index = vertexIndexes.get(corner.key());
                if (index === undefined) {
                    index = vertexes.length;
                    vertexIndexes.set(corner.key(), index);
                    vertexes.push(_ReaderObjMeshBuilder.vertex(corner, positions, normals, textureCoordinates));
                }
                return index;
            });
            return new Triangle(points[0]!, points[1]!, points[2]!);
        });

        const mesh = new TriangleMesh();
        mesh.setName(this.name);
        mesh.setVertexes(vertexes, true, false, false, true);
        mesh.setTriangles(meshTriangles);
        if (this.materials.length === 0) {
            this.materials.push(new SimpleMaterial().withName("default obj material").withDoubleSided(false));
        }
        mesh.setMaterials(this.materials.map((material) => material ?? new SimpleMaterial().withDoubleSided(false)));
        mesh.setMaterialRanges(this.materialRanges());
        mesh.setTextures([...this.textures]);
        mesh.setTextureRanges(this.textureRanges());
        return mesh;
    }

    /**
    The vertex of a corner; a position out of the file is its first one, and a
    missing normal or texture coordinate is 0.
    */
    private static vertex(
        corner: _ReaderObjVertex,
        positions: readonly Vector3Dd[],
        normals: readonly Vector3Dd[],
        textureCoordinates: readonly Vector3Dd[],
    ): Vertex {
        const rotation = _ReaderObjMeshBuilder.Y_UP_TO_Z_UP;
        const position = _ReaderObjVertex.resolve(corner.getPosition(), positions.length);
        const vertex = new Vertex(rotation.multiply(positions[Math.max(position, 0)]!));
        const normal = _ReaderObjVertex.resolve(corner.getNormal(), normals.length);
        vertex.setNormal(normal < 0 ? new Vector3Dd(0, 0, 0) : rotation.multiply(normals[normal]!));
        const uv = _ReaderObjVertex.resolve(corner.getTextureCoordinate(), textureCoordinates.length);
        if (uv >= 0) {
            vertex.setU(textureCoordinates[uv]!.x());
            vertex.setV(textureCoordinates[uv]!.y());
        }
        return vertex;
    }

    private materialRanges(): number[][] {
        const selections = [...this.materialSelections, [this.triangles.length, this.materials.length - 1]];
        return selections.map((selection, i) => (i === 0 ? [0, 0] : [selection[0]!, selections[i - 1]![1]!]));
    }

    private textureRanges(): number[][] {
        const ranges: number[][] = [];
        this.textureSelections.forEach((count, texture) => {
            for (let i = 0; i < count; i++) {
                ranges.push([0, texture]);
            }
        });
        return ranges;
    }
}
