#ifndef __CSG_RAY_WORKSPACE__
#define __CSG_RAY_WORKSPACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/csg/CsgMembershipCode.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventReference.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventCursor.h"
class CsgExpression;
// Caller-owned scratch storage for CSG ray queries. It is reused across
// queries by one worker and must not be shared between concurrent queries.
// Its contents are meaningful only during a query.
class CsgRayWorkspace {
private:
    /// BORROW: expressions being visited by the current query; valid during that query; never
    /// deleted here.
    ArrayList<const CsgExpression*> path;
    ArrayList<CsgRayEventCursor> cursors;
    ArrayList<CsgRayEventReference> group;
    ArrayList<BOOLEAN> states;
    ArrayList<BOOLEAN> previous;
    ArrayList<BOOLEAN> trial;
    CsgMembershipCode membership;

public:
    CsgRayWorkspace();
    ~CsgRayWorkspace();

    const ArrayList<const CsgExpression*> &getPath() const { return path; }
    ArrayList<const CsgExpression*> &getPath() { return path; }
    const ArrayList<CsgRayEventCursor> &getCursors() const { return cursors; }
    ArrayList<CsgRayEventCursor> &getCursors() { return cursors; }
    const ArrayList<CsgRayEventReference> &getGroup() const { return group; }
    ArrayList<CsgRayEventReference> &getGroup() { return group; }
    const ArrayList<BOOLEAN> &getStates() const { return states; }
    ArrayList<BOOLEAN> &getStates() { return states; }
    const ArrayList<BOOLEAN> &getPrevious() const { return previous; }
    ArrayList<BOOLEAN> &getPrevious() { return previous; }
    const ArrayList<BOOLEAN> &getTrial() const { return trial; }
    ArrayList<BOOLEAN> &getTrial() { return trial; }
    const CsgMembershipCode &getMembership() const { return membership; }
    CsgMembershipCode &getMembership() { return membership; }
};
#endif
