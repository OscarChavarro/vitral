#ifndef __DOOM_EXAMPLE_PLAYER_ARROW__
#define __DOOM_EXAMPLE_PLAYER_ARROW__

#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"

class Camera;
class DoomPlayerMotion;
class PolyhedralBoundedSolid;

/**
A yellow block in the shape of an arrow that shows where the player is and where it looks, for the free camera
over the map. The block is a polygon of seven vertices made with the Euler operators of VITRAL (`mvfs`, `smev`,
`smef`, [MANT1988] 12.2) and extruded with a translational sweep of its face ([MANT1988] 12.3.1). It points to +X
from the origin, at the middle of its shaft, and its base is on the plane z = 0; drawn, it is moved to the feet of
the player and turned to the angle the player faces.
*/
class PlayerArrow
{
  private:
    /// The length of the arrow, from its tail to its tip, in map units
    static const double LENGTH;
    /// The width of the shaft of the arrow
    static const double SHAFT_WIDTH;
    /// The width of the head of the arrow, at its base
    static const double HEAD_WIDTH;
    /// The length of the head of the arrow
    static const double HEAD_LENGTH;
    /// The height of the block
    static const double THICKNESS;
    /// The height of the base of the block over the feet of the player, so that it does not cut the floor
    static const double LIFT;
    /// The light is this far west of the arrow, twice as far south and four times as far up, in map units
    static const double LIGHT_DISTANCE;

    PolyhedralBoundedSolid *solid;
    SimpleMaterial material;
    RendererConfiguration quality;

    static PolyhedralBoundedSolid *createSolid();

    static SimpleMaterial createMaterial();

    static RendererConfiguration createQuality();

    // C++ port note: not copied (`= delete` in the cpp port): declared, private, not defined
    PlayerArrow(const PlayerArrow &other);
    PlayerArrow &operator=(const PlayerArrow &other);

  public:
    PlayerArrow();
    ~PlayerArrow();

    /**
    Draws the arrow at the feet of the player, facing its angle, over what was drawn before: the depth buffer is
    cleared first, so that the walls and the ceilings do not hide it. PRE: an OpenGL 1 context is current.
    */
    void draw(Camera *camera, const DoomPlayerMotion &player);

    /**
    Releases the GPU objects of the solids. PRE: the OpenGL context that drew them is current.

    C++ port note: the meshes of the solids are kept by OpenGL1GeometryRenderer
    (there is no OpenGL1PolyhedralBoundedSolidRenderer), which releases them all
    */
    void dispose();
};

#endif
