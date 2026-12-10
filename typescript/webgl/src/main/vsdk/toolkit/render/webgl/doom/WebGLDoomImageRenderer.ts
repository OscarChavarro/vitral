import { ArrayList, type DoomMapMedia, type DoomSurface, type RGBImageUncompressed } from "@vitral/base";
import { WebGLImageRenderer } from "../WebGLImageRenderer.js";

/**
Port of `cpp/opengl4` `OpenGL4DoomImageRenderer`.

The images of a map of the Doom engine for the WebGL renderers of
VITRAL: an RGB copy of each wall texture and then of each flat of its media
(DoomMapMedia), numbered in that order, and their upload as textures that
repeat, as the engine repeats them. The GPU copies are kept by VITRAL (see
WebGLDoomRenderer.dispose).
*/
export class WebGLDoomImageRenderer {
    private readonly media: DoomMapMedia;
    // Null for a texture or a flat that the WAD has not
    private readonly images: ArrayList<RGBImageUncompressed | null>;
    // Whether each image was made to repeat on the GPU
    private readonly repeated: ArrayList<boolean>;

    /**
    The images of a media, which must outlive the renderer
    */
    public constructor(inMedia: DoomMapMedia) {
        this.media = inMedia;
        this.images = new ArrayList<RGBImageUncompressed | null>();
        this.repeated = new ArrayList<boolean>();
        for (let i = 0; i < this.media.getTextureNames().size(); i++) {
            const picture = this.media.getTexture(this.media.getTextureNames().get(i));
            this.images.add(picture.isEmpty() ? null : picture.exportToRgbImage(this.media.getPalette()));
        }
        for (let i = 0; i < this.media.getFlatNames().size(); i++) {
            const picture = this.media.getFlat(this.media.getFlatNames().get(i));
            this.images.add(picture.isEmpty() ? null : picture.exportToRgbImage(this.media.getPalette()));
        }
        for (let i = 0; i < this.images.size(); i++) {
            this.repeated.add(false);
        }
    }

    public getImageCount(): number {
        return this.images.size();
    }

    /**
    The image of a number, or null
    */
    public getImage(image: number): RGBImageUncompressed | null {
        return image < 0 ? null : this.images.get(image);
    }

    /**
    The number of the image of a surface, or -1 when it has none or the WAD has not it
    */
    public imageOf(surface: DoomSurface): number {
        const textures = this.media.getTextureNames();
        const names = surface.isFlat() ? this.media.getFlatNames() : textures;
        for (let i = 0; i < names.size(); i++) {
            if (names.get(i).toUpperCase() === surface.getImage().toUpperCase()) {
                const image = surface.isFlat() ? textures.size() + i : i;
                return this.images.get(image) === null ? -1 : image;
            }
        }
        return -1;
    }

    /**
    Uploads the image, the first time, and makes it repeat; the image, or null when it cannot be drawn.
    */
    public activate(gl: WebGL2RenderingContext, image: number): RGBImageUncompressed | null {
        const picture = image < 0 ? null : this.images.get(image);
        if (picture === null || this.repeated.get(image)) {
            return picture;
        }
        this.repeated.set(image, true);
        if (WebGLImageRenderer.activate(gl, picture) === null) {
            return picture;
        }
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.REPEAT);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.REPEAT);
        WebGLImageRenderer.deactivate(gl, picture);
        return picture;
    }
}
