#ifndef __WRL_ROUTE__
#define __WRL_ROUTE__

#include "java/lang/String.h"

class WrlNode;

/**
`ROUTE from.eventOut TO to.eventIn` (VRML 97, 4.10.2). Routes are kept so
that documents can be written back; they are never executed.
*/
class WrlRoute {
  private:
    /// ARENA: node of the document tables; deleted with its `WrlDocument`.
    const WrlNode *fromNodeRef;
    java::String fromEvent;
    /// ARENA: node of the document tables; deleted with its `WrlDocument`.
    const WrlNode *toNodeRef;
    java::String toEvent;
    int line;

  public:
    /// ARENA: `inFromNodeRef`, `inToNodeRef`: node of the document tables; deleted with its
    /// `WrlDocument`.
    WrlRoute(const WrlNode *inFromNodeRef, const java::String &inFromEvent, const WrlNode *inToNodeRef,
        const java::String &inToEvent, int inLine);
    WrlRoute(const WrlRoute &) = delete;
    WrlRoute &operator=(const WrlRoute &) = delete;

    /// ARENA (return): node of the document tables; deleted with its `WrlDocument`.
    const WrlNode *getFromNode() const;
    const java::String &getFromEvent() const;
    /// ARENA (return): node of the document tables; deleted with its `WrlDocument`.
    const WrlNode *getToNode() const;
    const java::String &getToEvent() const;
    int getLine() const;
};

#endif
