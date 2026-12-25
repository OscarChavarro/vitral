import { RendererConfiguration } from "../environment/material/RendererConfiguration.js";
import { Controller } from "./Controller.js";
import { KeyEvent } from "./KeyEvent.js";

/**
 * Changes a `RendererConfiguration` from the function keys: F1 to F6 toggle
 * the points, wires, surfaces, bounding volume, normals and triangle normals,
 * F7 goes to the next shading type, and F8 to F10 toggle the texture, the
 * bump map and the shadows. T (or t) also toggles the texture.
 */
export class RendererConfigurationController extends Controller {
    private qualitySelection: RendererConfiguration | null;

    public constructor(qualitySelection: RendererConfiguration | null = null) {
        super();
        this.qualitySelection = qualitySelection;
    }

    public setRendererConfiguration(q: RendererConfiguration | null): void {
        this.qualitySelection = q;
    }

    /**
     * @return the shading type after the given one: no light, flat, Gouraud,
     * Phong, Cook-Torrance, and no light again (also after an unknown type)
     */
    private static nextShadingType(shadingType: number): number {
        switch (shadingType) {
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
     * @return true if the key changed the configuration; false for the other
     * keys, or without a configuration
     */
    public processKeyPressedEvent(keyEvent: KeyEvent): boolean {
        const qualitySelection = this.qualitySelection;
        if (qualitySelection === null) {
            return false;
        }

        switch (keyEvent.getKeycode()) {
            case KeyEvent.KEY_F1:
                qualitySelection.changePoints();
                return true;
            case KeyEvent.KEY_F2:
                qualitySelection.changeWires();
                return true;
            case KeyEvent.KEY_F3:
                qualitySelection.changeSurfaces();
                return true;
            case KeyEvent.KEY_F4:
                qualitySelection.changeBoundingVolume();
                return true;
            case KeyEvent.KEY_F5:
                qualitySelection.changeNormals();
                return true;
            case KeyEvent.KEY_F6:
                qualitySelection.changeTrianglesNormals();
                return true;
            case KeyEvent.KEY_F7:
                qualitySelection.setShadingType(
                    RendererConfigurationController.nextShadingType(qualitySelection.getShadingType()),
                );
                return true;
            case KeyEvent.KEY_F8:
            case KeyEvent.KEY_t:
            case KeyEvent.KEY_T:
                qualitySelection.changeTexture();
                return true;
            case KeyEvent.KEY_F9:
                qualitySelection.changeBumpMap();
                return true;
            case KeyEvent.KEY_F10:
                qualitySelection.changeWithShadows();
                return true;
            default:
                return false;
        }
    }

    /**
     * @return false: releasing a key changes nothing
     */
    public processKeyReleasedEvent(_keyEvent: KeyEvent): boolean {
        return false;
    }
}
