//= Oscar Chavarro, June 16 2007.                                           =
//= References:                                                             =
//= [FUNK2003], Funkhouser, Thomas.  Min, Patrick. Kazhdan, Michael. Chen,  =
//=     Joyce. Halderman, Alex. Dobkin, David. Jacobs, David. "A Search     =
//=     Engine for 3D Models", ACM Transactions on Graphics, Vol 22. No1.   =
//=     January 2003. Pp. 83-105                                            =

package vsdk.framework.shapeMatching;

// Java basic classes

// VSDK Classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.media.shapeDescriptor.FourierShapeDescriptor;
import vsdk.toolkit.media.shapeDescriptor.PrimitiveCountShapeDescriptor;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.VoxelVolume;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleBodyGroup;
import vsdk.toolkit.processing.SpharmonicKitWrapper;
import vsdk.framework.Component;

/**
Shape descriptors of 3D models ([FUNK2003]) that do not need a renderer:
the posing of a set of bodies in the unit cube, the count of their
primitives, and the spherical harmonics descriptor of a voxel volume. The
projected view descriptors (13 orthographic views of the posed bodies) are
computed by the renderer specific subclasses (`Jogl2ShapeDescriptor3DGenerator`).
*/
public class ShapeDescriptor3DGenerator extends Component
{
    /**
    Given a sphere's texture map codified for ocuppancy test, this method
    computes a spherical harmonic (Fourier transform) and inserts the first
    coefficient in to the shape description.
    */
    /// BORROW: `textureRef`: valid during the call.
    protected boolean
    computeSphericalHarmonicsCoefficients(IndexedColorImageUncompressed textureRef,
                           FourierShapeDescriptor fourierShapeDescriptor,
                           int groupIndex, double r)
    {
        byte image[];
        double sphericalHarmonicsR[];
        double sphericalHarmonicsI[];
        int i;

        sphericalHarmonicsR = new double[16];
        sphericalHarmonicsI = new double[16];
        image = textureRef.getRawImage();

        double hr, hi;
        boolean status = 
        SpharmonicKitWrapper.calculateSphericalHarmonics(
            image, sphericalHarmonicsR, sphericalHarmonicsI);

        if ( !status ) {
            return false;
        }
        else {
            for ( i = 0; i < sphericalHarmonicsR.length; i++ ) {
                hr = sphericalHarmonicsR[i];
                hi = sphericalHarmonicsI[i];
                fourierShapeDescriptor.setFeature(groupIndex, i, hr, hi); 
            }
        }

        return true;
    }

    /**
    Given a voxelized geometry, current method extract from it the
    a (partial) shape descriptor using a spherical harmonic technique.
    This algorithm implements the radial decomposition of a voxel volume
    in to spheres with (texture) maps associated with it, as described in
    [FUNK2003].4.2.
    */
    /// BORROW: `vvRef`: valid during the call.
    protected boolean processSphericalHarmonics(VoxelVolume vvRef,
        int groupIndex, FourierShapeDescriptor fourierShapeDescriptor,
        Vector3Dd cm, double averageDistance)
    {
        // (r, tetha, phi)
        double r = (((double)groupIndex) / 31.0) * (2 * averageDistance);
        double tetha, phi;

        /// OWN: used only in this method; released at its end.
        Sphere sphere;
        /// OWN: used only in this method; released at its end.
        IndexedColorImageUncompressed texture;
        int s, t;
        int voxelValue;
        Vector3Dd p = new Vector3Dd();

        sphere = new Sphere(r);

        texture = new IndexedColorImageUncompressed();
        texture.init(64, 64);

        //- Build sphere's texture map from voxel grid --------------------
        for ( s = 0; s < texture.getXSize(); s++ ) {
            for ( t = 0; t < texture.getYSize(); t++ ) {
                tetha =
             ((double)s) / ((double)texture.getXSize()) * Math.PI * 2;
                phi =
             ((double)t) / ((double)texture.getYSize()) * Math.PI;
                p = Vector3Dd.fromSpherical(r, tetha, phi);
                p = cm.add(p);
                voxelValue = vvRef.getVoxelAtPosition(p.x(), p.y(), p.z());
                if ( voxelValue < 128 ) {
                    texture.putPixel(s, t, (byte)255);
                }
                else {
                    texture.putPixel(s, t, (byte)0);
                }
            }
        }

        if ( !computeSphericalHarmonicsCoefficients(
                  texture, fourierShapeDescriptor, groupIndex, r) ) {
            return false;
        }

        //-----------------------------------------------------------------
        //vsdk.toolkit.io.image.ImagePersistence.exportJPG(new File("sphere"+(100+groupIndex)+".jpg"), texture);
        return true;
    }

