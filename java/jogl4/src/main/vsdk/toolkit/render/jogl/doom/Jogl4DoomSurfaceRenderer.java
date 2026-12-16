package vsdk.toolkit.render.jogl.doom;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafPolygons;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.environment.scene.doom.DoomSurface;
import vsdk.toolkit.media.RGBImageUncompressed;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.GeometryTessellator;
import vsdk.toolkit.render.TriangleArrayBuilder;
import vsdk.toolkit.render.doom.DoomSectorMeshGroups;
import vsdk.toolkit.render.jogl.Jogl4ChainedRenderer;
import vsdk.toolkit.render.jogl.Jogl4MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl4MeshRenderer;

/**
A link of the chain of renderers of a map of the Doom engine that draws the
surfaces of one kind (DoomSurface.FLOOR, CEILING or WALL) of the elements
of the map it is responsible for (sub sectors or segs), as a state of the
map (DoomMapDynamicState) says they are now. A concrete renderer says which are its
elements, the sectors each one depends on and how its surfaces are made.

Each mesh holds the surfaces of one image and one light level. With the
textures of the configuration on, its material is a gray of that level that
the image multiplies, with the textures repeated; with them off (or for a
surface whose image is missing), the tint of the renderer at that level.
Every surface faces the side the player sees it from, and its back is not
drawn.

The images that are frames of an animation, and the surfaces that scroll
(DoomSurface.isScrolling), are drawn as they are at a tic (setAnimationTic).

The elements are split in the groups of DoomSectorMeshGroups: an element
goes with the group of the first sector it depends on that has a group of
its own, or else with the static group 0. When a sector changes, the meshes
of the groups that depend on it are built again, and when a sector gets a
group of its own, every group is. The renderer keeps the GPU copies of its meshes: release them
with the OpenGL context current before dropping it.
*/
public abstract class Jogl4DoomSurfaceRenderer extends Jogl4ChainedRenderer
{
    /**
    The surfaces of one image and one light level, all of them scrolling or none, while their mesh is built
    */
    private static class Batch
    {
        private final int image;
        private final int lightLevel;
        private final boolean scrolling;
        private final ArrayList<Double> positions;
        private final ArrayList<Double> uvs;
        private final ArrayList<Integer> triangles;

        Batch()
        {
            this(-1, 0, false);
        }

        Batch(int inImage, int inLightLevel, boolean inScrolling)
        {
            image = inImage;
            lightLevel = inLightLevel;
            scrolling = inScrolling;
            positions = new ArrayList<Double>();
            uvs = new ArrayList<Double>();
            triangles = new ArrayList<Integer>();
        }

        int getImage()
        {
            return image;
        }

        int getLightLevel()
        {
            return lightLevel;
        }

        boolean isScrolling()
        {
            return scrolling;
        }

        /**
        A convex polygon, as a fan of triangles from its first vertex, its texels divided by the size of its image
        */
        void addSurface(DoomSurface surface, int width, int height)
        {
            final ArrayList<Vector3Dd> polygon = surface.getVertices();
            final ArrayList<Vector2Dd> texels = surface.getTexels();
            final int first = positions.size() / 3;
            for ( int i = 0; i < polygon.size(); i++ ) {
                positions.add(polygon.get(i).x());
                positions.add(polygon.get(i).y());
                positions.add(polygon.get(i).z());
                uvs.add(width > 0 ? texels.get(i).x / width : 0.0);
                // The rows of the images of VITRAL go up from t = 0
                uvs.add(height > 0 ? 1.0 - texels.get(i).y / height : 0.0);
            }
            for ( int i = 1; i + 1 < polygon.size(); i++ ) {
                triangles.add(first);
                triangles.add(first + i);
                triangles.add(first + i + 1);
            }
        }

        TriangleMesh toMesh()
        {
            TriangleMesh mesh = new TriangleMesh();
            mesh.initVertexPositionsArray(positions.size() / 3);
            double[] meshPositions = mesh.getVertexPositions();
            for ( int i = 0; i < positions.size(); i++ ) {
                meshPositions[i] = positions.get(i);
            }
            mesh.initVertexUvsArray();
            double[] meshUvs = mesh.getVertexUvs();
            for ( int i = 0; i < uvs.size(); i++ ) {
                meshUvs[i] = uvs.get(i);
            }
            mesh.initTriangleArrays(triangles.size() / 3);
            int[] meshTriangles = mesh.getTriangleIndexes();
            for ( int i = 0; i < triangles.size(); i++ ) {
                meshTriangles[i] = triangles.get(i);
            }
            mesh.calculateNormals();
            return mesh;
        }
    }

