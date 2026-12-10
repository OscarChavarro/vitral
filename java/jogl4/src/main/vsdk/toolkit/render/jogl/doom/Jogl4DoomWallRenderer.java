package vsdk.toolkit.render.jogl.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafPolygons;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.environment.scene.doom.DoomSurface;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.jogl.Jogl4ChainedRenderer;

/**
A link of the chain of renderers of a map of the Doom engine that draws the
walls of its segs (the upper, middle and lower parts that DoomMapSurfaces
makes of them), gray when they have no image. A seg depends on its front
sector and on its back one, and goes with the group of its front sector
when it has one of its own, or else with the group of its back sector.
*/
public class Jogl4DoomWallRenderer extends Jogl4DoomSurfaceRenderer
{
    /**
    As Jogl4DoomSurfaceRenderer
    */
    public Jogl4DoomWallRenderer(DoomMap inMap, DoomMapMedia inMedia, DoomMapDynamicState inState,
                                 DoomBspLeafPolygons inPolygons, Jogl4DoomImageRenderer inImages,
                                 ArrayList<Boolean> movable, Jogl4ChainedRenderer inNext)
    {
        super(inMap, inMedia, inState, inPolygons, inImages, movable, DoomSurface.WALL,
            new ColorRgb(0.9, 0.9, 0.9), inNext);
        buildAll(null);
    }

    @Override
    protected int getElementCount()
    {
        return getMap().getLineSegments().size();
    }

    @Override
    protected void addSectorsOf(int element, ArrayList<Integer> sectors)
    {
        sectors.add(getMap().getLineSegmentFrontSector(element));
        sectors.add(getMap().getLineSegmentBackSector(element));
    }

    @Override
    protected DoomMapSurfaces surfacesOf(ArrayList<Integer> elements)
    {
        return buildSurfaces(new ArrayList<Integer>(), elements);
    }
}
