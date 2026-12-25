#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlRoute.h"

WrlRoute::WrlRoute(
    const WrlNode *inFromNodeRef,
    const java::String &inFromEvent,
    const WrlNode *inToNodeRef,
    const java::String &inToEvent,
    int inLine):
    fromNodeRef(inFromNodeRef),
    fromEvent(inFromEvent),
    toNodeRef(inToNodeRef),
    toEvent(inToEvent),
    line(inLine)
{
}

const WrlNode *
WrlRoute::getFromNode() const
{
    return fromNodeRef;
}

const java::String &
WrlRoute::getFromEvent() const
{
    return fromEvent;
}

const WrlNode *
WrlRoute::getToNode() const
{
    return toNodeRef;
}

const java::String &
WrlRoute::getToEvent() const
{
    return toEvent;
}

int
WrlRoute::getLine() const
{
    return line;
}
