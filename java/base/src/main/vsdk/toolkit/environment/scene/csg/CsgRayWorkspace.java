package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;

/**
Caller-owned scratch storage for CSG ray queries. It is reused across
queries by one worker and must not be shared between concurrent queries.
Its contents are meaningful only during a query.
*/
public class CsgRayWorkspace {
    /// BORROW: expressions being visited by the current query; valid during that query.
    private final ArrayList<CsgExpression> path = new ArrayList<CsgExpression>();

    private final ArrayList<CsgRayEventCursor> cursors = new ArrayList<CsgRayEventCursor>();

    private final ArrayList<CsgRayEventReference> group = new ArrayList<CsgRayEventReference>();

    private final ArrayList<Boolean> states = new ArrayList<Boolean>();

    private final ArrayList<Boolean> previous = new ArrayList<Boolean>();

    private final ArrayList<Boolean> trial = new ArrayList<Boolean>();

    private final CsgMembershipCode membership = new CsgMembershipCode();

    public CsgRayWorkspace() {
        }

    public ArrayList<CsgExpression> getPath() {
        return path;
    }

    public ArrayList<CsgRayEventCursor> getCursors() {
        return cursors;
    }

    public ArrayList<CsgRayEventReference> getGroup() {
        return group;
    }

    public ArrayList<Boolean> getStates() {
        return states;
    }

    public ArrayList<Boolean> getPrevious() {
        return previous;
    }

    public ArrayList<Boolean> getTrial() {
        return trial;
    }

    public CsgMembershipCode getMembership() {
        return membership;
    }
}

