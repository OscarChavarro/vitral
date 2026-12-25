package vsdk.toolkit.gui;

import vsdk.toolkit.environment.material.RendererConfiguration;

/**
Changes a `RendererConfiguration` from the function keys: F1 to F6 toggle
the points, wires, surfaces, bounding volume, normals and triangle normals,
F7 goes to the next shading type, and F8 to F10 toggle the texture, the
bump map and the shadows. T (or t) also toggles the texture.
*/
public class RendererConfigurationController extends Controller {

    /// BORROW: configuration of the caller, may be null; must outlive this controller.
    private RendererConfiguration qualitySelectionRef;

    public RendererConfigurationController()
    {
    }

    /// BORROW: `qualitySelectionRef`: kept in attribute `qualitySelectionRef` (see its owner).
    public RendererConfigurationController(RendererConfiguration qualitySelectionRef)
    {
        this.qualitySelectionRef = qualitySelectionRef;
    }

    /// BORROW: `qRef`: kept in attribute `qualitySelectionRef` (see its owner).
    public void setRendererConfiguration(RendererConfiguration qRef)
    {
        qualitySelectionRef = qRef;
    }

    /**
    @return the shading type after the given one: no light, flat, Gouraud,
    Phong, Cook-Torrance, and no light again (also after an unknown type)
    */
    private static int nextShadingType(int shadingType)
    {
        switch ( shadingType ) {
          case RendererConfiguration.SHADING_TYPE_NOLIGHT:
            return RendererConfiguration.SHADING_TYPE_FLAT;
          case RendererConfiguration.SHADING_TYPE_FLAT:
            return RendererConfiguration.SHADING_TYPE_GOURAUD;
          case RendererConfiguration.SHADING_TYPE_GOURAUD:
            return RendererConfiguration.SHADING_TYPE_PHONG;
          case RendererConfiguration.SHADING_TYPE_PHONG:
            return RendererConfiguration.SHADING_TYPE_COOK_TERRANCE;
          default:
            return RendererConfiguration.SHADING_TYPE_NOLIGHT;
        }
    }

    /**
    @return true if the key changed the configuration; false for the other
    keys, or without a configuration
    */
    public boolean processKeyPressedEvent(KeyEvent keyEvent)
    {
        if ( qualitySelectionRef == null ) {
            return false;
        }

        switch ( keyEvent.getKeycode() ) {
          case KeyEvent.KEY_F1:
            qualitySelectionRef.changePoints();
            return true;
          case KeyEvent.KEY_F2:
            qualitySelectionRef.changeWires();
            return true;
          case KeyEvent.KEY_F3:
            qualitySelectionRef.changeSurfaces();
            return true;
          case KeyEvent.KEY_F4:
            qualitySelectionRef.changeBoundingVolume();
            return true;
          case KeyEvent.KEY_F5:
            qualitySelectionRef.changeNormals();
            return true;
          case KeyEvent.KEY_F6:
            qualitySelectionRef.changeTrianglesNormals();
            return true;
          case KeyEvent.KEY_F7:
            qualitySelectionRef.setShadingType(
                nextShadingType(qualitySelectionRef.getShadingType()));
            return true;
          case KeyEvent.KEY_F8:
          case KeyEvent.KEY_t:
          case KeyEvent.KEY_T:
            qualitySelectionRef.changeTexture();
            return true;
          case KeyEvent.KEY_F9:
            qualitySelectionRef.changeBumpMap();
            return true;
          case KeyEvent.KEY_F10:
            qualitySelectionRef.changeWithShadows();
            return true;
          default:
            return false;
        }
    }

    /**
    @return false: releasing a key changes nothing
    */
    public boolean processKeyReleasedEvent(KeyEvent keyEvent)
    {
        return false;
    }
}
