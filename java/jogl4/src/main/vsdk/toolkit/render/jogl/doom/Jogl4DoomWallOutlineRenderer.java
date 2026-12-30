package vsdk.toolkit.render.jogl.doom;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafPolygons;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.jogl.Jogl4ChainedRenderer;
import vsdk.toolkit.render.jogl.Jogl4LineRenderer;

/**
A link of the chain of renderers of a map of the Doom engine that draws, in
a color, the outlines of the walls of some lines (the edges of the parts that
DoomMapSurfaces makes of their segs), over the walls and whatever the
configuration says: with or without the textures, the wires or the surfaces.
The outlines follow the state of the map (DoomMapDynamicState): they are made again
when a sector on a side of the lines changes, as a door that opens.
*/
public class Jogl4DoomWallOutlineRenderer extends Jogl4ChainedRenderer
{
    // The width of the outlines, in pixels
    public static final float LINE_WIDTH = 2.0f;
    // How much nearer than the walls the outlines are drawn, in normalized device coordinates
    public static final float DEPTH_BIAS = -1.0e-4f;

    private final DoomMap map;
    private final DoomMapMedia media;
    private final DoomMapDynamicState state;
    private final DoomBspLeafPolygons polygons;
    private final ColorRgb color;
    // The segs of the lines, and the sectors on their sides with their versions when the outlines were made
    private final ArrayList<Integer> segs;
    private final ArrayList<Integer> sectors;
    private final ArrayList<Integer> versions;
    private boolean built;
    // x, y and z of the ends of each edge, and r, g and b of each end
    private final ArrayList<Float> positions;
    private final ArrayList<Float> colors;

    /**
    The outlines of the lines whose flag is true (an element for each line of the map).
    */
    public Jogl4DoomWallOutlineRenderer(DoomMap inMap, DoomMapMedia inMedia, DoomMapDynamicState inState,
                                        DoomBspLeafPolygons inPolygons, ArrayList<Boolean> outlined,
                                        ColorRgb inColor, Jogl4ChainedRenderer inNext)
    {
        super(inNext);
        map = inMap;
        media = inMedia;
        state = inState;
        polygons = inPolygons;
        color = inColor;
        segs = new ArrayList<Integer>();
        sectors = new ArrayList<Integer>();
        versions = new ArrayList<Integer>();
        built = false;
        positions = new ArrayList<Float>();
        colors = new ArrayList<Float>();
        final ArrayList<DoomBspLineSegment> all = map.getLineSegments();
        for ( int seg = 0; seg < all.size(); seg++ ) {
            final int line = all.get(seg).getLine();
            if ( line < 0 || line >= outlined.size() || !outlined.get(line) ) {
                continue;
            }
            segs.add(seg);
            addSector(map.getLineSegmentFrontSector(seg));
            addSector(map.getLineSegmentBackSector(seg));
        }
    }

    private void addSector(int sector)
    {
        if ( sector < 0 ) {
            return;
        }
        for ( int i = 0; i < sectors.size(); i++ ) {
            if ( sectors.get(i) == sector ) {
                return;
            }
        }
        sectors.add(sector);
        versions.add(-1);
    }

    private boolean changed()
    {
        for ( int i = 0; i < sectors.size(); i++ ) {
            if ( state.getVersion(sectors.get(i)) != versions.get(i) ) {
                return true;
            }
        }
        return false;
    }

    /**
    Makes the outlines of the walls as the state says they are now
    */
    private void build()
    {
        for ( int i = 0; i < sectors.size(); i++ ) {
            versions.set(i, state.getVersion(sectors.get(i)));
        }
        positions.clear();
        colors.clear();
        final DoomMapSurfaces surfaces = new DoomMapSurfaces(map, media, state, polygons, new ArrayList<Integer>(),
            segs);
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            final ArrayList<Vector3Dd> vertices = surfaces.getSurface(i).getVertices();
            for ( int j = 0; j < vertices.size(); j++ ) {
                final Vector3Dd[] ends = { vertices.get(j), vertices.get((j + 1) % vertices.size()) };
                for ( int k = 0; k < 2; k++ ) {
                    positions.add((float)ends[k].x());
                    positions.add((float)ends[k].y());
                    positions.add((float)ends[k].z());
                    colors.add((float)color.r());
                    colors.add((float)color.g());
                    colors.add((float)color.b());
                }
            }
        }
        built = true;
    }

    private static float[] toArray(ArrayList<Float> values)
    {
        float[] array = new float[values.size()];
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = values.get(i);
        }
        return array;
    }

    @Override
    protected void drawElements(GL4 gl, Camera camera, RendererConfiguration quality)
    {
        if ( camera == null || segs.size() == 0 ) {
            return;
        }
        if ( !built || changed() ) {
            build();
        }
        if ( positions.size() > 0 ) {
            Jogl4LineRenderer.drawLines(gl, camera.calculateProjectionMatrix(), toArray(positions),
                toArray(colors), LINE_WIDTH, DEPTH_BIAS);
        }
    }

    /**
    Nothing: Jogl4LineRenderer keeps no copy of the outlines, and its buffers go with
    Jogl4DoomRenderer.dispose
    */
    @Override
    protected void releaseElements(GL4 gl)
    {
    }
}
