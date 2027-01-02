package interiors.commands;

import interiors.model.Color;
import interiors.model.Light;
import interiors.model.LightKind;
import interiors.model.Position;

public record LightAdd(
    LightKind kind,
    String window,
    Position position,
    Double yaw,
    Double sizeX,
    Double sizeY,
    Color color,
    Double emittance,
    String name) implements Command
{
    private static final Color WHITE = new Color(1.0, 1.0, 1.0);

    @Override
    public void apply(EnvironmentEditor editor)
    {
        Values.needed(kind, "kind");
        boolean hasSize = kind != LightKind.DAYLIGHT;
        editor.put(new Light(editor.newId("light"), editor.nameOr(name, baseName()), kind, window, position,
            Values.or(yaw, 0.0),
            hasSize ? Values.or(sizeX, usualSize()) : sizeX,
            hasSize ? Values.or(sizeY, usualSize()) : sizeY,
            Values.or(color, WHITE), Values.or(emittance, usualEmittance())));
    }

    private String baseName()
    {
        return switch ( kind ) {
            case CEILING_PANEL -> "Ceiling panel";
            case HANGING_LAMP -> "Hanging lamp";
            case DESK_LAMP -> "Desk lamp";
            case DAYLIGHT -> "Daylight";
            case LAMP -> "Lamp";
        };
    }

    private double usualSize()
    {
        return kind == LightKind.DESK_LAMP ? 0.2 : kind == LightKind.HANGING_LAMP ? 0.4 : 0.6;
    }

    private double usualEmittance()
    {
        return kind == LightKind.DESK_LAMP ? 300.0 : 100.0;
    }
}
