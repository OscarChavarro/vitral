package vsdk.toolkit.environment.geometry.element;
import java.io.Serial;
import vsdk.toolkit.common.FundamentalEntity;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;

public class Vertex2D extends FundamentalEntity
{
    @Serial private static final long serialVersionUID = 20090816L;

    private double x;
    private double y;
    private ColorRgb color;

    public Vertex2D(double x, double y)
    {
        this.x = x;
        this.y = y;
        this.color = new ColorRgb();
    }

    public Vertex2D(double x, double y, double r, double g, double b)
    {
        this.x = x;
        this.y = y;
        this.color = new ColorRgb(r, g, b);
    }

    @Override
    public String toString()
    {
        String msg = "<" + VSDK.formatDouble(x) + ", " +
            VSDK.formatDouble(y) + ">";
        return msg;
    }

    public double getX()
    {
        return x;
    }

    public double getY()
    {
        return y;
    }

    public ColorRgb getColor()
    {
        return color;
    }
}
