package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;

/**
Caller-owned scratch storage for certified point containment and the POV
heuristic's event selection. It is reused across queries by one worker and
must not be shared between concurrent queries; its contents are meaningful
only during a query. The lists are used as stacks by the recursive queries.
*/
public class CsgPointWorkspace {
    /// BORROW: expressions being visited by the current query; valid during that query.
    private final ArrayList<CsgExpression> path = new ArrayList<CsgExpression>();

    private final ArrayList<GeometryContainment> results = new ArrayList<GeometryContainment>();

    private final ArrayList<CsgRayEventReference> events = new ArrayList<CsgRayEventReference>();

    // Scratch storage of the leaf ray queries.
    private final CsgRayWorkspace ray = new CsgRayWorkspace();

    public CsgPointWorkspace() {
        }

    public void clear() { path.clear(); results.clear(); events.clear(); }

    public ArrayList<CsgExpression> getPath() {
        return path;
    }

    public ArrayList<GeometryContainment> getResults() {
        return results;
    }

    public ArrayList<CsgRayEventReference> getEvents() {
        return events;
    }

    public CsgRayWorkspace getRay() {
        return ray;
    }
}

