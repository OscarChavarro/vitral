package vsdk.toolkit.render.jogl.doom;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.environment.scene.doom.DoomSurface;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomPictureAnimationRange;
import vsdk.toolkit.render.GeometryTessellator;
import vsdk.toolkit.render.TriangleArrayBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;

/**
Java port of `WebGLDoomSurfaceListRenderer` (TypeScript).

Draws some surfaces of a map of the Doom engine (a DoomMapSurfaces, such as the
ones of a sector, `DoomMapSurfaces.ofSector`) with the images of the map, as
the chain of Jogl4DoomRenderer draws all of them: one mesh for each kind,
image, light level and scroll, tinted as the floors, the ceilings and the
walls of that chain when the textures are off or the image is missing, with
the animated images and the walls that scroll as they are at a tic. It is not
a link of a chain: its owner draws it with the configuration it wants, so
that a part of a map may be drawn in another way than the rest.

It keeps the GPU copies of its meshes: release them with the OpenGL context
current before dropping it.
*/
public class Jogl4DoomSurfaceListRenderer
{
    /** The tints of the floors, the ceilings and the walls, as their renderers have them */
    private static final ColorRgb FLOOR_TINT = new ColorRgb(1.0, 0.85, 0.7);
    private static final ColorRgb CEILING_TINT = new ColorRgb(0.75, 0.8, 1.0);
    private static final ColorRgb WALL_TINT = new ColorRgb(0.9, 0.9, 0.9);

    private final Jogl4DoomImageRenderer images;
    private final ArrayList<Jogl4DoomSurfaceRenderer.Piece> pieces;
    private int triangleCount;

    /**
    @param surfaces the surfaces to draw, as they are now
    @param inImages the images of the map, which must outlive the renderer
    */
    public Jogl4DoomSurfaceListRenderer(DoomMapSurfaces surfaces, Jogl4DoomImageRenderer inImages)
    {
        images = inImages;
        pieces = new ArrayList<Jogl4DoomSurfaceRenderer.Piece>();
        triangleCount = 0;
        final int[] kinds = {DoomSurface.FLOOR, DoomSurface.CEILING, DoomSurface.WALL};
        for ( int i = 0; i < kinds.length; i++ ) {
            build(surfaces, kinds[i]);
        }
    }

    public int getTriangleCount()
    {
        return triangleCount;
    }

    /**
    Whether some surface scrolls
    */
    public boolean hasScrollingSurfaces()
    {
        for ( int i = 0; i < pieces.size(); i++ ) {
            if ( pieces.get(i).isScrolling() ) {
                return true;
            }
        }
        return false;
    }

    /**
    Whether some image is a frame of an animation, which changes every DoomPictureAnimationRange.TICS_PER_FRAME tics
    */
    public boolean hasAnimatedImages()
    {
        for ( int i = 0; i < pieces.size(); i++ ) {
            final int image = pieces.get(i).getImage();
            if ( images.frameAt(image, DoomPictureAnimationRange.TICS_PER_FRAME) != images.frameAt(image, 0) ) {
                return true;
            }
        }
        return false;
    }

