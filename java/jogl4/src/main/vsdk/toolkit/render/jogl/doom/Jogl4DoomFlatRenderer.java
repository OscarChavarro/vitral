package vsdk.toolkit.render.jogl.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafPolygons;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.jogl.Jogl4ChainedRenderer;

/**
A link of the chain of renderers of a map of the Doom engine that draws the
flats of one kind (floors or ceilings) of its sub sectors: the convex
polygon of each sub sector (DoomBspLeafPolygons) at the height of its
sector. A sub sector depends on its sector only.
*/
public abstract class Jogl4DoomFlatRenderer extends Jogl4DoomSurfaceRenderer
{
    /**
    The renderer of the flats of a kind (DoomSurface.FLOOR or CEILING), as Jogl4DoomSurfaceRenderer
    */
    protected Jogl4DoomFlatRenderer(DoomMap inMap, DoomMapMedia inMedia, DoomMapDynamicState inState,
                                    DoomBspLeafPolygons inPolygons, Jogl4DoomImageRenderer inImages,
                                    ArrayList<Boolean> movable, int inKind, ColorRgb inTint,
                                    Jogl4ChainedRenderer inNext)
    {
        super(inMap, inMedia, inState, inPolygons, inImages, movable, inKind, inTint, inNext);
        buildAll(null);
    }

    @Override
    protected int getElementCount()
    {
        return getMap().getLeaves().size();
    }

    @Override
    protected void addSectorsOf(int element, ArrayList<Integer> sectors)
    {
        sectors.add(getMap().getLeafSector(element));
    }

    @Override
    protected DoomMapSurfaces surfacesOf(ArrayList<Integer> elements)
    {
        return buildSurfaces(elements, new ArrayList<Integer>());
    }
}
