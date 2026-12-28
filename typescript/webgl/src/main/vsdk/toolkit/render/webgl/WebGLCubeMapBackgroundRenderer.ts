import {
    ArrayList,
    ColorRgb,
    Matrix4x4d,
    RendererConfiguration,
    RGBImageUncompressed,
    RGBPixel,
    SimpleMaterial,
    TriangleMesh,
    Vector3Dd,
    type Camera,
    type CubeMapBackground,
    type RGBAImageUncompressed,
} from "@vitral/base";
import { WebGLChainedRenderer } from "./WebGLChainedRenderer.js";
import { WebGLGeometryRenderer } from "./WebGLGeometryRenderer.js";
import { Mipmaps } from "./WebGLImageUploader.js";
import { WebGLRGBImageUncompressedRenderer } from "./WebGLRGBImageUncompressedRenderer.js";

/**
Port of `cpp/opengl4` `OpenGL4CubeMapBackgroundRenderer`.

Draws a CubeMapBackground of VITRAL: its six faces, textured without light,
on a cube around the camera (inside its near and far planes), and then
clears the depth buffer, so that what is drawn next covers it. Each face is
shown as CubeMapBackground.colorInDireccion reads it. It is the first link of
a chain of renderers (WebGLChainedRenderer): the next links draw the scene in
front of it.

The mesh renderer of VITRAL takes RGB textures: the constructor makes RGB
copies of the RGBA faces, that do not follow later changes of them. Their GPU
copies are kept by VITRAL (see WebGLDoomRenderer.dispose).
*/
export class WebGLCubeMapBackgroundRenderer extends WebGLChainedRenderer {
    private static readonly FACES = 6;

    private readonly faces: ArrayList<RGBImageUncompressed | null>;
    private readonly meshes: ArrayList<TriangleMesh>;
    private readonly mipmaps: Mipmaps;

    /**
    The renderer of a background, followed by a next link (or null)
    @param mipmaps where the smaller levels of the faces come from
    */
    public constructor(background: CubeMapBackground, inNext: WebGLChainedRenderer | null, mipmaps = Mipmaps.HARDWARE) {
        super(inNext);
        this.mipmaps = mipmaps;
        this.faces = new ArrayList<RGBImageUncompressed | null>();
        this.meshes = new ArrayList<TriangleMesh>();
        for (let face = 0; face < WebGLCubeMapBackgroundRenderer.FACES; face++) {
            this.faces.add(WebGLCubeMapBackgroundRenderer.rgbOf(background.getImages()[face] ?? null));
            this.meshes.add(WebGLCubeMapBackgroundRenderer.quadOf(face));
        }
    }

    /**
    The point of the cube of side 2 where the texel (u, v) of a face is, u to
    the right and v down in [0, 1], in the order of the faces of
    CubeMapBackground: front +y, right +x, back -y, left -x, down -z and up +z
    */
    private static pointOf(face: number, u: number, v: number): Vector3Dd {
        switch (face) {
            case 0:
                return new Vector3Dd(2.0 * u - 1.0, 1.0, 1.0 - 2.0 * v);
            case 1:
                return new Vector3Dd(1.0, 1.0 - 2.0 * u, 1.0 - 2.0 * v);
            case 2:
                return new Vector3Dd(1.0 - 2.0 * u, -1.0, 1.0 - 2.0 * v);
            case 3:
                return new Vector3Dd(-1.0, 2.0 * u - 1.0, 1.0 - 2.0 * v);
            case 4:
                return new Vector3Dd(2.0 * u - 1.0, 1.0 - 2.0 * v, -1.0);
            default:
                return new Vector3Dd(2.0 * u - 1.0, 2.0 * v - 1.0, 1.0);
        }
    }

    /**
    The face as a quad facing the center of the cube
    */
    private static quadOf(face: number): TriangleMesh {
        const corners: readonly (readonly number[])[] = [
            [0.0, 1.0],
            [1.0, 1.0],
            [1.0, 0.0],
            [0.0, 0.0],
        ];
        const mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(4);
        mesh.initVertexUvsArray();
        const positions = mesh.getVertexPositions()!;
        const uvs = mesh.getVertexUvs()!;
        for (let i = 0; i < 4; i++) {
            const point = WebGLCubeMapBackgroundRenderer.pointOf(face, corners[i]![0]!, corners[i]![1]!);
            positions[3 * i] = point.x();
            positions[3 * i + 1] = point.y();
            positions[3 * i + 2] = point.z();
            uvs[2 * i] = corners[i]![0]!;
            // The rows of the images of VITRAL go up from t = 0
            uvs[2 * i + 1] = 1.0 - corners[i]![1]!;
        }
        mesh.initTriangleArrays(2);
        const triangles = mesh.getTriangleIndexes()!;
        const indexes: readonly number[] = [0, 1, 2, 0, 2, 3];
        for (let i = 0; i < 6; i++) {
            triangles[i] = indexes[i]!;
        }
        mesh.calculateNormals();
        return mesh;
    }

    /**
    An RGB copy of the image, or null
    */
    private static rgbOf(image: RGBAImageUncompressed | null): RGBImageUncompressed | null {
        if (image === null) {
            return null;
        }
        const copy = new RGBImageUncompressed();
        copy.init(image.getXSize(), image.getYSize());
        for (let y = 0; y < image.getYSize(); y++) {
            for (let x = 0; x < image.getXSize(); x++) {
                const pixel = new RGBPixel();
                image.getPixelRgb(x, y, pixel);
                copy.putPixel(x, y, pixel.getR(), pixel.getG(), pixel.getB());
            }
        }
        return copy;
    }

    /**
    Draws the faces when the textures of the configuration are on; nothing otherwise
    */
    protected async drawElements(
        gl: WebGL2RenderingContext,
        camera: Camera | null,
        quality: RendererConfiguration | null,
    ): Promise<void> {
        if (camera === null || quality === null || !quality.isTextureSet()) {
            return;
        }
        const plain = new RendererConfiguration();
        plain.setSurfaces(true);
        plain.setWires(false);
        plain.setPoints(false);
        plain.setTexture(true);
        plain.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
        const white = new SimpleMaterial(
            "background",
            new ColorRgb(0.0, 0.0, 0.0),
            new ColorRgb(1.0, 1.0, 1.0),
            new ColorRgb(0.0, 0.0, 0.0),
            false,
            0.0,
            0.0,
            1.0,
            1.0,
        );
        // Inside the near plane and the far plane, from the center to a corner
        const half = 2.0 * camera.getNearPlaneDistance();
        const center = camera.getPosition();
        const place = new Matrix4x4d().translation(center).multiply(new Matrix4x4d().scale(half, half, half));
        for (let face = 0; face < WebGLCubeMapBackgroundRenderer.FACES; face++) {
            if (this.faces.get(face) !== null) {
                // The first time, it makes the texture that the renderer of the mesh finds
                WebGLRGBImageUncompressedRenderer.activate(gl, this.faces.get(face), 0, this.mipmaps);
                await WebGLGeometryRenderer.draw(
                    gl,
                    this.meshes.get(face),
                    camera,
                    null,
                    white,
                    plain,
                    this.faces.get(face),
                    null,
                    place,
                );
            }
        }
        gl.clear(gl.DEPTH_BUFFER_BIT);
    }

    /**
    The GPU copies of the faces and of their meshes are kept by VITRAL
    */
    protected releaseElements(_gl: WebGL2RenderingContext): void {}
}
