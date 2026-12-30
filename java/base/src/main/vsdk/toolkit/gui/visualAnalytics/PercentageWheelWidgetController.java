package vsdk.toolkit.gui.visualAnalytics;

// VSDK classes
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.gui.Controller;
import vsdk.toolkit.gui.MouseEvent;

/**
Selects and highlights the sectors of a `PercentageWheelWidget` with the
mouse: the ray of the pixel hits the plane z = position of the widget, and
the angle of the hit point around the position gives the sector, counted
counterclockwise from the x axis, when its distance to the position (in
units of the scale) is between the inner radius and the outer border.
*/
public class PercentageWheelWidgetController extends Controller {
    
    /// BORROW: widget of the caller; must outlive this controller.
    private final PercentageWheelWidget controlledWidgetRef;
    
    /// BORROW: `controlledWidgetRef`: kept in attribute `controlledWidgetRef` (see its owner).
    public PercentageWheelWidgetController(PercentageWheelWidget controlledWidgetRef)
    {
        this.controlledWidgetRef = controlledWidgetRef;
    }
    
    public boolean processMousePressedEvent(MouseEvent e, Camera c)
    {
        int i;

        i = selectSector(e.getX(), e.getY(), c);
        
        if ( i == -1 ) {
            return false;
        }
        
        controlledWidgetRef.setSelectedSector(i);

        return true;   
    }
    
    public boolean processMouseReleasedEvent(MouseEvent e)
    {
        return false;        
    }
    
    public boolean processMouseClickedEvent(MouseEvent e)
    {
        return false;        
    }
    
    public boolean processMouseMovedEvent(MouseEvent e, Camera c)
    {
        int i;

        i = selectSector(e.getX(), e.getY(), c);
        
        if ( i == -1 ) {
            return false;
        }
        
        controlledWidgetRef.setHighligtedSector(i);

        return true;   
    }

    /**
    @return the sector under the pixel, or -1 if the pixel is not over the
    wheel or the wheel has no sectors
    */
    private int selectSector(int x, int y, Camera c) {
        /// BORROW: result of `PercentageWheelWidget.getDataset`; valid in this method.
        VisualVariableSet datasetRef = controlledWidgetRef.getDataset();
        if ( datasetRef == null || datasetRef.getDoubles().isEmpty() ) {
            return -1;
        }
        int i;
        Vector3Dd p = controlledWidgetRef.getPosition();
        Ray ray;
        c.updateVectors();
        ray = new CameraRaySampler(c).generateRay(x, y);
        InfinitePlane plane;
        plane = new InfinitePlane(new Vector3Dd(0, 0, 1), p);
        /// OWN: used only in this method; released at its end.
        Ray hit = plane.doIntersectionFirstHit(ray);
        if ( hit == null ) {
            return -1;
        }

        Vector3Dd inPlane;
        double r;
        double angle;
        
        inPlane = hit.getOrigin().add(hit.getDirection().multiply(hit.getT())).subtract(p);
        r = inPlane.length();
        angle = Math.toDegrees(inPlane.obtainSphericalThetaAngle());

        r = r/controlledWidgetRef.getScale();
        
        if ( r < controlledWidgetRef.getInnerRadius() ) {
            // User has click inside label center, nothing happens
            return -1;
        }
        else if ( r > controlledWidgetRef.getOuterRadius() +
                      controlledWidgetRef.getBorderWidth() ) {
            // User has click outside wheel, nothing happens
            return -1;
        }

        int N;
        N = datasetRef.getDoubles().size();

        i = (int)Math.floor(angle * (((double)N) / 360.0));
        return Math.min(i, N - 1);
    }

    /**
     * @return the controlledWidget
     */
    /// BORROW (return): attribute `controlledWidgetRef`.
    public PercentageWheelWidget getControlledWidget() {
        return controlledWidgetRef;
    }
   
}
