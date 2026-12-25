#ifndef __CSG_POINT_WORKSPACE__
#define __CSG_POINT_WORKSPACE__
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventReference.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayWorkspace.h"
class CsgExpression;
// Caller-owned scratch storage for certified point containment and the POV
// heuristic's event selection. It is reused across queries by one worker and
// must not be shared between concurrent queries; its contents are meaningful
// only during a query. The lists are used as stacks by the recursive queries.
class CsgPointWorkspace {
private:
    /// BORROW: expressions being visited by the current query; valid during that query; never
    /// deleted here.
    ArrayList<const CsgExpression*> path;
    ArrayList<GeometryContainment::Value> results;
    ArrayList<CsgRayEventReference> events;
    // Scratch storage of the leaf ray queries.
    CsgRayWorkspace ray;

public:
    CsgPointWorkspace();
    ~CsgPointWorkspace();
    void clear();

    const ArrayList<const CsgExpression*> &getPath() const { return path; }
    ArrayList<const CsgExpression*> &getPath() { return path; }
    const ArrayList<GeometryContainment::Value> &getResults() const { return results; }
    ArrayList<GeometryContainment::Value> &getResults() { return results; }
    const ArrayList<CsgRayEventReference> &getEvents() const { return events; }
    ArrayList<CsgRayEventReference> &getEvents() { return events; }
    const CsgRayWorkspace &getRay() const { return ray; }
    CsgRayWorkspace &getRay() { return ray; }
};
#endif
