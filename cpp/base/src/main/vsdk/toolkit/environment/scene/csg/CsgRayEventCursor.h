#ifndef __CSG_RAY_EVENT_CURSOR__
#define __CSG_RAY_EVENT_CURSOR__
class CsgRayEventCursor {
private:
    long int index;

public:
    CsgRayEventCursor();

    long getIndex() const { return index; }
    void setIndex(long value) { index = value; }
};
#endif