    /**
    A built mesh, with its GPU copy (null until it is drawn) and its materials. The texture coordinates of a scrolling
    piece move with the tics (scrollTo)
    */
    private static class Piece
    {
        private final TriangleMesh geometry;
        private Jogl4MeshRenderer.Mesh gpuMesh;
        private final int image;
        private final SimpleMaterial texturedMaterial;
        private final SimpleMaterial plainMaterial;
        // The width of the image of a scrolling piece, or 0
        private final int scrollWidth;
        private int scroll;

        Piece()
        {
            this(null, -1, new SimpleMaterial(), new SimpleMaterial(), 0);
        }

        Piece(TriangleMesh inGeometry, int inImage, SimpleMaterial inTextured, SimpleMaterial inPlain,
              int inScrollWidth)
        {
            geometry = inGeometry;
            gpuMesh = null;
            image = inImage;
            texturedMaterial = inTextured;
            plainMaterial = inPlain;
            scrollWidth = inScrollWidth;
            scroll = 0;
        }

        TriangleMesh getGeometry()
        {
            return geometry;
        }

        Jogl4MeshRenderer.Mesh getGpuMesh()
        {
            return gpuMesh;
        }

        void setGpuMesh(Jogl4MeshRenderer.Mesh mesh)
        {
            gpuMesh = mesh;
        }

        boolean isScrolling()
        {
            return scrollWidth > 0;
        }

        /**
        Moves the image of a scrolling piece to its place at a tic, one column further for each one
        @return whether the mesh changed, and then its GPU copy is old
        */
        boolean scrollTo(int tic)
        {
            final double[] uvs = geometry == null ? null : geometry.getVertexUvs();
            if ( scrollWidth <= 0 || uvs == null ) {
                return false;
            }
            final int next = tic % scrollWidth;
            if ( next == scroll ) {
                return false;
            }
            final double step = (double)(next - scroll) / scrollWidth;
            for ( int i = 0; i < uvs.length; i += 2 ) {
                uvs[i] += step;
            }
            scroll = next;
            return true;
        }

        int getImage()
        {
            return image;
        }

        SimpleMaterial getTexturedMaterial()
        {
            return texturedMaterial;
        }

        SimpleMaterial getPlainMaterial()
        {
            return plainMaterial;
        }
    }

    private final DoomMap map;
    private final DoomMapMedia media;
    private final DoomMapDynamicState state;
    private final DoomBspLeafPolygons polygons;
    private final Jogl4DoomImageRenderer images;
    private final int kind;
    private final ColorRgb tint;
    private final DoomSectorMeshGroups meshGroups;
    // The pieces of each group
    private final ArrayList<ArrayList<Piece>> groups;
    // The groups whose elements depend on each sector
    private final ArrayList<ArrayList<Integer>> touching;
    private int triangleCount;
    private int animationTic;

    /**
    The renderer of the surfaces of a kind, drawn with a tint when they have no image, with a group for each
    sector that may move (the flags of movable, as the specials of a game say).
    */
    protected Jogl4DoomSurfaceRenderer(DoomMap inMap, DoomMapMedia inMedia, DoomMapDynamicState inState,
                                       DoomBspLeafPolygons inPolygons, Jogl4DoomImageRenderer inImages,
                                       ArrayList<Boolean> movable, int inKind, ColorRgb inTint,
                                       Jogl4ChainedRenderer inNext)
    {
        super(inNext);
        map = inMap;
        media = inMedia;
        state = inState;
        polygons = inPolygons;
        images = inImages;
        kind = inKind;
        tint = inTint;
        meshGroups = new DoomSectorMeshGroups(inState, movable);
        groups = new ArrayList<ArrayList<Piece>>();
        touching = new ArrayList<ArrayList<Integer>>();
        triangleCount = 0;
        animationTic = 0;
    }

    protected DoomMap getMap()
    {
        return map;
    }

    /**
    The tic, from 0, of the animations of the images
    */
    public void setAnimationTic(int tic)
    {
        animationTic = tic;
    }

    /**
    Whether some surface scrolls
    */
    public boolean hasScrollingSurfaces()
    {
        for ( int i = 0; i < groups.size(); i++ ) {
            for ( int j = 0; j < groups.get(i).size(); j++ ) {
                if ( groups.get(i).get(j).isScrolling() ) {
                    return true;
                }
            }
        }
        return false;
    }

    public int getTriangleCount()
    {
        return triangleCount;
    }

