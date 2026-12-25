#ifndef __CONTROLLER__
#define __CONTROLLER__

#include "vsdk/toolkit/gui/PresentationElement.h"
class Controller : public PresentationElement {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    virtual ~Controller() {}
};


#endif
