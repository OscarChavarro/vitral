package interiors.server;

import java.util.List;

import interiors.catalog.FurnitureCatalog;
import interiors.catalog.FurnitureCategory;
import interiors.catalog.FurnitureKind;
import interiors.catalog.FurnitureParameter;
import interiors.catalog.FurniturePlace;
import interiors.catalog.FurnitureSlot;
import interiors.model.Color;
import interiors.model.Furniture;
import interiors.model.MaterialLibrary;
import interiors.model.Position;
import interiors.shape.FurnitureShape;
import interiors.shape.PatchSizes;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** The pieces of furniture that can be added */
record CatalogAnswer(List<Piece> furniture)
{
    /**
    @param elevation usual height of a piece of a wall over the floor
    @param faces of a piece with its usual sizes, around its origin
    */
    record Piece(
        String kind,
        String name,
        FurnitureCategory category,
        FurniturePlace place,
        double elevation,
        List<FurnitureParameter> parameters,
        List<Slot> slots,
        List<Face> faces)
    {
    }

    /**
    @param material the usual one
    @param reflectance of that material, when the environment does not change it
    */
    record Slot(String name, String material, Color reflectance)
    {
    }

    /** @param corners x, y and z of each one */
    record Face(String slot, List<List<Double>> corners)
    {
    }

    static CatalogAnswer make()
    {
        return new CatalogAnswer(FurnitureCatalog.listKinds().stream().map(CatalogAnswer::pieceOf).toList());
    }

    private static Piece pieceOf(FurnitureKind kind)
    {
        Furniture usual = new Furniture("furniture-0", kind.name(), kind.id(),
            new Position(0.0, 0.0, 0.0), 0.0, null, null, true);
        return new Piece(kind.id(), kind.name(), kind.category(), kind.place(), kind.elevation(),
            kind.parameters(), kind.slots().stream().map(CatalogAnswer::slotOf).toList(),
            FurnitureShape.listFaces(usual, PatchSizes.ANY).stream()
                .map(face -> new Face(face.slot(), face.corners().stream().map(CatalogAnswer::cornerOf).toList()))
                .toList());
    }

    private static Slot slotOf(FurnitureSlot slot)
    {
        return new Slot(slot.name(), slot.material(), MaterialLibrary.listMaterials().stream()
            .filter(material -> material.id().equals(slot.material())).findFirst().orElseThrow().reflectance());
    }

    private static List<Double> cornerOf(Vector3Dd corner)
    {
        return List.of(corner.x(), corner.y(), corner.z());
    }
}
