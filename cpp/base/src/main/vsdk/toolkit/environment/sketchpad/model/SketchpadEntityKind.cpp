#include <cstring>

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadEntityKind.h"

static const char *const NAMES[] = {
    "none", "point", "line", "arc", "instance", "text", "digits", "scalar", "dummy", "constraint",
    "point3", "line3", "instance3", "face3", "solid3"
};

static const int VALUE_COUNTS[] = {0, 2, 0, 0, 4, 4, 4, 1, 2, 0, 3, 0, 7, 0, 0};

const char *
SketchpadEntityKind::getName(Value kind)
{
    return NAMES[kind];
}

SketchpadEntityKind::Value
SketchpadEntityKind::fromName(const char *nameRef)
{
    for ( int i = 0; i < COUNT; i++ ) {
        if ( strcmp(NAMES[i], nameRef) == 0 ) {
            return static_cast<Value>(i);
        }
    }
    return NONE;
}

int
SketchpadEntityKind::getValueCount(Value kind)
{
    return VALUE_COUNTS[kind];
}
