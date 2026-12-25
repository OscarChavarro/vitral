package vsdk.toolkit.media.shapeDescriptor;
import java.io.Serial;
import vsdk.toolkit.media.MediaEntity;

public abstract class ShapeDescriptor extends MediaEntity
{
    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20150218L;
    protected String label;

    public ShapeDescriptor(String label)
    {
        setLabel(label);
    }

    public String getLabel()
    {
        return label;
    }

    public final void setLabel(String label)
    {
        this.label = label;
    }

    /// OWN (return): new array, or null when there is none; the caller holds it.
    public double [] getFeatureVector() {
        return null;
    }

    /// BORROW: `vectorRef`: valid during the call.
    public void setFeatureVector(double vectorRef[]) {

    }
}
