#ifndef __CSG_RAY_EVENT_CURSOR__
#define __CSG_RAY_EVENT_CURSOR__
class CsgRayEventCursor {
private:
    long int index;

public:
    CsgRayEventCursor();

    long int getIndex() const { return index; }
    void setIndex(long int value) { index = value; }
};
#endif
