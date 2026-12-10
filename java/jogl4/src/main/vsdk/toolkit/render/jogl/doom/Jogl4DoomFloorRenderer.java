package vsdk.toolkit.render.jogl.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeafPolygons;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.scene.doom.DoomSurface;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.jogl.Jogl4ChainedRenderer;

/**
A link of the chain of renderers of a map of the Doom engine that draws its
floors, brown when they have no image
*/
public class Jogl4DoomFloorRenderer extends Jogl4DoomFlatRenderer
{
    /**
    As Jogl4DoomSurfaceRenderer
    */
    public Jogl4DoomFloorRenderer(DoomMap inMap, DoomMapMedia inMedia, DoomMapDynamicState inState,
                                  DoomBspLeafPolygons inPolygons, Jogl4DoomImageRenderer inImages,
                                  ArrayList<Boolean> movable, Jogl4ChainedRenderer inNext)
    {
        super(inMap, inMedia, inState, inPolygons, inImages, movable, DoomSurface.FLOOR,
            new ColorRgb(1.0, 0.85, 0.7), inNext);
    }
}
