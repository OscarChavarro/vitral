//= Oscar Chavarro, June 16 2007.                                           =
//= References:                                                             =
//= [FUNK2003], Funkhouser, Thomas.  Min, Patrick. Kazhdan, Michael. Chen,  =
//=     Joyce. Halderman, Alex. Dobkin, David. Jacobs, David. "A Search     =
//=     Engine for 3D Models", ACM Transactions on Graphics, Vol 22. No1.   =
//=     January 2003. Pp. 83-105                                            =

package vsdk.framework.shapeMatching;

// Java basic classes
import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK Classes
import vsdk.toolkit.media.shapeDescriptor.ShapeDescriptor;
import vsdk.toolkit.media.shapeDescriptor.FourierShapeDescriptor;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.environment.scene.SimpleBodyGroup;
import vsdk.toolkit.processing.ImageProcessing;

/**
The projected view shape descriptors of [FUNK2003].5 computed with JOGL
(OpenGL 2): the bodies, posed by `calculateUnitCubePosing`, are rendered by a
`Jogl2ProjectedViewRenderer`; the rest of the descriptors come from
`ShapeDescriptor3DGenerator`.
*/
public class Jogl2ShapeDescriptor3DGenerator extends ShapeDescriptor3DGenerator
{
    /**
    Given a set of possed geometries (with respecto to unit cube), this method
    calculates an ortogonal projection to a newly created distance field image,
    for shape extraction technique described in [FUNK2003].5, and figure
    [FUNK2003].8.

    PRE:
    Current implementation uses hardware accelerated ZBuffer algorithm via
    OpenGL / JOGL, so it needs a working GL context, large enough to contain
    the viewport image to be rendered.
    */
    private IndexedColorImageUncompressed
    createCube13ProjectedViewDistanceField(GL2 gl, SimpleBodyGroup referenceBodies, int cam, int distanceFieldSide, Jogl2ProjectedViewRenderer projectedViewRenderer)
    {
        //- Execute posing ------------------------------------------------
        SimpleBodyGroup bodySet = calculateUnitCubePosing(referenceBodies);

        //- Render will proceed in a PBuffer ------------------------------
        IndexedColorImageUncompressed distanceFieldIndexed;

        projectedViewRenderer.configureScene(bodySet, cam);
        projectedViewRenderer.draw(gl);

        //-----------------------------------------------------------------
        distanceFieldIndexed = new IndexedColorImageUncompressed();
        distanceFieldIndexed.init(distanceFieldSide, distanceFieldSide);
        ImageProcessing.processDistanceFieldWithArray(projectedViewRenderer.getImage(), distanceFieldIndexed, 1);

        //vsdk.toolkit.io.image.ImagePersistence.exportGIF(new java.io.File("outline"+(100+cam)+".gif"), projectedViewRenderer.image);
        //vsdk.toolkit.io.image.ImagePersistence.exportGIF(new java.io.File("distanceField"+(100+cam)+".gif"), distanceFieldIndexed);

        //- Mark unused objects for garbage collection --------------------
        //bodySet = null;
        projectedViewRenderer.configureScene(null, cam);

        //- Obtain Pbuffer's rendered image -------------------------------
        return distanceFieldIndexed;
    }

    /**
    For each one of the 13 views as described in [FUNK2003].5, and figure
    [FUNK2003].8. this method executes the following steps:
      - Calculate the distance field for the given view
      - Extracts 32 radial functions from the distance field
      - Computes the first 16 circular harmonics for each circular function
        (trigonometrics decomposition)
      - Adds newly computed shape descriptor to specified `descriptorsList`
    */
    public IndexedColorImageUncompressed[]
    calculateCube13ProjectedViewsShapeDescriptors(GL2 gl, SimpleBodyGroup referenceBodies, ArrayList<ShapeDescriptor> descriptorsList, int distanceFieldSide, Jogl2ProjectedViewRenderer projectedViewRenderer, boolean exportDistanceFields) throws Exception
    {
        FourierShapeDescriptor fourierShapeDescriptor;
        IndexedColorImageUncompressed distanceField;
        int i;
        IndexedColorImageUncompressed array[] = null;

        if ( exportDistanceFields ) {
            array = new IndexedColorImageUncompressed[13];
        }

        for ( i = 1; i <= 13; i++ ) {
            //- Generate distance field for i-th projection -------------------
            distanceField = createCube13ProjectedViewDistanceField(
                gl, referenceBodies, i, distanceFieldSide,
                projectedViewRenderer);
            if ( distanceField == null ) {
                throw new Exception("Error processing projected texture!");
            }

            //- Calculate Fourier coefficients for radial functions -----------
            ShapeDescriptor2DGenerator component = new ShapeDescriptor2DGenerator();
            fourierShapeDescriptor = component.calculateCircularHarmonicsShapeDescriptor(distanceField, "PROJECTED_VIEW_CUBE_"+i);
            if ( fourierShapeDescriptor == null ) {
                throw new Exception("Error processing projected texture circular shape descriptor!");
            }
            descriptorsList.add(fourierShapeDescriptor);

            //- Mark null reference for garbage collector ---------------------
            if ( exportDistanceFields ) {
                array[i-1] = distanceField;
            }
            else {
                //distanceField = null;
            }
        }
        return array;
    }
}
