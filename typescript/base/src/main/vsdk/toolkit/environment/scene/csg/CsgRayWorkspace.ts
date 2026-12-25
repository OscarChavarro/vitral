import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { CsgExpression } from "./CsgExpression.js";
import { CsgMembershipCode } from "./CsgMembershipCode.js";
import type { CsgRayEventCursor } from "./CsgRayEventCursor.js";
import type { CsgRayEventReference } from "./CsgRayEventReference.js";

// Caller-owned scratch storage for CSG ray queries. It is reused across
// queries by one worker and must not be shared between concurrent queries.
// Its contents are meaningful only during a query.
export class CsgRayWorkspace {
    /// BORROW: expressions being visited by the current query; valid during that query
    private readonly path: ArrayList<CsgExpression>;
    private readonly cursors: ArrayList<CsgRayEventCursor>;
    private readonly group: ArrayList<CsgRayEventReference>;
    private readonly states: ArrayList<boolean>;
    private readonly previous: ArrayList<boolean>;
    private readonly trial: ArrayList<boolean>;
    private readonly membership: CsgMembershipCode;

    public constructor() {
        this.path = new ArrayList<CsgExpression>(8);
        this.cursors = new ArrayList<CsgRayEventCursor>(8);
        this.group = new ArrayList<CsgRayEventReference>(8);
        this.states = new ArrayList<boolean>(8);
        this.previous = new ArrayList<boolean>(8);
        this.trial = new ArrayList<boolean>(8);
        this.membership = new CsgMembershipCode();
    }

    public getPath(): ArrayList<CsgExpression> {
        return this.path;
    }

    public getCursors(): ArrayList<CsgRayEventCursor> {
        return this.cursors;
    }

    public getGroup(): ArrayList<CsgRayEventReference> {
        return this.group;
    }

    public getStates(): ArrayList<boolean> {
        return this.states;
    }

    public getPrevious(): ArrayList<boolean> {
        return this.previous;
    }

    public getTrial(): ArrayList<boolean> {
        return this.trial;
    }

    public getMembership(): CsgMembershipCode {
        return this.membership;
    }
}