    /**
    Builds the meshes of every group: the constructor of each concrete renderer calls it, with a null context,
    as there are no GPU copies to release yet
    */
    protected void buildAll(GL4 gl)
    {
        for ( int i = 0; i < groups.size(); i++ ) {
            releaseGroup(gl, i);
            deleteGroup(i);
        }
        groups.clear();
        triangleCount = 0;
        for ( int i = 0; i < meshGroups.getGroupCount(); i++ ) {
            groups.add(new ArrayList<Piece>());
        }
        findTouching();
        for ( int i = 0; i < groups.size(); i++ ) {
            build(gl, i);
        }
    }

    /**
    The surfaces of some sub sectors and segs, as the state says they are now
    */
    protected DoomMapSurfaces buildSurfaces(ArrayList<Integer> subSectors, ArrayList<Integer> segs)
    {
        return new DoomMapSurfaces(map, media, state, polygons, subSectors, segs);
    }

    /**
    The number of the elements of the map that this renderer draws
    */
    protected abstract int getElementCount();

    /**
    Adds the sectors whose changes move the surfaces of an element, the one that decides its group first
    */
    protected abstract void addSectorsOf(int element, ArrayList<Integer> sectors);

    /**
    The surfaces of some elements
    */
    protected abstract DoomMapSurfaces surfacesOf(ArrayList<Integer> elements);

    private int groupOf(int element)
    {
        ArrayList<Integer> sectors = new ArrayList<Integer>();
        addSectorsOf(element, sectors);
        for ( int i = 0; i < sectors.size(); i++ ) {
            if ( sectors.get(i) != DoomMap.NO_SECTOR && meshGroups.getGroupOf(sectors.get(i)) != 0 ) {
                return meshGroups.getGroupOf(sectors.get(i));
            }
        }
        return 0;
    }

    private void findTouching()
    {
        touching.clear();
        for ( int i = 0; i < state.getSectorCount(); i++ ) {
            touching.add(new ArrayList<Integer>());
        }
        for ( int element = 0; element < getElementCount(); element++ ) {
            final int group = groupOf(element);
            if ( group == 0 ) {
                continue;
            }
            ArrayList<Integer> sectors = new ArrayList<Integer>();
            addSectorsOf(element, sectors);
            for ( int k = 0; k < sectors.size(); k++ ) {
                if ( sectors.get(k) == DoomMap.NO_SECTOR ) {
                    continue;
                }
                ArrayList<Integer> along = touching.get(sectors.get(k));
                boolean known = false;
                for ( int j = 0; j < along.size() && !known; j++ ) {
                    known = along.get(j) == group;
                }
                if ( !known ) {
                    along.add(group);
                }
            }
        }
    }

    private void releaseGroup(GL4 gl, int group)
    {
        ArrayList<Piece> pieces = groups.get(group);
        for ( int i = 0; i < pieces.size(); i++ ) {
            if ( pieces.get(i).getGpuMesh() != null ) {
                Jogl4MeshRenderer.release(gl, pieces.get(i).getGpuMesh());
                pieces.get(i).setGpuMesh(null);
            }
        }
    }

    private void deleteGroup(int group)
    {
        ArrayList<Piece> pieces = groups.get(group);
        for ( int i = 0; i < pieces.size(); i++ ) {
            triangleCount -= pieces.get(i).getGeometry().getNumTriangles();
        }
        pieces.clear();
    }

