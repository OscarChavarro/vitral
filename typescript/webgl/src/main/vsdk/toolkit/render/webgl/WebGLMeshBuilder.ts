import { TriangleArrayBuilder } from "@vitral/base";
import { WebGLMesh } from "./WebGLMeshRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.Jogl4MeshBuilder`.

Builds a `WebGLMesh` from the triangles of a tessellated surface, with
tangents and binormals for bump mapping: the triangles and their arrays come
from `TriangleArrayBuilder`, of `@vitral/base`.
*/
export class WebGLMeshBuilder extends TriangleArrayBuilder {
    public constructor(characteristicSize: number) {
        super(characteristicSize, true);
    }

    /**
    @return a new mesh with the triangles added
    */
    public build(): WebGLMesh {
        return WebGLMeshBuilder.toMesh(this.buildArrays())!;
    }

    /**
    @param a triangle arrays with tangent frames (i.e. from
    `GeometryTessellator.tessellate(geometry, true)`), or null
    @return a new mesh with the arrays, or null if there are none
    */
    public static toMesh(a: TriangleArrayBuilder.TriangleArrays | null): WebGLMesh | null {
        if (a === null) {
            return null;
        }
        const mesh = new WebGLMesh(
            a.getPositions(),
            a.getNormals(),
            a.getUvs(),
            a.getTangents()!,
            a.getBiNormals()!,
            a.getCharacteristicSize(),
        );

        mesh.setFrontVertexCount(a.getFrontVertexCount());
        return mesh;
    }
}
