import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { RGBColorPalette } from "../palette/RGBColorPalette.js";
import { RGBAImageUncompressed } from "../image/RGBAImageUncompressed.js";
import type { RGBImageUncompressed } from "../image/RGBImageUncompressed.js";
import { RGBPixel } from "../image/RGBPixel.js";
import type { DoomPicture } from "./DoomPicture.js";

/**
The six faces of a cube map (as CubeMapBackground of VITRAL takes them:
front +y, right +x, back -y, left -x, down -z and up +z, each one seen from
the center of the cube) that show the sky texture of a map as the engine
draws it (R_DrawPlanes): around the horizon, 1024 columns of the texture
in a turn, counterclockwise from +x, repeating it as it is narrower; up and
down, the row 100 at the horizon and 160 rows for each unit of the tangent
of the angle down, as on a screen of 320 x 200 with a field of view of 90
degrees, and the first or the last row beyond the texture.
*/
export class DoomSkyFaces {
    public static readonly FRONT = 0;
    public static readonly RIGHT = 1;
    public static readonly BACK = 2;
    public static readonly LEFT = 3;
    public static readonly DOWN = 4;
    public static readonly UP = 5;
    public static readonly FACES = 6;
    public static readonly COLUMNS_IN_A_TURN = 1024;
    public static readonly HORIZON_ROW = 100;
    public static readonly FOCAL_LENGTH = 160;

    /// OWN: each face released with this object
    private readonly faces: RGBAImageUncompressed[];

    /**
    Faces of size x size texels; an empty sky gives black faces
    */
    public constructor(sky: DoomPicture, palette: RGBColorPalette, size: number) {
        this.faces = [];
        /// OWN: released at the end of this function
        const image: RGBImageUncompressed | null = sky.isEmpty() ? null : sky.exportToRgbImage(palette);
        const pi = Math.acos(-1.0);
        for (let face = 0; face < DoomSkyFaces.FACES; face++) {
            /// OWN: handed to list `faces`
            const target = new RGBAImageUncompressed();
            this.faces.push(target);
            target.init(size, size);
            for (let y = 0; y < size; y++) {
                for (let x = 0; x < size; x++) {
                    if (image === null) {
                        target.putPixel(x, y, 0, 0, 0, 255);
                        continue;
                    }
                    const d = DoomSkyFaces.directionOf(face, (x + 0.5) / size, (y + 0.5) / size);
                    const turn = Math.atan2(d.y(), d.x()) / (2.0 * pi);
                    let column = Math.floor(turn * DoomSkyFaces.COLUMNS_IN_A_TURN);
                    column = ((column % sky.getWidth()) + sky.getWidth()) % sky.getWidth();
                    const horizontal = Math.sqrt(d.x() * d.x() + d.y() * d.y());
                    const row =
                        horizontal > 0.0
                            ? DoomSkyFaces.HORIZON_ROW - (DoomSkyFaces.FOCAL_LENGTH * d.z()) / horizontal
                            : d.z() > 0.0
                              ? 0.0
                              : sky.getHeight() - 1.0;
                    let r = Math.floor(row);
                    r = r < 0 ? 0 : r >= sky.getHeight() ? sky.getHeight() - 1 : r;
                    const texel = new RGBPixel();
                    image.getPixelRgb(column, r, texel);
                    target.putPixel(x, y, texel.getR() & 0xff, texel.getG() & 0xff, texel.getB() & 0xff, 255);
                }
            }
        }
    }

    /**
    The face, owned by this object
    */
    /// BORROW (return): face owned by this object; valid while it lives
    public getFace(face: number): RGBAImageUncompressed {
        return this.faces[face]!;
    }

    /**
    The direction from the center of the cube to the texel (u, v) of a face, u
    to the right and v down in [0, 1], as CubeMapBackground.colorInDireccion
    reads the faces
    */
    private static directionOf(face: number, u: number, v: number): Vector3Dd {
        switch (face) {
            case DoomSkyFaces.FRONT:
                return new Vector3Dd(u - 0.5, 0.5, 0.5 - v);
            case DoomSkyFaces.RIGHT:
                return new Vector3Dd(0.5, 0.5 - u, 0.5 - v);
            case DoomSkyFaces.BACK:
                return new Vector3Dd(0.5 - u, -0.5, 0.5 - v);
            case DoomSkyFaces.LEFT:
                return new Vector3Dd(-0.5, u - 0.5, 0.5 - v);
            case DoomSkyFaces.DOWN:
                return new Vector3Dd(u - 0.5, 0.5 - v, -0.5);
            default:
                return new Vector3Dd(u - 0.5, v - 0.5, 0.5);
        }
    }
}
