#ifndef __PROGRESS_MONITOR__
#define __PROGRESS_MONITOR__

#include "vsdk/toolkit/gui/PresentationElement.h"
class ProgressMonitor : public PresentationElement {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    virtual ~ProgressMonitor() {}
    virtual void begin() = 0;
    virtual void end() = 0;
    virtual void update(double minValue, double maxValue, double currentValue) = 0;
    virtual double getCurrentPercent() = 0;
};

#endif