    /**
    The meshes of the surfaces of a kind, one for each image, light level and scroll
    */
    private void build(DoomMapSurfaces surfaces, int kind)
    {
        final int levels = DoomMapSurfaces.LIGHT_LEVELS;
        // The batch of each image (the first one for no image), light level and scroll, or -1
        ArrayList<Integer> batchOf = new ArrayList<Integer>();
        for ( int i = 0; i < 2 * (images.getImageCount() + 1) * levels; i++ ) {
            batchOf.add(-1);
        }
        ArrayList<Jogl4DoomSurfaceRenderer.Batch> batches = new ArrayList<Jogl4DoomSurfaceRenderer.Batch>();
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            final DoomSurface surface = surfaces.getSurface(i);
            if ( surface.getKind() != kind ) {
                continue;
            }
            final int image = images.imageOf(surface);
            final int slot = 2 * ((image + 1) * levels + surface.getLightLevel()) + (surface.isScrolling() ? 1 : 0);
            if ( batchOf.get(slot) < 0 ) {
                batchOf.set(slot, batches.size());
                batches.add(new Jogl4DoomSurfaceRenderer.Batch(image, surface.getLightLevel(),
                    surface.isScrolling()));
            }
            final RGBImageUncompressed picture = images.getImage(image);
            batches.get(batchOf.get(slot)).addSurface(surface, picture == null ? 0 : picture.getXSize(),
                picture == null ? 0 : picture.getYSize());
        }
        final ColorRgb tint = kind == DoomSurface.FLOOR ? FLOOR_TINT :
            kind == DoomSurface.CEILING ? CEILING_TINT : WALL_TINT;
        for ( int i = 0; i < batches.size(); i++ ) {
            final Jogl4DoomSurfaceRenderer.Batch batch = batches.get(i);
            final TriangleMesh mesh = batch.toMesh();
            final RGBImageUncompressed picture = images.getImage(batch.getImage());
            triangleCount += mesh.getNumTriangles();
            pieces.add(new Jogl4DoomSurfaceRenderer.Piece(mesh, batch.getImage(),
                texturedMaterialOf(batch.getLightLevel()), plainMaterialOf(tint, batch.getLightLevel()),
                batch.isScrolling() && picture != null ? picture.getXSize() : 0));
        }
    }

    /**
    A light level of 0 still shows the surface a little
    */
    private static double levelOf(int light)
    {
        return 0.1 + 0.9 * light / (DoomMapSurfaces.LIGHT_LEVELS - 1.0);
    }

    private static SimpleMaterial plainMaterialOf(ColorRgb tint, int light)
    {
        final double level = levelOf(light);
        final ColorRgb color = new ColorRgb(tint.r() * level, tint.g() * level, tint.b() * level);
        return new SimpleMaterial("doom", new ColorRgb(0.4 * color.r(), 0.4 * color.g(), 0.4 * color.b()),
            new ColorRgb(0.7 * color.r(), 0.7 * color.g(), 0.7 * color.b()), new ColorRgb(0.0, 0.0, 0.0), false,
            0.0, 0.0, 1.0, 1.0);
    }

    private static SimpleMaterial texturedMaterialOf(int light)
    {
        final double level = levelOf(light);
        return new SimpleMaterial("doom", new ColorRgb(0.4 * level, 0.4 * level, 0.4 * level),
            new ColorRgb(level, level, level), new ColorRgb(0.0, 0.0, 0.0), false, 0.0, 0.0, 1.0, 1.0);
    }

    /**
    Draws the surfaces with a configuration, with the images as they are at a tic, from 0. PRE: an OpenGL 4 context
    is current.
    */
    public void draw(GL4 gl, Camera camera, RendererConfiguration quality, int tic)
    {
        final Matrix4x4d identity = new Matrix4x4d();
        for ( int i = 0; i < pieces.size(); i++ ) {
            final Jogl4DoomSurfaceRenderer.Piece piece = pieces.get(i);
            if ( quality.isTextureSet() && piece.scrollTo(tic) && piece.getGpuMesh() != null ) {
                Jogl4MeshRenderer.release(gl, piece.getGpuMesh());
                piece.setGpuMesh(null);
            }
            if ( piece.getGpuMesh() == null ) {
                final TriangleArrayBuilder.TriangleArrays arrays =
                    GeometryTessellator.tessellate(piece.getGeometry(), true);
                piece.setGpuMesh(Jogl4MeshBuilder.toMesh(arrays));
                if ( piece.getGpuMesh() == null ) {
                    continue;
                }
            }
            final RGBImageUncompressed texture = quality.isTextureSet() ?
                images.activate(gl, images.frameAt(piece.getImage(), tic)) : null;
            Jogl4MeshRenderer.draw(gl, piece.getGpuMesh(), piece.getGeometry(), camera, (Light)null,
                texture != null ? piece.getTexturedMaterial() : piece.getPlainMaterial(),
                quality, texture, null, identity);
        }
    }

    /**
    Releases the GPU copies of the meshes. PRE: the OpenGL context that drew them is current.
    */
    public void release(GL4 gl)
    {
        for ( int i = 0; i < pieces.size(); i++ ) {
            final Jogl4DoomSurfaceRenderer.Piece piece = pieces.get(i);
            if ( piece.getGpuMesh() != null ) {
                Jogl4MeshRenderer.release(gl, piece.getGpuMesh());
                piece.setGpuMesh(null);
            }
        }
    }
}
