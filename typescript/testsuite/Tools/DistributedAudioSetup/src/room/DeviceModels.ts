import { ColorRgb, SimpleMaterial, TriangleMesh } from "@vitral/base";
import type { DeviceKind } from "./Device";
import type { SolidMeshArrays } from "./SolidMesh";
import type { SurfaceFinish } from "./SolidParts";

/** What has a model: the devices, and the head of a set of microphones */
export type ModelKind = DeviceKind | "head";

/** What `deviceModels.worker.ts` sends for each kind */
export interface DeviceModelMessage {
    readonly kind: ModelKind;
    readonly parts: readonly (SolidMeshArrays & { readonly finish: SurfaceFinish })[];
}

/** A piece of the model of a device, ready to draw */
export interface DeviceModelPart {
    readonly mesh: TriangleMesh;
    readonly material: SimpleMaterial;
}

/**
The models of the devices, one for each kind, which all the devices of that kind share. They are made in a worker:
until they arrive, `partsOf` gives an empty list.
*/
export class DeviceModels {
    private readonly models = new Map<ModelKind, readonly DeviceModelPart[]>();

    public partsOf(kind: ModelKind): readonly DeviceModelPart[] {
        return this.models.get(kind) ?? [];
    }

    /** Takes the model of a kind */
    public add(message: DeviceModelMessage): void {
        this.models.set(
            message.kind,
            message.parts.map((part) => ({
                mesh: DeviceModels.meshOf(part),
                material: DeviceModels.materialOf(part.finish),
            })),
        );
    }

    /**
    Makes the models.
    @param changed called when there is a new model
    @param failed called when they can not be made
    @returns a function that stops it
    */
    public load(changed: () => void, failed: (message: string) => void): () => void {
        const worker = new Worker(new URL("./deviceModels.worker", import.meta.url), { type: "module" });
        worker.onmessage = (event: MessageEvent<DeviceModelMessage>): void => {
            this.add(event.data);
            changed();
        };
        worker.onerror = (event): void => failed("The models of the devices could not be made: " + event.message);
        return () => worker.terminate();
    }

    private static meshOf(arrays: SolidMeshArrays): TriangleMesh {
        const vertexCount = arrays.positions.length / 3;
        const mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(vertexCount);
        mesh.initVertexNormalsArray();
        mesh.initTriangleArrays(vertexCount / 3);
        mesh.getVertexPositions()!.set(arrays.positions);
        mesh.getVertexNormals()!.set(arrays.normals);
        mesh.getTriangleIndexes()!.set(Int32Array.from({ length: vertexCount }, (_, i) => i));
        return mesh;
    }

    private static materialOf(finish: SurfaceFinish): SimpleMaterial {
        const [red, green, blue] = finish.color;
        return new SimpleMaterial()
            .withAmbient(new ColorRgb(0.35 * red, 0.35 * green, 0.35 * blue))
            .withDiffuse(new ColorRgb(red, green, blue))
            .withSpecular(new ColorRgb(finish.shine, finish.shine, finish.shine))
            .withPhongExponent(finish.phongExponent);
    }
}
