import { BuildingScene } from "./BuildingScene";
import { RadiosityMesh } from "./RadiosityMesh";
import { INTERIOR, LIT_INTERIOR, LIT_MESH, MESH } from "./testBuilding";

const fileOf = (points: string, colors: string, faces: string): Uint8Array =>
    new TextEncoder().encode(`#VRML V2.0 utf8
Transform {
  rotation -1 0 0 1.5708
  children [
    Shape {
      geometry IndexedFaceSet {
        solid TRUE
        coord Coordinate { point [ ${points} ] }
        colorPerVertex TRUE
        color Color { color [ ${colors} ] }
        coordIndex [ ${faces} ]
      }
    }
  ]
}
`);

describe("RadiosityMesh", () => {
    // The arrays of the encoder of the tests are not the ones of the page, and Vitral does not take them
    beforeAll(() => {
        const encoder = new TextEncoder();
        vi.stubGlobal(
            "TextEncoder",
            class {
                public encode(text: string): Uint8Array {
                    return Uint8Array.from(encoder.encode(text));
                }
            },
        );
    });
    afterAll(() => vi.unstubAllGlobals());

    it("reads the points as they are in the building, with their light", async () => {
        const arrays = await RadiosityMesh.read(
            fileOf(
                "0 0 0, 4 0 0, 4 5 0, 0 5 0, 0 0 2.7",
                "1 0 0, 0 1 0, 0 0 1, 0.5 0.5 0.5, 2 0 0",
                "0, 1, 2, 3, -1, 0, 4, 1, -1",
            ),
        );
        expect([...arrays.positions.slice(6, 9)]).toEqual([4.0, 5.0, 0.0]);
        expect([...arrays.colors.slice(8)]).toEqual([0, 0, 255, 255, 128, 128, 128, 255, 255, 0, 0, 255]);
        expect([...arrays.indexes]).toEqual([0, 1, 2, 0, 2, 3, 0, 4, 1]);
    });

    it("refuses a file without light", async () => {
        await expect(RadiosityMesh.read(new TextEncoder().encode("#VRML V2.0 utf8\n"))).rejects.toThrow("no light");
        await expect(RadiosityMesh.read(fileOf("0 0 0, 1 0 0, 1 1 0", "1 1 1", "0, 1, 2, -1"))).rejects.toThrow(
            "one color",
        );
    });

    it("keeps apart the pieces of the openings of the outer walls", () => {
        const openings = new BuildingScene(LIT_INTERIOR, LIT_MESH).listOuterOpenings();
        expect(openings.length).toBeGreaterThan(0);
        const { outline, bottom, top } = openings[0];
        const x = (outline[0].x + outline[2].x) / 2.0;
        const y = (outline[0].y + outline[2].y) / 2.0;
        const z = (bottom + top) / 2.0;
        const mesh = new RadiosityMesh(
            {
                // In the opening, and in the middle of the floor
                positions: new Float32Array([x, y, z, x + 0.01, y, z, x, y, z + 0.01, 1, 2, 0, 2, 2, 0, 2, 3, 0]),
                colors: new Uint8Array(24),
                indexes: new Uint32Array([0, 1, 2, 3, 4, 5]),
            },
            new BuildingScene(LIT_INTERIOR, LIT_MESH),
        );
        expect([...mesh.indexes]).toEqual([3, 4, 5, 0, 1, 2]);
        const used = mesh.getParts().filter(({ count }) => count > 0);
        expect(used.map(({ first, count }) => [first, count])).toEqual([
            [0, 3],
            [3, 3],
        ]);
        expect(used[0].outward).toBeNull();
        expect(used[1].outward!.dotProduct(openings[0].outward)).toBeGreaterThan(0.0);
        expect(new BuildingScene(INTERIOR, MESH).listOuterOpenings().length).toBe(1);
    });
});
