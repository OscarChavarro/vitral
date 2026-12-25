//= References:                                                             =
//= [BUST2005] Bustos, Benjamin. Keim, Daniel A. Saupe, Dietmar. Schreck,   =
//=     Tobias. Vranic, Dejan V. "Feature-Based Similarity Search in 3D     =
//=     Databases". ACM Computing Surveys, Vol. 37, No 4, December 2005,    =
//=     pp. 345-387.                                                        =
//= [FUNK2003], Funkhouser, Thomas.  Min, Patrick. Kazhdan, Michael. Chen,  =
//=     Joyce. Halderman, Alex. Dobkin, David. Jacobs, David. "A Search     =
//=     Engine for 3D Models", ACM Transactions on Graphics, Vol 22. No1.   =
//=     January 2003. Pp. 83-105                                            =

package vsdk.toolkit.media.shapeDescriptor;
import java.io.Serial;

import java.util.ArrayList;
import vsdk.toolkit.media.MediaEntity;

/**
This class is a container for a set of different ShapeDescriptor's for an
associated Geometry. This class is designed to contain non-geometric data
associated with geometry, or "metadata".  Such a metadata is usefull for
indexing, querying and matching of 3D models, as described in [FUNK2003].
*/
public class GeometryMetadata extends MediaEntity
{
    @Serial private static final long serialVersionUID = 20070523L;

    private static long lastId = 0;

    private long id;
    private String filename;
    /// OWN: the elements belong to this object; released with it.
    private ArrayList<ShapeDescriptor> descriptors;

    /**
    Given a pair of GeometryMetadata elements, this method computes the
    MinskowskiDistance between feature vectors as described in [BUST2005],
    if shape descriptors are "comparable".

    Two sets of shape descriptors are "comparable" if they are of the same
    type, in the same order and with the same number of features.

    If given shape descriptors are not comparable, this method return infinite
    distance.
    @param otherRef geometry metadata to be compared with current (`this`) set
    @param s Minskowski factor. If s == 1, this method returns the Manhattan
    distance in the Nth-dimensional space.  If s == 2, this method returns
    the euclidean distance in the Nth-dimensional space.
    */
    /// BORROW: `otherRef`: valid during the call.
    public double doMinskowskiDistance(GeometryMetadata otherRef, double s, String subGroup)
    {
        int i, j;
        /// BORROW: `aRef`: `aaRef`; valid in this method.
        /// BORROW: `bRef`: `bbRef`; valid in this method.
        /// BORROW: `aaRef`, `bbRef`: element of `descriptors`; valid in this method.
        ShapeDescriptor aRef = null, bRef = null, aaRef, bbRef;
        /// OWN: `av`, `bv`: used only in this method; released at its end.
        double av[], bv[];
        double acum = 0;

        //-----------------------------------------------------------------
        for ( i = 0; i < this.descriptors.size(); i++ ) {
            aaRef = this.descriptors.get(i);
            if ( aaRef.getLabel().equals(subGroup) ) {
                aRef = aaRef;
            }
        }
        if ( aRef == null ) {
            return Double.MAX_VALUE;
        }

        //-----------------------------------------------------------------
        for ( i = 0; i < otherRef.descriptors.size(); i++ ) {
            bbRef = otherRef.descriptors.get(i);
            if ( bbRef.getLabel().equals(subGroup) ) {
                bRef = bbRef;
            }
        }
        if ( bRef == null ) {
            return Double.MAX_VALUE;
        }

        //-----------------------------------------------------------------
        av = aRef.getFeatureVector();
        bv = bRef.getFeatureVector();
        if ( av.length != bv.length ) {
            return Double.MAX_VALUE;
        }
        for ( j = 0; j < av.length; j++ ) {
            acum += Math.pow(Math.abs(av[j] - bv[j]), s);
        }

        return Math.pow(acum, 1/s);
    }


    public GeometryMetadata()
    {
        lastId++;
        id = lastId;
        filename = null;
        descriptors = new ArrayList<ShapeDescriptor>();
    }

    public void setId(long id)
    {
        this.id = id;
        if ( lastId < id ) lastId = id;
    }

    public long getId()
    {
        return id;
    }

    public void setFilename(String filename)
    {
        if ( filename != null && filename.length() > 0 ) {
            this.filename = filename;
        }
        else {
            this.filename = null;
        }
    }

    public String getFilename()
    {
        return filename;
    }

    public ArrayList<ShapeDescriptor> getDescriptors()
    {
        return descriptors;
    }

    /// BORROW (return): descriptor owned by this object, or null; valid while it lives.
    public ShapeDescriptor getDescriptorByName(String name)
    {
        int i;
        /// BORROW: element of `descriptors`; valid in this method.
        ShapeDescriptor sRef;

        for ( i = 0; i < descriptors.size(); i++ ) {
            sRef = descriptors.get(i);
            if ( sRef.getLabel().equals(name) ) {
                return sRef;
            }
        }
        return null;
    }

    @Override
    public String toString()
    {
        String msg = filename;
        msg += "\n    . " + descriptors.size() + " shape descriptors\n";
        int i;
        for ( i = 0; i < descriptors.size(); i++ ) {
            msg += "        . " + descriptors.get(i).getClass().getName();
        }
        return msg;
    }

}
