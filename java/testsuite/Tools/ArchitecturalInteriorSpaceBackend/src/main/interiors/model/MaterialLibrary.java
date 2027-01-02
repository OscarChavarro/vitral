package interiors.model;

import java.util.List;
import java.util.Map;
import java.util.SortedMap;
import java.util.TreeMap;

/** The materials that a new environment has, with the ones of the catalog of furniture */
public final class MaterialLibrary
{
    private MaterialLibrary()
    {
    }

    public static List<Material> listMaterials()
    {
        return List.of(
            new Material("white-plaster", "White plaster", new Color(0.75, 0.74, 0.7), "plaster"),
            new Material("gray-carpet", "Gray carpet", new Color(0.3, 0.3, 0.32), "carpet"),
            new Material("white-tile", "White acoustic tile", new Color(0.8, 0.8, 0.8), "acoustic-tile"),
            new Material("light-wood", "Light wood", new Color(0.6, 0.43, 0.26), "wood"),
            new Material("glass", "Glass", new Color(0.1, 0.12, 0.13), "glass"),
            new Material("concrete", "Concrete", new Color(0.5, 0.49, 0.47), "concrete"),
            new Material("pine", "Pine", new Color(0.6, 0.28, 0.1), "wood"),
            new Material("cream-laminate", "Cream laminate", new Color(0.64, 0.61, 0.44), "wood"),
            new Material("brown-edge", "Brown edge", new Color(0.5, 0.26, 0.15), "wood"),
            new Material("green-plastic", "Green plastic", new Color(0.06, 0.13, 0.05), "plastic"),
            new Material("gray-plastic", "Gray plastic", new Color(0.4, 0.4, 0.4), "plastic"),
            new Material("dark-metal", "Dark metal", new Color(0.1, 0.1, 0.1), "metal"),
            new Material("orange-fabric", "Orange fabric", new Color(0.7, 0.28, 0.05), "fabric"),
            new Material("blue-fabric", "Blue fabric", new Color(0.07, 0.15, 0.5), "fabric"),
            new Material("gray-felt", "Gray felt", new Color(0.35, 0.35, 0.37), "absorber"),
            new Material("green-board", "Green board", new Color(0.12, 0.31, 0.13), "board"),
            new Material("white-screen", "White screen", new Color(0.85, 0.85, 0.85), "fabric"));
    }

    static SortedMap<SurfaceKind, String> mapDefaults()
    {
        return new TreeMap<>(Map.of(
            SurfaceKind.FLOOR, "gray-carpet",
            SurfaceKind.WALL, "white-plaster",
            SurfaceKind.CEILING, "white-tile",
            SurfaceKind.PARTITION, "white-plaster",
            SurfaceKind.OPENING_FRAME, "white-plaster",
            SurfaceKind.DOOR, "light-wood",
            SurfaceKind.WINDOW, "glass",
            SurfaceKind.OUTSIDE, "concrete"));
    }
}
