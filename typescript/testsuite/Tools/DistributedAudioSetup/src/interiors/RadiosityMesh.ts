import {
    ArrayList,
    ByteArraySource,
    ReaderWrl,
    WebPersistenceElement,
    type Vector3Dd,
    type WrlDiagnostic,
    type WrlNode,
} from "@vitral/base";
import type { BuildingScene } from "./BuildingScene";
import { Planar } from "./Planar";

/** The arrays of a solution, which go from the worker to the page without a copy */
export interface RadiosityArrays {
    /** In the coordinates of the building */
    readonly positions: Float32Array;
    /** Red, green, blue and 255 of each point, as the screen shows them */
    readonly colors: Uint8Array;
    /** Three for each triangle, counterclockwise from the air */
    readonly indexes: Uint32Array;
}

/** Triangles that are drawn together: all of them, or the ones of an opening of an outer wall */
export interface RadiosityPart {
    readonly first: number;
    readonly count: number;
    /** As in `ScenePolygon` */
    readonly outward: Vector3Dd | null;
    /** Whether they are of the furniture, which is not cut with the walls */
    readonly isLoose: boolean;
}

/**
The light of a building: a mesh with a color in each point, which already has the light.

The points of the file are the ones of the model that was computed. The file also has a turn, for the programs where the
height is `y`; here it is not applied.
*/
export class RadiosityMesh {
    private static readonly TOLERANCE = 1.0e-3;

    public readonly positions: Float32Array;
    public readonly colors: Uint8Array;
    /** In the order of the parts */
    public readonly indexes: Uint32Array;
    private readonly parts: RadiosityPart[] = [];

    /** @param scene the building that was computed, whose walls are cut */
    public constructor(
        arrays: RadiosityArrays,
        public readonly scene: BuildingScene,
    ) {
        this.positions = arrays.positions;
        this.colors = arrays.colors;
        this.indexes = this.sortByPart(arrays.indexes);
    }

    public getParts(): readonly RadiosityPart[] {
        return this.parts;
    }

    /** Reads the meshes of a file of VRML. It takes some seconds */
    public static async read(bytes: Uint8Array): Promise<RadiosityArrays> {
        const source = await WebPersistenceElement.open(new ByteArraySource(bytes));
        const diagnostics = new ArrayList<WrlDiagnostic>();
        const nodes = ReaderWrl.readDocument(source, diagnostics)?.getRootNodes() ?? new ArrayList<WrlNode>();
        const meshes: WrlNode[] = [];
        for (let i = 0; i < nodes.size(); i++) {
            RadiosityMesh.findMeshes(nodes.get(i), meshes);
        }
        if (ReaderWrl.hasErrors(diagnostics) || meshes.length === 0) {
            throw new Error("The file of the radiosity has no light");
        }

        const positions: number[] = [];
        const colors: number[] = [];
        const indexes: number[] = [];
        for (const mesh of meshes) {
            const first = positions.length / 3;
            const points = RadiosityMesh.numbersOf(mesh.getValue("coord").getNode(0), "point");
            const light = RadiosityMesh.numbersOf(mesh.getValue("color").getNode(0), "color");
            if (light.length !== points.length) {
                throw new Error("The file of the radiosity has not one color for each point");
            }
            for (let i = 0; i < points.length; i += 3) {
                positions.push(points[i], points[i + 1], points[i + 2]);
                colors.push(
                    ...[0, 1, 2].map((channel) => Math.round(255.0 * Math.min(Math.max(light[i + channel], 0.0), 1.0))),
                    255,
                );
            }
            RadiosityMesh.triangulate(RadiosityMesh.numbersOf(mesh, "coordIndex"), first, indexes);
        }
        return {
            positions: new Float32Array(positions),
            colors: new Uint8Array(colors),
            indexes: new Uint32Array(indexes),
        };
    }

    private static findMeshes(node: WrlNode, meshes: WrlNode[]): void {
        const type = node.getTypeName();
        if (type === "IndexedFaceSet") {
            if (node.getValue("coord").getNodeCount() > 0 && node.getValue("color").getNodeCount() > 0) {
                meshes.push(node);
            }
            return;
        }
        const field = type === "Shape" ? "geometry" : type === "Transform" || type === "Group" ? "children" : null;
        if (field !== null) {
            const children = node.getValue(field);
            for (let i = 0; i < children.getNodeCount(); i++) {
                RadiosityMesh.findMeshes(children.getNode(i), meshes);
            }
        }
    }

    private static numbersOf(node: WrlNode, field: string): readonly number[] {
        const value = node.getValue(field);
        return Array.from({ length: value.getNumberCount() }, (_, i) => value.getNumber(i));
    }

    /** @param faces the points of each face, which is convex, and -1 */
    private static triangulate(faces: readonly number[], first: number, indexes: number[]): void {
        let start = 0;
        for (let i = 0; i <= faces.length; i++) {
            if (i === faces.length || faces[i] < 0) {
                for (let k = start + 1; k + 1 < i; k++) {
                    indexes.push(first + faces[start], first + faces[k], first + faces[k + 1]);
                }
                start = i + 1;
            }
        }
    }

    /** Puts together the triangles of the furniture, and the ones of each opening of an outer wall, hidden with it */
    private sortByPart(indexes: Uint32Array): Uint32Array {
        const openings = this.scene.listOuterOpenings();
        const boxes = this.scene.listFurnitureBoxes();
        const groups: number[][] = [[], ...openings.map(() => []), []];
        for (let i = 0; i < indexes.length; i += 3) {
            const corners = [indexes[i], indexes[i + 1], indexes[i + 2]];
            const [x, y, z] = [0, 1, 2].map(
                (axis) => corners.reduce((sum, corner) => sum + this.positions[3 * corner + axis], 0.0) / 3.0,
            );
            const found = openings.findIndex(
                ({ outline, bottom, top }) =>
                    z > bottom - RadiosityMesh.TOLERANCE &&
                    z < top + RadiosityMesh.TOLERANCE &&
                    Planar.isInside(outline, { x, y }, RadiosityMesh.TOLERANCE),
            );
            const isLoose =
                found < 0 &&
                boxes.some(({ lowest, highest }) =>
                    [lowest.x(), lowest.y(), lowest.z(), -highest.x(), -highest.y(), -highest.z()].every(
                        (limit, k) => limit < [x, y, z, -x, -y, -z][k] + RadiosityMesh.TOLERANCE,
                    ),
                );
            groups[isLoose ? groups.length - 1 : found + 1].push(...corners);
        }

        const sorted = new Uint32Array(indexes.length);
        let first = 0;
        groups.forEach((group, i) => {
            sorted.set(group, first);
            this.parts.push({
                first,
                count: group.length,
                outward: openings[i - 1]?.outward ?? null,
                isLoose: i === groups.length - 1,
            });
            first += group.length;
        });
        return sorted;
    }
}
