#ifndef __PROGRESS_MONITOR_IN_RAM__
#define __PROGRESS_MONITOR_IN_RAM__

#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
class ProgressMonitorInRam : public ProgressMonitor {
private:
    double currentPercent;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    ProgressMonitorInRam();
    virtual ~ProgressMonitorInRam() {}

    virtual void begin();
    virtual void end();
    virtual void update(double minValue, double maxValue, double currentValue);
    virtual double getCurrentPercent();
};

#endif
