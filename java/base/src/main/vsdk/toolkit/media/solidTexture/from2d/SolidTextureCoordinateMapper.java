package vsdk.toolkit.media.solidTexture.from2d;

import vsdk.toolkit.media.image.RGBAImageHDRUncompressed;

public final class SolidTextureCoordinateMapper
{
    /// BORROW: `imageRef`, `xCoordinateRef`, `yCoordinateRef`: valid during the call.
    public boolean map(double x, double y, double z, ControlledRGBAImageHDRUncompressed imageRef,
                       double[] xCoordinateRef, double[] yCoordinateRef, double smallTolerance)
    {
        boolean ok = switch ( imageRef.getMapTypeEnum() ) {
            case PLANAR_MAP -> planarImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef);
            case SPHERICAL_MAP -> sphericalImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef);
            case CYLINDRICAL_MAP -> cylindricalImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef);
            case TORUS_MAP -> torusImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef);
        };
        if ( !ok ) {
            return true;
        }

        yCoordinateRef[0] += smallTolerance;
        xCoordinateRef[0] += smallTolerance;
        yCoordinateRef[0] = imageRef.getYSize() - yCoordinateRef[0];

        if ( xCoordinateRef[0] < 0.0 ) {
            xCoordinateRef[0] += imageRef.getXSize();
        }
        else if ( xCoordinateRef[0] >= imageRef.getXSize() ) {
            xCoordinateRef[0] -= imageRef.getXSize();
        }
        if ( yCoordinateRef[0] < 0.0 ) {
            yCoordinateRef[0] += imageRef.getYSize();
        }
        else if ( yCoordinateRef[0] >= imageRef.getYSize() ) {
            yCoordinateRef[0] -= imageRef.getYSize();
        }

        if ( xCoordinateRef[0] >= imageRef.getXSize() || yCoordinateRef[0] >= imageRef.getYSize() ||
             xCoordinateRef[0] < 0.0 || yCoordinateRef[0] < 0.0 ) {
            throw new IllegalStateException("Picture index out of range");
        }
        return false;
    }

    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call.
    private boolean cylindricalImageMap(double x, double y, double z,
                                        ControlledRGBAImageHDRUncompressed imageRef,
                                        double[] uRef, double[] vRef)
    {
        if ( imageRef.getOnceFlag() && (y < 0.0 || y > 1.0) ) {
            return false;
        }
        vRef[0] = (y * imageRef.getYSize()) % imageRef.getYSize();
        double len = Math.sqrt(x * x + y * y + z * z);
        if ( len == 0.0 ) {
            return false;
        }
        x /= len;
        z /= len;

        len = Math.sqrt(x * x + z * z);
        if ( len == 0.0 ) {
            return false;
        }
        double theta;
        if ( z == 0.0 ) {
            theta = x > 0.0 ? 0.0 : Math.PI;
        }
        else {
            theta = Math.acos(x / len);
            if ( z < 0.0 ) {
                theta = 2.0 * Math.PI - theta;
            }
        }
        theta /= 2.0 * Math.PI;
        uRef[0] = theta * imageRef.getXSize();
        return true;
    }

    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call.
    private boolean torusImageMap(double x, double y, double z,
                                  ControlledRGBAImageHDRUncompressed imageRef,
                                  double[] uRef, double[] vRef)
    {
        double r0 = imageRef.getImageGradient().x();
        double len = Math.sqrt(x * x + z * z);
        if ( len == 0.0 ) {
            return false;
        }
        double theta;
        if ( z == 0.0 ) {
            theta = x > 0.0 ? 0.0 : Math.PI;
        }
        else {
            theta = Math.acos(x / len);
            if ( z < 0.0 ) {
                theta = 2.0 * Math.PI - theta;
            }
        }
        theta = 0.0 - theta;

        x = len - r0;
        len = Math.sqrt(x * x + y * y);
        double phi = len == 0.0 ? 0.0 : Math.acos(-x / len);
        if ( y > 0.0 ) {
            phi = 2.0 * Math.PI - phi;
        }
        theta /= 2.0 * Math.PI;
        phi /= 2.0 * Math.PI;
        uRef[0] = -theta * imageRef.getXSize();
        vRef[0] = phi * imageRef.getYSize();
        return true;
    }

    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call.
    private boolean sphericalImageMap(double x, double y, double z, RGBAImageHDRUncompressed imageRef,
                                      double[] uRef, double[] vRef)
    {
        double len = Math.sqrt(x * x + y * y + z * z);
        if ( len == 0.0 ) {
            return false;
        }
        x /= len;
        y /= len;
        z /= len;

        double phi = 0.5 + Math.asin(y) / Math.PI;
        len = Math.sqrt(x * x + z * z);
        double theta;
        if ( len == 0.0 ) {
            theta = 0.0;
        }
        else if ( z == 0.0 ) {
            theta = x > 0.0 ? 0.0 : Math.PI;
        }
        else {
            theta = Math.acos(x / len);
            if ( z < 0.0 ) {
                theta = 2.0 * Math.PI - theta;
            }
        }
        theta /= 2.0 * Math.PI;
        uRef[0] = theta * imageRef.getXSize();
        vRef[0] = phi * imageRef.getYSize();
        return true;
    }

    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call.
    private boolean planarImageMap(double x, double y, double z,
                                   ControlledRGBAImageHDRUncompressed imageRef,
                                   double[] uRef, double[] vRef)
    {
        if ( imageRef.getImageGradient().x() != 0.0 ) {
            if ( imageRef.getOnceFlag() && (x < 0.0 || x > 1.0) ) return false;
            if ( imageRef.getImageGradient().x() > 0.0 ) uRef[0] = (x * imageRef.getXSize()) % imageRef.getXSize();
            else vRef[0] = (x * imageRef.getYSize()) % imageRef.getYSize();
        }
        if ( imageRef.getImageGradient().y() != 0.0 ) {
            if ( imageRef.getOnceFlag() && (y < 0.0 || y > 1.0) ) return false;
            if ( imageRef.getImageGradient().y() > 0.0 ) uRef[0] = (y * imageRef.getXSize()) % imageRef.getXSize();
            else vRef[0] = (y * imageRef.getYSize()) % imageRef.getYSize();
        }
        if ( imageRef.getImageGradient().z() != 0.0 ) {
            if ( imageRef.getOnceFlag() && (z < 0.0 || z > 1.0) ) return false;
            if ( imageRef.getImageGradient().z() > 0.0 ) uRef[0] = (z * imageRef.getXSize()) % imageRef.getXSize();
            else vRef[0] = (z * imageRef.getYSize()) % imageRef.getYSize();
        }
        return true;
    }
}
