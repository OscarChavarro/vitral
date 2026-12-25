package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

public class _MgfMaterialEntitySupport {
    /**
    Looks up the first material defined with the given name. Returns its index
    in the definition list, which is its scene builder handle, or -1 if not found
    */
    /// BORROW: `stateRef`: valid during the call.
    private static int materialLookup(String name, _MgfReaderState stateRef)
    {
        _MgfMaterialSelection selection = stateRef.getMaterialSelection();
        for ( int i = 0; i < selection.getNumberOfDefinitions(); i++ ) {
            /// BORROW: result of `_MgfMaterialSelection.getDefinition`; valid in this method.
            MgfMaterialDefinition mRef = selection.getDefinition(i);
            if ( mRef != null && mRef.getName().equals(name) ) {
                return i;
            }
        }
        return -1;
    }

    /// BORROW: `stateRef`: valid during the call.
    private static void selectMaterial(int handle, _MgfReaderState stateRef)
    {
        stateRef.getMaterialSelection().setCurrentMaterial(stateRef.getMaterialSelection().getDefinition(handle));
        stateRef.getGeometry().getSceneBuilder().selectMaterial(handle);
    }

    /**
    Gives the scene builder the material of the current material context, unless
    it has it already, and selects it
    */
    /// BORROW: `stateRef`: valid during the call.
    public static void mgfGetCurrentMaterial(boolean allSurfacesSided, _MgfReaderState stateRef)
    {
        /// BORROW: result of `_MgfMaterialRegistry.getCurrentMaterialContext`; valid in this
        /// method.
        _MgfMaterialContext currentMaterialContextRef = stateRef.getMaterials().getCurrentMaterialContext();
        _MgfMaterialSelection selection = stateRef.getMaterialSelection();
        String materialName = selection.getCurrentMaterialName().isEmpty() ? "unnamed" : selection.getCurrentMaterialName();
        // Is it another material than the one used for the previous face? If not, the
        // material remains the same
        if ( materialName.equals(selection.getCurrentMaterial().getName()) && currentMaterialContextRef.getClock() == 0 ) {
            return;
        }
        int storedMaterial = _MgfMaterialEntitySupport.materialLookup(materialName, stateRef);
        if ( storedMaterial >= 0 && currentMaterialContextRef.getClock() == 0 ) {
            _MgfMaterialEntitySupport.selectMaterial(storedMaterial, stateRef);
            return;
        }
        // New material, or a material that changed
        /// OWN: handed to list `definitions`.
        MgfMaterialDefinition definition = new MgfMaterialDefinition(
            materialName,
            currentMaterialContextRef.getMaterial(),
            allSurfacesSided || currentMaterialContextRef.getMaterial().isSided());
        int index = selection.addDefinition(definition);
        int handle = stateRef.getGeometry().getSceneBuilder().defineMaterial(definition, stateRef);
        if ( handle != index ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "mgfGetCurrentMaterial", "Scene builder material handles out of definition order");
        }
        _MgfMaterialEntitySupport.selectMaterial(handle, stateRef);
        // Reset the clock value to be aware of possible changes in future
        currentMaterialContextRef.markUsed();
    }

    /// BORROW: `stateRef`: valid during the call.
    public static void initMaterialContextTables(_MgfReaderState stateRef)
    {
        stateRef.getMaterials().reset();
        stateRef.getMaterialSelection().setCurrentMaterialName("");
    }

    /**
    This routine returns true if the current material has changed
    */
    /// BORROW: `materialRef`, `stateRef`: valid during the call.
    public static boolean mgfMaterialChanged(MgfMaterialDefinition materialRef, _MgfReaderState stateRef)
    {
        String currentName = stateRef.getMaterialSelection().getCurrentMaterialName();
        String materialName = currentName.isEmpty() ? "unnamed" : currentName;
        // Is it another material than the one used for the previous face? If not, the
        // current material context remains the same
        if ( materialName.equals(materialRef.getName()) &&
             stateRef.getMaterials().getCurrentMaterialContext().getClock() == 0 ) {
            return false;
        }
        return true;
    }

    /**
    Reads the value of a material component into value[0]: MGF_OK, or an
    error when it is not a number or is out of [minimum, maximum]
    */
    /// BORROW: `valueRef`: valid during the call.
    private static int readValue(String argument, double minimum, double maximum, double[] valueRef)
    {
        if ( !_MgfTokenValidator.isFloat(argument) ) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        valueRef[0] = _MgfTokenValidator.parseFloat(argument);
        if ( valueRef[0] < minimum || valueRef[0] > maximum ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        return MgfError.MGF_OK;
    }

    /**
    Handle material entity
    */
    /// BORROW: `stateRef`: valid during the call.
    public static int handleMaterialEntity(ArrayList<String> av, _MgfReaderState stateRef)
    {
        int ac = av.size();
        _MgfMaterialRegistry materials = stateRef.getMaterials();
        /// ARENA: material of the registry of the reader state; released by the registry; null
        /// after a failed lookup.
        _MgfMaterialContext currentMaterialContextRef = materials.getCurrentMaterialContext();
        MgfColor color = stateRef.getColors().getCurrentColor();
        double unbounded = Double.MAX_VALUE;
        double[] value = new double[1];
        double[] roughness = new double[1];
        int status;
        switch ( _MgfEntity.number(av.get(0)) ) {
            case _MgfEntity.MGF_MATERIAL: {
                // Get / set material context
                if ( ac > 4 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( ac == 1 ) {
                    // Set unnamed material context
                    materials.selectUnnamed();
                    stateRef.getMaterialSelection().setCurrentMaterialName("");
                    return MgfError.MGF_OK;
                }
                if ( !_MgfTokenValidator.isName(av.get(1)) ) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContextRef = materials.find(av.get(1)); // Lookup context
                materials.setCurrent(currentMaterialContextRef);
                stateRef.getMaterialSelection().setCurrentMaterialName(currentMaterialContextRef != null ? av.get(1) : "");
                if ( ac == 2 ) {
                    // Re-establish previous context
                    if ( currentMaterialContextRef == null ) {
                        return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return MgfError.MGF_OK;
                }
                if ( !av.get(2).equals("=") ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                if ( currentMaterialContextRef == null ) {
                    // Create new material
                    stateRef.getMaterialSelection().setCurrentMaterialName(av.get(1));
                    currentMaterialContextRef = materials.create(av.get(1));
                    materials.setCurrent(currentMaterialContextRef);
                }
                if ( ac == 3 ) {
                    // Use default template
                    currentMaterialContextRef.replaceMaterial(materials.getDefaultMaterialContext().getMaterial());
                    return MgfError.MGF_OK;
                }
                /// BORROW: result of `_MgfMaterialRegistry.find`; valid in this method.
                _MgfMaterialContext templateMaterialRef = materials.find(av.get(3)); // Lookup template
                if ( templateMaterialRef == null ) {
                    return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                currentMaterialContextRef.replaceMaterial(templateMaterialRef.getMaterial());
                return MgfError.MGF_OK;
            }
            case _MgfEntity.IR: {
                // Set index of refraction
                if ( ac != 3 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( !_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2)) ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                double real = _MgfTokenValidator.parseFloat(av.get(1));
                if ( real <= VSDK.EPSILON ) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContextRef.getMaterial().setRefractionIndex(real, _MgfTokenValidator.parseFloat(av.get(2)));
                currentMaterialContextRef.markChanged();
                return MgfError.MGF_OK;
            }
            case _MgfEntity.RD:
            case _MgfEntity.TD:
            case _MgfEntity.ED:
                // Set a diffuse component
                if ( ac != 2 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                status = readValue(av.get(1), 0.0, _MgfEntity.number(av.get(0)) == _MgfEntity.ED ? unbounded : 1.0, value);
                if ( status != MgfError.MGF_OK ) {
                    return status;
                }
                if ( _MgfEntity.number(av.get(0)) == _MgfEntity.RD ) {
                    currentMaterialContextRef.getMaterial().setDiffuseReflection(new MgfMaterialComponent(value[0], color, 0.0));
                }
                else if ( _MgfEntity.number(av.get(0)) == _MgfEntity.TD ) {
                    currentMaterialContextRef.getMaterial().setDiffuseTransmission(new MgfMaterialComponent(value[0], color, 0.0));
                }
                else {
                    currentMaterialContextRef.getMaterial().setDiffuseEmission(new MgfMaterialComponent(value[0], color, 0.0));
                }
                currentMaterialContextRef.markChanged();
                return MgfError.MGF_OK;
            case _MgfEntity.RS:
            case _MgfEntity.TS:
                // Set a specular component
                if ( ac != 3 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( !_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2)) ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                status = readValue(av.get(1), 0.0, 1.0, value);
                if ( status == MgfError.MGF_OK ) {
                    status = readValue(av.get(2), 0.0, unbounded, roughness);
                }
                if ( status != MgfError.MGF_OK ) {
                    return status;
                }
                if ( _MgfEntity.number(av.get(0)) == _MgfEntity.RS ) {
                    currentMaterialContextRef.getMaterial().setSpecularReflection(new MgfMaterialComponent(value[0], color, roughness[0]));
                }
                else {
                    currentMaterialContextRef.getMaterial().setSpecularTransmission(new MgfMaterialComponent(value[0], color, roughness[0]));
                }
                currentMaterialContextRef.markChanged();
                return MgfError.MGF_OK;
            case _MgfEntity.SIDES: {
                // Set number of sides
                if ( ac != 2 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( !_MgfTokenValidator.isInt(av.get(1)) ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                int sides = (int)_MgfTokenValidator.parseInt(av.get(1));
                if ( sides != 1 && sides != 2 ) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContextRef.getMaterial().setSided(sides == 1);
                currentMaterialContextRef.markChanged();
                return MgfError.MGF_OK;
            }
            default:
                break;
        }
        return MgfError.MGF_ERROR_UNKNOWN_ENTITY;
    }
}
