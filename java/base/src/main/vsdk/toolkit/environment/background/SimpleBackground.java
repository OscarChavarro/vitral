package vsdk.toolkit.environment.background;
import java.io.Serial;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

public class SimpleBackground extends Background {
    @Serial private static final long serialVersionUID = 20060502L;

    private ColorRgb color;

    public SimpleBackground() {
        super();

        color = new ColorRgb(0, 0, 0);
    }

    @Override
    public ColorRgb colorInDireccion(Vector3Dd d)
    {
        return new ColorRgb(color);
    }

    public void setColor(double r, double g, double b)
    {
        color = new ColorRgb(r, g, b);
    }
}
