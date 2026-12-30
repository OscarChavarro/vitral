package vsdk.toolkit.gui.viewer.doom;

// Java classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn;
import vsdk.toolkit.environment.scene.doom.DoomSurface;

/**
The vertices of the 3D model of a map of the Doom engine, to find the one the user points to in a view of the map: the
ones that come from a vertex of its VERTEXES lump (DoomMapVertexColumn) and the ones that only the model has, which are
the corners of the polygons of the leaves of the BSP, cut by its partition lines, and the ends of the pieces of the
textures with holes.

pick has gravity: it gives the vertex whose pixel is the nearest to the pointer, up to GRAVITY pixels from it. A vertex
of the lump wins a tie, and a vertex of the model at less than SAME_PLACE map units of it in the plan is that vertex.
*/
public class DoomMapVertexPicker
{
    /// The greatest distance from the pointer to the vertex it picks, in pixels
    public static final double GRAVITY = 24.0;
    /// The distance in the plan under which two vertices are the same, in map units
    public static final double SAME_PLACE = 0.5;

    private final ArrayList<DoomMapVertexColumn> columns;
    private final ArrayList<DoomMapVertexPick> modelVertices;

    /**
    @param inColumns the columns of all the vertices of the map
    */
    public DoomMapVertexPicker(ArrayList<DoomMapVertexColumn> inColumns)
    {
        columns = inColumns;
        modelVertices = new ArrayList<DoomMapVertexPick>();
    }

    /**
    Adds the vertices of a surface of the map that only the model has.
    */
    public void addSurface(DoomSurface surface)
    {
        final int kind = surface.getKind() == DoomSurface.WALL ? DoomMapVertexPick.TEXTURE_VERTEX :
            DoomMapVertexPick.BSP_VERTEX;
        for ( int i = 0; i < surface.getVertices().size(); i++ ) {
            final Vector3Dd position = surface.getVertices().get(i);
            if ( !isOfTheMap(position) ) {
                modelVertices.add(new DoomMapVertexPick(kind, -1, position));
            }
        }
    }

    private boolean isOfTheMap(Vector3Dd position)
    {
        for ( int i = 0; i < columns.size(); i++ ) {
            final double dx = columns.get(i).getPosition().x() - position.x();
            final double dy = columns.get(i).getPosition().y() - position.y();
            if ( dx * dx + dy * dy < SAME_PLACE * SAME_PLACE ) {
                return true;
            }
        }
        return false;
    }

    /**
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the nearest vertex to the pointer, or null when none is near
    */
    /// BORROW: `cameraRef`: valid during the call.
    public DoomMapVertexPick pick(Camera cameraRef, double x, double y)
    {
        DoomMapVertexPick picked = null;
        double nearest = GRAVITY * GRAVITY;

        cameraRef.updateVectors();
        for ( int i = 0; i < columns.size(); i++ ) {
            final DoomMapVertexColumn column = columns.get(i);
            for ( int j = column.getHeightCount() - 1; j >= 0; j-- ) {
                final Vector3Dd position =
                    new Vector3Dd(column.getPosition().x(), column.getPosition().y(), column.getHeight(j));
                final double distance = squaredDistance(cameraRef, position, x, y);
                if ( distance < nearest ) {
                    nearest = distance;
                    picked = new DoomMapVertexPick(DoomMapVertexPick.MAP_VERTEX, column.getIndex(), position);
                }
            }
        }
        for ( int i = 0; i < modelVertices.size(); i++ ) {
            final double distance = squaredDistance(cameraRef, modelVertices.get(i).getPosition(), x, y);
            if ( distance < nearest ) {
                nearest = distance;
                picked = modelVertices.get(i);
            }
        }
        return picked;
    }

    /// BORROW: `cameraRef`: valid during the call.
    private static double squaredDistance(Camera cameraRef, Vector3Dd position, double x, double y)
    {
        final Vector3Dd pixel = cameraRef.projectPoint(position);
        if ( pixel == null ) {
            return Double.MAX_VALUE;
        }
        return (pixel.x() - x) * (pixel.x() - x) + (pixel.y() - y) * (pixel.y() - y);
    }
}
