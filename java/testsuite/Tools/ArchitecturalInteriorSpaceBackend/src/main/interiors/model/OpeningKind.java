package interiors.model;

import com.fasterxml.jackson.annotation.JsonProperty;

public enum OpeningKind
{
    @JsonProperty("door") DOOR(0.9, 2.1, 0.0),
    @JsonProperty("window") WINDOW(1.2, 1.2, 0.9),
    @JsonProperty("passage") PASSAGE(1.2, 2.1, 0.0);

    private final double defaultWidth;
    private final double defaultHeight;
    private final double defaultSill;

    OpeningKind(double defaultWidth, double defaultHeight, double defaultSill)
    {
        this.defaultWidth = defaultWidth;
        this.defaultHeight = defaultHeight;
        this.defaultSill = defaultSill;
    }

    public double getDefaultWidth()
    {
        return defaultWidth;
    }

    public double getDefaultHeight()
    {
        return defaultHeight;
    }

    public double getDefaultSill()
    {
        return defaultSill;
    }
}
