package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;

/**
The materials given to the scene builder, and the one the faces being read
use. The definitions are kept in definition order: the index of one is
the builder's material handle.
*/
public class _MgfMaterialSelection {
    /// OWN: part of this object; released with it.
    private final MgfMaterialDefinition initialMaterial;
    /// ARENA: definition of the `definitions` list, or `initialMaterial`; released with this
    /// object.
    private MgfMaterialDefinition currentMaterialRef;
    private String currentMaterialName;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<MgfMaterialDefinition> definitions;

    // The material of the faces read before any material is used: the scene
    // builder's material with handle -1
    public _MgfMaterialSelection(String initialName, boolean initialSided)
    {
        initialMaterial = new MgfMaterialDefinition(initialName, new MgfMaterial(), initialSided);
        currentMaterialRef = initialMaterial;
        currentMaterialName = "";
        definitions = new ArrayList<MgfMaterialDefinition>();
    }

    // Material of the faces being read: the initial material or one of the definitions
    /// ARENA (return): definition of the `definitions` list or the initial one; valid while this
    /// object lives.
    public MgfMaterialDefinition getCurrentMaterial()
    {
        return currentMaterialRef;
    }

    /// ARENA: `materialRef`: definition of this object.
    public void setCurrentMaterial(MgfMaterialDefinition materialRef)
    {
        currentMaterialRef = materialRef;
    }

    // Name of the current material context; empty when it is unnamed
    public String getCurrentMaterialName()
    {
        return currentMaterialName;
    }

    public void setCurrentMaterialName(String name)
    {
        currentMaterialName = name;
    }

    // Keeps a definition; returns its index
    /// OWN: `definition`: ownership passes to the `definitions` list; released with this object.
    public int addDefinition(MgfMaterialDefinition definition)
    {
        definitions.add(definition);
        return definitions.size() - 1;
    }

    public int getNumberOfDefinitions()
    {
        return definitions.size();
    }

    /// ARENA (return): definition of the `definitions` list; valid while this object lives.
    public MgfMaterialDefinition getDefinition(int index)
    {
        return definitions.get(index);
    }
}