    /**
    Given a set of bodies, this method is responsible of generating a new
    geometric transformation for the set, so the models contained be
    "normalized".
    Note this operation just accounts for scale/translate normalization,
    and leaves untouched rotation. Other methods could normalize also
    rotation.
    This simple method is useful for rotational invariant image shape
    descriptor use.
    */
    public SimpleBodyGroup
    calculateUnitCubePosing(SimpleBodyGroup referenceBodies)
    {
        //- Will render a normalized body inside the unit cube ------------
        SimpleBodyGroup bodySet = new SimpleBodyGroup();
        int i;
        double minmax[];

        Vector3Dd p;

        //-----------------------------------------------------------------
        minmax = referenceBodies.getMinMax();
        Vector3Dd min, max, s;
        min = new Vector3Dd(minmax[0], minmax[1], minmax[2]);
        max = new Vector3Dd(minmax[3], minmax[4], minmax[5]);
        s = new Vector3Dd(max.x() - min.x(), max.y() - min.y(), max.z() - min.z());

        double maxsize = s.x();
        if ( s.y() > maxsize ) maxsize = s.y();
        if ( s.z() > maxsize ) maxsize = s.z();
        // The 95% scale factor is to allow a full render of the object to
        // fit inside the rendered view
        s = new Vector3Dd((2/maxsize) * 0.95, (2/maxsize) * 0.95,
                         (2/maxsize) * 0.95);

        p = max.add(min);
        p = p.multiply(-1/maxsize);

        bodySet.setPosition(p);
        bodySet.setScale(s);

        //-----------------------------------------------------------------
        /// BORROW: element of the list of `getBodies`; valid in this method.
        SimpleBody referenceBodyRef;
        /// OWN: handed to the list of `bodySet`.
        SimpleBody framedBody;

        for ( i = 0; i < referenceBodies.getBodies().size(); i++ ) {
            referenceBodyRef = referenceBodies.getBodies().get(i);
            framedBody = new SimpleBody();
            framedBody.setGeometry(referenceBodyRef.getGeometry());
            framedBody.setPosition(referenceBodyRef.getPosition());
            framedBody.setRotation(referenceBodyRef.getRotation());
            framedBody.setRotationInverse(referenceBodyRef.getRotationInverse());
            framedBody.setMaterial(new SimpleMaterial());
            bodySet.getBodies().add(framedBody);
        }

        return bodySet;
    }

    public PrimitiveCountShapeDescriptor
    calculatePrimitiveCountShapeDescriptor(SimpleBodyGroup referenceBodies, String label)
    {
        PrimitiveCountShapeDescriptor primitiveCountShapeDescriptor;
        primitiveCountShapeDescriptor = new PrimitiveCountShapeDescriptor(label);
        int i, j;
        /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
        Geometry referenceGeometryRef;
        /// BORROW: `referenceGeometryRef`; valid in this method.
        TriangleMesh meshRef;
        /// BORROW: `referenceGeometryRef`; valid in this method.
        TriangleMeshGroup meshGroupRef;
        /// BORROW: element of the list of `getBodies`; valid in this method.
        SimpleBody referenceBodyRef;
        long totalVertices = 0;
        long totalTriangles = 0;

        for ( i = 0; i < referenceBodies.getBodies().size(); i++ ) {
            referenceBodyRef = referenceBodies.getBodies().get(i);
            referenceGeometryRef = referenceBodyRef.getGeometry();
            if ( referenceGeometryRef instanceof TriangleMesh ) {
                meshRef = (TriangleMesh)referenceGeometryRef;
                totalVertices += meshRef.getNumVertices();
                totalTriangles += meshRef.getNumTriangles();
            }
            else if ( referenceGeometryRef instanceof TriangleMeshGroup ) {
                meshGroupRef = (TriangleMeshGroup)referenceGeometryRef;
                for ( j = 0; j < meshGroupRef.getMeshes().size(); j++ ) {
                    meshRef = meshGroupRef.getMeshes().get(j);
                    totalVertices += meshRef.getNumVertices();
                    totalTriangles += meshRef.getNumTriangles();
                }
            }
        }
        primitiveCountShapeDescriptor.setFeature(VSDK.POINT, totalVertices);
            
        primitiveCountShapeDescriptor.setFeature(VSDK.TRIANGLE, totalTriangles);
        return primitiveCountShapeDescriptor;
    }

    /// BORROW: `vvRef`: valid during the call.
    public FourierShapeDescriptor
    calculateSphericalHarmonicsShapeDescriptor(VoxelVolume vvRef, String label)
        throws Exception
    {
        FourierShapeDescriptor fourierShapeDescriptor;

        //- Calculate average distance from nonzero voxels to cm ----------
        // This accounts for scale normalization as in [FUNK2003].4.1.
        Vector3Dd cm; // Center of mass for vv, in VoxelVolume coordinates
        int x, y, z;

        cm = vvRef.doCenterOfMass();
        int numberOfNonZeroVoxels = 0;
        double d; // Distance between a given voxel and center of mass
        Vector3Dd p; // Position of voxel
        double averageDistance = 0;

        for ( x = 0; x < vvRef.getXSize(); x++ ) {
            for ( y = 0; y < vvRef.getYSize(); y++ ) {
                for ( z = 0; z < vvRef.getZSize(); z++ ) {
                    if ( vvRef.getVoxel(x, y, z) != 0 ) {
                        p = vvRef.getVoxelPosition(x, y, z);
                        averageDistance += Vector3Dd.distance(cm, p);
                        numberOfNonZeroVoxels++;
                    }
                }
            }
        }
        averageDistance /= (double)numberOfNonZeroVoxels;

        //- Spherical harmonic shape descriptor extraction ------------
        int i;

        fourierShapeDescriptor = new FourierShapeDescriptor(label);
        for ( i = 0; i < 32; i++ ) {
            if ( !processSphericalHarmonics(vvRef, i, fourierShapeDescriptor, cm,
                      averageDistance) ) {
                throw new Exception ("Error processing spherical harmonics.");
            }
        }
        return fourierShapeDescriptor;
    }
}
