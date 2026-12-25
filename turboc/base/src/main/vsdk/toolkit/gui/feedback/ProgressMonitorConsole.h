#ifndef __PROGRESS_MONITOR_CONSOLE__
#define __PROGRESS_MONITOR_CONSOLE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
class ProgressMonitorConsole : public ProgressMonitor {
private:
    pthread_mutex_t lock;
    double currentPercent;
    double jumpPercent;
    int lastPrintedLabel;

    BOOLEAN testLabelLimit(int limit);

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    ProgressMonitorConsole();
    virtual ~ProgressMonitorConsole();

    virtual void begin();
    virtual void end();
    virtual void update(double minValue, double maxValue, double currentValue);
    virtual double getCurrentPercent();
};

#endif
