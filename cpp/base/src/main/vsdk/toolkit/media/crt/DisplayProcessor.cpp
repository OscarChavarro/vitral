#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/DisplayProcessor.h"
#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"

/** Passes per frame bound: beyond it the processor drops time */
static const int MAX_PASSES_PER_FRAME = 256;
/** The beam always keeps some time for the file */
static const double MAX_STOLEN_SHARE = 0.95;

DisplayProcessor::DisplayProcessor()
    : model(DisplayModel::REFRESH), minimumPeriod(1.0 / 60.0), stolenShare(0.0),
      activeFile(nullptr), pending(nullptr), passStart(0.0)
{
}

DisplayProcessor::~DisplayProcessor()
{
    clear();
    deleteRetired();
}

void
DisplayProcessor::deleteRetired()
{
    for (long int i = 0; i < retired.size(); i++) {
        delete retired.get(i);
    }
    retired.clear();
}

void
DisplayProcessor::setModel(DisplayModel::Value inModel)
{
    if (inModel != model) {
        clear();
    }
    model = inModel;
}

DisplayModel::Value
DisplayProcessor::getModel() const
{
    return model;
}

void
DisplayProcessor::setMaxRefreshRate(double rate)
{
    minimumPeriod = rate > 0.0 ? 1.0 / rate : 0.0;
}

void
DisplayProcessor::setStolenShare(double share)
{
    stolenShare = share < 0.0 ? 0.0 : (share > MAX_STOLEN_SHARE ? MAX_STOLEN_SHARE : share);
}

void
DisplayProcessor::retire(BeamDisplayFile *file)
{
    if (file != nullptr) {
        retired.add(file);
    }
}

void
DisplayProcessor::clear()
{
    retire(activeFile);
    retire(pending);
    activeFile = nullptr;
    pending = nullptr;
    for (long int i = 0; i < appended.size(); i++) {
        retire(appended.get(i));
    }
    appended.clear();
}

void
DisplayProcessor::submit(BeamDisplayFile *file, double now)
{
    if (file == nullptr) {
        return;
    }
    if (file->getSegments().size() == 0) {
        delete file;
        clear();
        return;
    }
    if (model == DisplayModel::STORAGE || activeFile == nullptr) {
        clear();
        activeFile = file;
        passStart = now;
        return;
    }
    retire(pending);
    pending = file;
}

void
DisplayProcessor::append(BeamDisplayFile *file, double now)
{
    if (file == nullptr) {
        return;
    }
    if (model != DisplayModel::STORAGE || file->getSegments().size() == 0) {
        delete file;
        return;
    }
    if (appended.size() > 0 ||
        (activeFile != nullptr && now < passStart + activeFile->getDuration())) {
        appended.add(file);
        return;
    }
    retire(activeFile);
    activeFile = file;
    passStart = now;
}

double
DisplayProcessor::periodOf(const BeamDisplayFile *fileRef) const
{
    const double duration =
        fileRef != nullptr ? fileRef->getDuration() / (1.0 - stolenShare) : 0.0;
    return duration > minimumPeriod ? duration : minimumPeriod;
}

void
DisplayProcessor::addDraws(const BeamDisplayFile *fileRef, double start, double from,
    double to, double frameEnd, java::ArrayList<BeamDraw> &outDraws) const
{
    long int first = 0;
    long int count = 0;
    if (fileRef->findRange(from - start, to - start, first, count)) {
        outDraws.add(BeamDraw(
            fileRef, first, count, from - start, to - start, frameEnd - start));
    }
}

void
DisplayProcessor::executeStorage(double windowStart, double windowEnd,
    java::ArrayList<BeamDraw> &outDraws)
{
    while (activeFile != nullptr) {
        const double writeEnd = passStart + activeFile->getDuration();
        const double from = windowStart > passStart ? windowStart : passStart;
        const double to = windowEnd < writeEnd ? windowEnd : writeEnd;
        if (to >= from) {
            addDraws(activeFile, passStart, from, to, windowEnd, outDraws);
        }
        if (appended.size() == 0 || writeEnd > windowEnd) {
            return;
        }
        retire(activeFile);
        activeFile = appended.remove(0);
        passStart = writeEnd;
    }
}

void
DisplayProcessor::execute(double windowStart, double windowEnd,
    java::ArrayList<BeamDraw> &outDraws)
{
    outDraws.clear();
    deleteRetired();

    if (model == DisplayModel::STORAGE) {
        executeStorage(windowStart, windowEnd, outDraws);
        return;
    }

    if (activeFile == nullptr) {
        if (pending == nullptr) {
            return;
        }
        activeFile = pending;
        pending = nullptr;
        passStart = windowStart;
    }
    int passes = 0;
    while (passes < MAX_PASSES_PER_FRAME) {
        passes++;
        const double passEnd = passStart + periodOf(activeFile);
        const double from = windowStart > passStart ? windowStart : passStart;
        const double to = windowEnd < passEnd ? windowEnd : passEnd;
        if (to >= from) {
            addDraws(activeFile, passStart, from, to, windowEnd, outDraws);
        }
        if (passEnd > windowEnd) {
            return;
        }
        passStart = passEnd;
        if (pending != nullptr) {
            retire(activeFile);
            activeFile = pending;
            pending = nullptr;
        }
    }
    // Too many passes in one frame (a stall): resynchronize
    passStart = windowEnd;
}

const BeamDisplayFile *
DisplayProcessor::getActiveFile() const
{
    return activeFile;
}

const BeamDisplayFile *
DisplayProcessor::getNewestFile() const
{
    if (pending != nullptr) {
        return pending;
    }
    return appended.size() > 0 ? appended.get(appended.size() - 1) : activeFile;
}

bool
DisplayProcessor::hasPendingFile() const
{
    return pending != nullptr;
}

double
DisplayProcessor::getPassPeriod() const
{
    if (activeFile == nullptr) {
        return 0.0;
    }
    return model == DisplayModel::STORAGE ? activeFile->getDuration()
                                          : periodOf(activeFile);
}

double
DisplayProcessor::getNewestPassPeriod() const
{
    const BeamDisplayFile *file = getNewestFile();
    if (file == nullptr) {
        return 0.0;
    }
    return model == DisplayModel::STORAGE ? file->getDuration() : periodOf(file);
}

double
DisplayProcessor::getPassProgress(double now) const
{
    const double period = getPassPeriod();
    if (period <= 0.0) {
        return 0.0;
    }
    double progress = (now - passStart) / period;
    if (progress < 0.0) {
        progress = 0.0;
    }
    return progress > 1.0 ? 1.0 : progress;
}