    /**
    Builds the meshes of a group again, releasing its GPU copies
    */
    private void build(GL4 gl, int group)
    {
        releaseGroup(gl, group);
        deleteGroup(group);
        ArrayList<Integer> elements = new ArrayList<Integer>();
        for ( int i = 0; i < getElementCount(); i++ ) {
            if ( groupOf(i) == group ) {
                elements.add(i);
            }
        }
        final DoomMapSurfaces surfaces = surfacesOf(elements);

        // The batch of each image (the first one for no image), light level and scroll, or -1
        final int levels = DoomMapSurfaces.LIGHT_LEVELS;
        ArrayList<Integer> batchOf = new ArrayList<Integer>();
        for ( int i = 0; i < 2 * (images.getImageCount() + 1) * levels; i++ ) {
            batchOf.add(-1);
        }
        ArrayList<Batch> batches = new ArrayList<Batch>();
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            final DoomSurface surface = surfaces.getSurface(i);
            if ( surface.getKind() != kind ) {
                continue;
            }
            final int image = images.imageOf(surface);
            final int slot = 2 * ((image + 1) * levels + surface.getLightLevel()) + (surface.isScrolling() ? 1 : 0);
            if ( batchOf.get(slot) < 0 ) {
                batchOf.set(slot, batches.size());
                batches.add(new Batch(image, surface.getLightLevel(), surface.isScrolling()));
            }
            final RGBImageUncompressed picture = images.getImage(image);
            batches.get(batchOf.get(slot)).addSurface(surface, picture == null ? 0 : picture.getXSize(),
                picture == null ? 0 : picture.getYSize());
        }
        ArrayList<Piece> pieces = groups.get(group);
        for ( int i = 0; i < batches.size(); i++ ) {
            TriangleMesh mesh = batches.get(i).toMesh();
            final RGBImageUncompressed picture = images.getImage(batches.get(i).getImage());
            triangleCount += mesh.getNumTriangles();
            pieces.add(new Piece(mesh, batches.get(i).getImage(), texturedMaterialOf(batches.get(i).getLightLevel()),
                plainMaterialOf(batches.get(i).getLightLevel()),
                batches.get(i).isScrolling() && picture != null ? picture.getXSize() : 0));
        }
    }

    /**
    Builds again what changed in the state
    */
    private void update(GL4 gl)
    {
        ArrayList<Integer> changed = new ArrayList<Integer>();
        if ( meshGroups.update(state, changed) ) {
            buildAll(gl);
            return;
        }
        ArrayList<Boolean> dirty = new ArrayList<Boolean>();
        for ( int i = 0; i < groups.size(); i++ ) {
            dirty.add(false);
        }
        for ( int i = 0; i < changed.size(); i++ ) {
            final ArrayList<Integer> along = touching.get(changed.get(i));
            for ( int j = 0; j < along.size(); j++ ) {
                dirty.set(along.get(j), true);
            }
        }
        for ( int i = 0; i < dirty.size(); i++ ) {
            if ( dirty.get(i) ) {
                build(gl, i);
            }
        }
    }

    /**
    A light level of 0 still shows the surface a little
    */
    private SimpleMaterial plainMaterialOf(int light)
    {
        final double level = 0.1 + 0.9 * light / (DoomMapSurfaces.LIGHT_LEVELS - 1.0);
        final ColorRgb color = new ColorRgb(tint.r() * level, tint.g() * level, tint.b() * level);
        return new SimpleMaterial("doom", new ColorRgb(0.4 * color.r(), 0.4 * color.g(), 0.4 * color.b()),
            new ColorRgb(0.7 * color.r(), 0.7 * color.g(), 0.7 * color.b()), new ColorRgb(0.0, 0.0, 0.0), false,
            0.0, 0.0, 1.0, 1.0);
    }

    private static SimpleMaterial texturedMaterialOf(int light)
    {
        final double level = 0.1 + 0.9 * light / (DoomMapSurfaces.LIGHT_LEVELS - 1.0);
        return new SimpleMaterial("doom", new ColorRgb(0.4 * level, 0.4 * level, 0.4 * level),
            new ColorRgb(level, level, level), new ColorRgb(0.0, 0.0, 0.0), false, 0.0, 0.0, 1.0, 1.0);
    }

    @Override
    protected void drawElements(GL4 gl, Camera camera, RendererConfiguration quality)
    {
        if ( camera == null || quality == null ) {
            return;
        }
        update(gl);
        final Matrix4x4d identity = new Matrix4x4d();
        for ( int g = 0; g < groups.size(); g++ ) {
            ArrayList<Piece> pieces = groups.get(g);
            for ( int i = 0; i < pieces.size(); i++ ) {
                Piece piece = pieces.get(i);
                if ( quality.isTextureSet() && piece.scrollTo(animationTic) && piece.getGpuMesh() != null ) {
                    Jogl4MeshRenderer.release(gl, piece.getGpuMesh());
                    piece.setGpuMesh(null);
                }
                if ( piece.getGpuMesh() == null ) {
                    TriangleArrayBuilder.TriangleArrays arrays =
                        GeometryTessellator.tessellate(piece.getGeometry(), true);
                    piece.setGpuMesh(Jogl4MeshBuilder.toMesh(arrays));
                    if ( piece.getGpuMesh() == null ) {
                        continue;
                    }
                }
                RGBImageUncompressed texture = quality.isTextureSet() ?
                    images.activate(gl, images.frameAt(piece.getImage(), animationTic)) : null;
                Jogl4MeshRenderer.draw(gl, piece.getGpuMesh(), piece.getGeometry(), camera, (Light)null,
                    texture != null ? piece.getTexturedMaterial() : piece.getPlainMaterial(),
                    quality, texture, null, identity);
            }
        }
    }

    @Override
    protected void releaseElements(GL4 gl)
    {
        for ( int i = 0; i < groups.size(); i++ ) {
            releaseGroup(gl, i);
        }
    }
}
