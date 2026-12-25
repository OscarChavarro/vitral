#include "java/util/ArrayList.txx"

#include "calligraphic/DisplayProcessor.h"
#include "model/DisplayFile.h"

/** Passes per frame bound: beyond it the processor drops time */
static const int MAX_PASSES_PER_FRAME = 256;

DisplayProcessor::DisplayProcessor()
    : model(DisplayModel::REFRESH), minimumPeriod(1.0 / 60.0), activeFile(nullptr),
      pending(nullptr), passStart(0.0)
{
}

DisplayProcessor::~DisplayProcessor()
{
    clear();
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
DisplayProcessor::retire(DisplayFile *file)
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
}

void
DisplayProcessor::submit(DisplayFile *file, double now)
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
        retire(activeFile);
        retire(pending);
        pending = nullptr;
        activeFile = file;
        passStart = now;
        return;
    }
    retire(pending);
    pending = file;
}

double
DisplayProcessor::periodOf(const DisplayFile *file) const
{
    const double duration = file != nullptr ? file->getDuration() : 0.0;
    return duration > minimumPeriod ? duration : minimumPeriod;
}

void
DisplayProcessor::addDraws(const DisplayFile *file, double start, double from,
    double to, double frameEnd, java::ArrayList<BeamDraw> &outDraws) const
{
    BeamDraw draw;
    draw.file = file;
    draw.windowStart = from - start;
    draw.windowEnd = to - start;
    draw.frameEnd = frameEnd - start;
    if (file->findRange(draw.windowStart, draw.windowEnd, draw.first, draw.count)) {
        outDraws.add(draw);
    }
}

void
DisplayProcessor::execute(double windowStart, double windowEnd,
    java::ArrayList<BeamDraw> &outDraws)
{
    outDraws.clear();
    for (long int i = 0; i < retired.size(); i++) {
        delete retired.get(i);
    }
    retired.clear();

    if (model == DisplayModel::STORAGE) {
        if (activeFile == nullptr) {
            return;
        }
        const double writeEnd = passStart + activeFile->getDuration();
        const double from = windowStart > passStart ? windowStart : passStart;
        const double to = windowEnd < writeEnd ? windowEnd : writeEnd;
        if (to >= from) {
            addDraws(activeFile, passStart, from, to, windowEnd, outDraws);
        }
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

const DisplayFile *
DisplayProcessor::getActiveFile() const
{
    return activeFile;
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
