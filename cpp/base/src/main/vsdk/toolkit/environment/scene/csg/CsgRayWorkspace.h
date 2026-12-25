#ifndef __CSG_RAY_WORKSPACE__
#define __CSG_RAY_WORKSPACE__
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
    java::ArrayList<const CsgExpression*> path;
    java::ArrayList<CsgRayEventCursor> cursors;
    java::ArrayList<CsgRayEventReference> group;
    java::ArrayList<bool> states;
    java::ArrayList<bool> previous;
    java::ArrayList<bool> trial;
    CsgMembershipCode membership;

public:
    CsgRayWorkspace();
    ~CsgRayWorkspace();

    const java::ArrayList<const CsgExpression *> &getPath() const { return path; }
    java::ArrayList<const CsgExpression *> &getPath() { return path; }
    const java::ArrayList<CsgRayEventCursor> &getCursors() const { return cursors; }
    java::ArrayList<CsgRayEventCursor> &getCursors() { return cursors; }
    const java::ArrayList<CsgRayEventReference> &getGroup() const { return group; }
    java::ArrayList<CsgRayEventReference> &getGroup() { return group; }
    const java::ArrayList<bool> &getStates() const { return states; }
    java::ArrayList<bool> &getStates() { return states; }
    const java::ArrayList<bool> &getPrevious() const { return previous; }
    java::ArrayList<bool> &getPrevious() { return previous; }
    const java::ArrayList<bool> &getTrial() const { return trial; }
    java::ArrayList<bool> &getTrial() { return trial; }
    const CsgMembershipCode &getMembership() const { return membership; }
    CsgMembershipCode &getMembership() { return membership; }
};
#endif
