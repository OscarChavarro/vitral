package interiors.catalog;

/**
A size of a piece, in meters.

@param value the one of a piece that does not say another
*/
public record FurnitureParameter(String name, double value, double minimum, double maximum)
{
}
