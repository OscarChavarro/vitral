package vsdk.toolkit.media.shapeDescriptor;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
Stores primitive counts as a feature vector. Based on the primitive types
defined in the VSDK utility class.
*/
public class PrimitiveCountShapeDescriptor extends ShapeDescriptor
{
    @Serial private static final long serialVersionUID = 20070523L;

    /// OWN: part of this object; released with it.
    private double featureVector[];
    private static final int numberOfElements = VSDK.PRIMITIVE_TYPE_COUNT;

    public PrimitiveCountShapeDescriptor(String label)
    {
        super(label);
        featureVector = new double[numberOfElements];
        int i;
        for ( i = 0; i < featureVector.length; i++ ) {
            featureVector[i] = 0.0;
        }
    }

    public void setFeature(int primitiveType, long count)
    {
        if ( primitiveType < 0 || primitiveType >= numberOfElements ) {
            return;
        }
        featureVector[primitiveType] = count;
    }

    @Override
    public String toString()
    {
        String msg;
        msg = "Primitive counts for " + numberOfElements + " types:\n";
        int i;
        for ( i = 0; i < numberOfElements; i++ ) {
            msg += "  - " + VSDK.formatDouble(featureVector[i]) + "\n";
        }
        return msg;
    }

    /// OWN (return): new array, or null when there is none; the caller holds it.
    @Override
    public double [] getFeatureVector() {
        return featureVector;
    }

    /// BORROW: `vectorRef`: valid during the call.
    @Override
    public void setFeatureVector(double vectorRef[]) {
        if ( vectorRef.length != numberOfElements ) {
            Logger.reportMessage(this, VSDK.ERROR, "setFeatureVector",
                "Trying to set featurevector from incorrectly sized data!");
            return;
        }
        featureVector = new double[numberOfElements];
        int i;
        for ( i = 0; i < featureVector.length; i++ ) {
            featureVector[i] = vectorRef[i];
        }
    }

}
