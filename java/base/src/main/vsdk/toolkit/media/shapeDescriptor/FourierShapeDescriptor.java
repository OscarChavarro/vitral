//= References:                                                             =
//= [FUNK2003], Funkhouser, Thomas.  Min, Patrick. Kazhdan, Michael. Chen,  =
//=     Joyce. Halderman, Alex. Dobkin, David. Jacobs, David. "A Search     =
//=     Engine for 3D Models", ACM Transactions on Graphics, Vol 22. No1.   =
//=     January 2003. Pp. 83-105                                            =

package vsdk.toolkit.media.shapeDescriptor;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
Stores the feature vector for a set of 32 elements
around a volume or image as described in [FUNK2003]
\todo  Generalize for variable number of elements and harmonics
*/
public class FourierShapeDescriptor extends ShapeDescriptor
{
    @Serial private static final long serialVersionUID = 20070523L;

    /// OWN: part of this object; released with it.
    private double featureVector[];
    private static final int numberOfElements = 32;
    private static final int numberOfHarmonics = 16;

    public FourierShapeDescriptor(String label)
    {
        super(label);
        featureVector = new double[numberOfElements*numberOfHarmonics];
    }

    /**
    Set the Fourier transform (spherical harmonic) for sphere `sphere`, harmonic `harmonic` to complex value <r, i>
    */
    public void setFeature(int sphere, int harmonic, double r, double i)
    {
        if ( sphere < 0 || sphere >= numberOfElements || harmonic < 0 || harmonic >= numberOfHarmonics ) {
            return;
        }
        double harmonicAmplitude = Math.sqrt(r*r + i*i);
        featureVector[sphere*numberOfHarmonics+harmonic] = harmonicAmplitude;
    }

    @Override
    public String toString()
    {
        String msg;
        msg = "SphericalHarmonics amplitudes for " + numberOfElements + " spheres and " + numberOfHarmonics + " harmonics:\n";
        int i;
        for ( i = 0; i < numberOfElements*numberOfHarmonics; i++ ) {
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
    public void setFeatureVector(double[] vectorRef) {
        if ( vectorRef.length != numberOfElements*numberOfHarmonics ) {
            Logger.reportMessage(this, VSDK.ERROR, "setFeatureVector",
                "Trying to set featurevector from incorrectly sized data!");
            return;
        }
        featureVector = new double[numberOfElements*numberOfHarmonics];
        int i;
        for ( i = 0; i < featureVector.length; i++ ) {
            featureVector[i] = vectorRef[i];
        }
    }
}
