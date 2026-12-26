#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"
#include "vsdk/toolkit/media/crt/CrtDisplay.h"
#include "vsdk/toolkit/media/crt/CrtFrame.h"

/** Longest real frame the simulation follows; longer stalls drop time */
static const double MAX_REAL_FRAME = 0.1;
static const double MIN_REAL_FRAME = 1.0e-4;
static const double ERASE_FLASH = 0.5;
static const double ERASE_FLASH_TIME = 0.12;
/** Charge of a single storage tube write pass, in units of the gain */
static const double STORAGE_WRITE_CHARGE = 3.0;
static const double SQRT_TWO_PI = 2.5066282746310002;

CrtDisplay::CrtDisplay()
    : loadedPhosphorIndex(-1), windowWidth(1), windowHeight(1), faceWidth(1),
      faceHeight(1), simulatedTime(0.0), realTime(0.0), pictureNeeded(true),
      pendingFlags(0), flash(0.0), refreshPhosphorIndex(0)
{
    followSettings();
}

CrtSettings &
CrtDisplay::getSettings()
{
    return settings;
}

const CrtSettings &
CrtDisplay::getSettings() const
{
    return settings;
}

const PhosphorModel &
CrtDisplay::getPhosphor() const
{
    return phosphor;
}

/** The strokes no longer fit the display: the program sends them again */
void
CrtDisplay::losePicture()
{
    processor.clear();
    movingProcessor.clear();
    updateStolenShare();
    pictureNeeded = true;
}

void
CrtDisplay::followSettings()
{
    if (settings.getPhosphorIndex() != loadedPhosphorIndex) {
        loadedPhosphorIndex = settings.getPhosphorIndex();
        phosphor = PhosphorModel::getPreset(loadedPhosphorIndex);
    }
    if (settings.getDisplayModel() != processor.getModel()) {
        losePicture();
        processor.setModel(settings.getDisplayModel());
        pendingFlags |= CrtDecayParameters::ERASE;
    }
    const CrtFace face = getFace();
    if (face.getWidth() != faceWidth || face.getHeight() != faceHeight) {
        losePicture();
        faceWidth = face.getWidth();
        faceHeight = face.getHeight();
    }
    processor.setMaxRefreshRate(settings.getMaxRefreshRate());
    movingProcessor.setMaxRefreshRate(settings.getMovingPartRate());
}

/** The beam leaves the picture to trace the moving part */
void
CrtDisplay::updateStolenShare()
{
    const BeamDisplayFile *file = movingProcessor.getNewestFile();
    processor.setStolenShare(file == nullptr ? 0.0
        : file->getDuration() / movingProcessor.getNewestPassPeriod());
}

bool
CrtDisplay::setPhosphor(const java::String &name)
{
    const int index = PhosphorModel::findPreset(name);
    if (index < 0) {
        return false;
    }
    settings.setPhosphorIndex(index);
    followSettings();
    return true;
}

void
CrtDisplay::nextPhosphor()
{
    settings.setPhosphorIndex(
        (settings.getPhosphorIndex() + 1) % PhosphorModel::getPresetCount());
    followSettings();
}

void
CrtDisplay::setDisplayModel(DisplayModel::Value model)
{
    if (model == settings.getDisplayModel()) {
        return;
    }
    if (model == DisplayModel::STORAGE) {
        refreshPhosphorIndex = settings.getPhosphorIndex();
        settings.setPhosphorIndex(PhosphorModel::STORAGE_TUBE_PRESET);
        flash = ERASE_FLASH;
    }
    else {
        settings.setPhosphorIndex(refreshPhosphorIndex);
    }
    settings.setDisplayModel(model);
    followSettings();
}

void
CrtDisplay::toggleSlowMotion()
{
    settings.setSlowMotion(!settings.isSlowMotion());
}

void
CrtDisplay::changeSlowMotionFactor(double multiplier)
{
    double factor = settings.getSlowMotionFactor() * multiplier;
    if (factor < 1.0e-5) {
        factor = 1.0e-5;
    }
    if (factor > 0.5) {
        factor = 0.5;
    }
    settings.setSlowMotionFactor(factor);
}

void
CrtDisplay::setWindowSize(int width, int height)
{
    windowWidth = width > 0 ? width : 1;
    windowHeight = height > 0 ? height : 1;
    losePicture();
    followSettings();
}

CrtFace
CrtDisplay::getFace() const
{
    CrtFace face(windowWidth, windowHeight, settings.isSquareFace());
    if (!settings.isPlain()) {
        face.setCurvature(settings.getCurvature());
    }
    return face;
}

bool
CrtDisplay::needsPicture() const
{
    return pictureNeeded;
}

void
CrtDisplay::submit(const java::ArrayList<BeamLine> &lines)
{
    followSettings();
    pictureNeeded = false;
    scheduler.setAspectRatio(
        static_cast<double>(faceWidth) / static_cast<double>(faceHeight));
    scheduler.configure(settings, settings.getDisplayModel());
    const bool refresh = settings.getDisplayModel() == DisplayModel::REFRESH;
    BeamDisplayFile *file = scheduler.schedule(lines, refresh);
    if (!refresh) {
        // Page erase before writing the new picture
        pendingFlags |= CrtDecayParameters::ERASE;
        flash = ERASE_FLASH;
    }
    processor.submit(file, simulatedTime);
}

bool
CrtDisplay::append(const java::ArrayList<BeamLine> &lines)
{
    followSettings();
    if (settings.getDisplayModel() != DisplayModel::STORAGE) {
        return false;
    }
    scheduler.setAspectRatio(
        static_cast<double>(faceWidth) / static_cast<double>(faceHeight));
    scheduler.configure(settings, DisplayModel::STORAGE);
    processor.append(scheduler.schedule(lines, false), simulatedTime);
    return true;
}

void
CrtDisplay::submitMovingPart(const java::ArrayList<BeamLine> &lines)
{
    followSettings();
    scheduler.setAspectRatio(
        static_cast<double>(faceWidth) / static_cast<double>(faceHeight));
    // Refreshed on both models of display
    scheduler.configure(settings, DisplayModel::REFRESH);
    scheduler.setBeamOrder(BeamOrder::GREEDY);
    movingProcessor.submit(scheduler.schedule(lines, true), simulatedTime);
    updateStolenShare();
}

void
CrtDisplay::eraseWithFlags(unsigned int flags)
{
    processor.clear();
    movingProcessor.clear();
    updateStolenShare();
    pictureNeeded = false;
    pendingFlags |= flags;
    if (settings.getDisplayModel() == DisplayModel::STORAGE) {
        flash = ERASE_FLASH;
    }
}

void
CrtDisplay::eraseAll()
{
    eraseWithFlags(CrtDecayParameters::ERASE | CrtDecayParameters::ERASE_BURN |
        CrtDecayParameters::ERASE_HISTORY);
}

void
CrtDisplay::burnInAndErase()
{
    // The dose is the recent average of what was shown (history)
    eraseWithFlags(CrtDecayParameters::APPLY_BURN_DOSE | CrtDecayParameters::ERASE |
        CrtDecayParameters::ERASE_HISTORY);
}

double
CrtDisplay::getBeamSigmaPixels() const
{
    return settings.getBeamSigmaPixelsAt768() * static_cast<double>(faceHeight) / 768.0;
}

double
CrtDisplay::getEnergyScale() const
{
    // A line traced at the refresh writing speed, 60 times per second, has
    // a fast luminance of about 1 (see phosphor.glsl)
    const double speedPixels =
        settings.getRefreshTraceSpeed() * 0.5 * static_cast<double>(faceHeight);
    return speedPixels / (getBeamSigmaPixels() * SQRT_TWO_PI * 60.0);
}

double
CrtDisplay::clampFrameTime(double realSeconds)
{
    return java::Math::max(java::Math::min(realSeconds, MAX_REAL_FRAME), MIN_REAL_FRAME);
}

void
CrtDisplay::advance(double realSeconds, CrtFrame &outFrame)
{
    followSettings();
    const double realDt = clampFrameTime(realSeconds);
    realTime += realDt;
    const double simulatedDt = realDt * settings.getTimeScale();
    simulatedTime += simulatedDt;
    flash *= java::Math::exp(-realDt / ERASE_FLASH_TIME);
    fillFrame(simulatedDt, realDt, outFrame);
}

void
CrtDisplay::fillFrame(double simulatedDt, double realDt, CrtFrame &frame)
{
    const PhosphorModel &p = phosphor;
    const bool storage = settings.getDisplayModel() == DisplayModel::STORAGE;
    const bool plain = settings.isPlain();
    const double windowStart = simulatedTime - simulatedDt;
    processor.execute(windowStart, simulatedTime, frame.getDraws());
    java::ArrayList<BeamDraw> movingDraws;
    movingProcessor.execute(windowStart, simulatedTime, movingDraws);
    for (long int i = 0; i < movingDraws.size(); i++) {
        movingDraws.get(i).setStored(!storage);
    }
    frame.getDraws().addAll(movingDraws);
    frame.setSquareFace(settings.isSquareFace());
    frame.setPlain(plain);

    const double sigma = getBeamSigmaPixels();
    const double scale = getEnergyScale();
    const double slowFraction = 1.0 - p.getFastFraction();
    // Storage target: one write pass at the storage speed charges it to
    // STORAGE_WRITE_CHARGE (see slowLuminance in phosphor.glsl)
    const double storagePeak = scale * sigma * SQRT_TWO_PI /
        (settings.getStorageWriteSpeed() * 0.5 * static_cast<double>(faceHeight)) *
        slowFraction;
    const double slowScale = storage ? STORAGE_WRITE_CHARGE / storagePeak
                                     : 1.0 / p.getTauSlow();
    const double eyeKeep = java::Math::exp(-realDt / settings.getEyeTime());
    const double eyeGain = (1.0 - eyeKeep) / simulatedDt;

    CrtDecayParameters &decay = frame.getDecay();
    decay.flags = pendingFlags | (storage ? CrtDecayParameters::STORAGE_MODE : 0u);
    pendingFlags = 0;
    decay.fastDecay = static_cast<float>(java::Math::exp(-simulatedDt / p.getTauFast()));
    decay.slowDecay = storage ? 1.0f
                              : static_cast<float>(java::Math::exp(-simulatedDt / p.getTauSlow()));
    decay.eyeKeep = static_cast<float>(eyeKeep);
    decay.eyeGain = static_cast<float>(eyeGain);
    decay.historyKeep =
        static_cast<float>(java::Math::exp(-realDt / settings.getBurnHistoryTime()));
    decay.slowLuminanceScale = static_cast<float>(slowScale);
    decay.burnDose = static_cast<float>(settings.getBurnDose());
    decay.storeLevel = static_cast<float>(settings.getStoreLevel());

    CrtBeamParameters &beam = frame.getBeam();
    beam.sigma = static_cast<float>(sigma);
    beam.energyScale = static_cast<float>(scale);
    beam.eyeGain = static_cast<float>(eyeGain);
    beam.tauFast = static_cast<float>(p.getTauFast());
    beam.tauSlow = storage ? 0.0f : static_cast<float>(p.getTauSlow());
    beam.fastFraction = static_cast<float>(p.getFastFraction());
    beam.slowFraction = static_cast<float>(slowFraction);

    // Slow motion is watched like high speed footage: the beam spot is
    // brighter than a refreshed line by about 1 / time scale (its light
    // comes in a shorter time), so the fast component gain follows the time
    // scale, and the afterglow, which is what remains of the older lines,
    // is boosted.
    CrtComposeParameters &compose = frame.getCompose();
    double fastGain = 1.0;
    double slowGain = 1.0;
    if (settings.isSlowMotion()) {
        fastGain = settings.getSlowMotionFactor() * settings.getSlowMotionSpotGain();
        if (fastGain > 1.0) {
            fastGain = 1.0;
        }
        slowGain = settings.getSlowMotionExposureBoost();
    }
    for (int i = 0; i < 3; i++) {
        compose.fastColor[i] = static_cast<float>(p.getFastColor(i) * fastGain);
        compose.slowColor[i] = static_cast<float>(p.getSlowColor(i) * slowGain);
        compose.ghostColor[i] = settings.getGhostColor(i);
    }
    compose.fastColor[3] = static_cast<float>(settings.getExposure());
    compose.slowColor[3] = static_cast<float>(slowScale);
    compose.ghostColor[3] = static_cast<float>(settings.getBurnEfficiencyLoss());
    compose.tube[0] = static_cast<float>(plain ? 0.0 : settings.getCurvature());
    compose.tube[1] = static_cast<float>(plain ? 0.0 : flash);
    compose.tube[2] = static_cast<float>(std::fmod(realTime, 1000.0));
    compose.tube[3] = storage ? 1.0f : 0.0f;
    compose.optics[0] = static_cast<float>(plain ? 0.0 : settings.getHalation());
    compose.optics[1] = static_cast<float>(plain ? 0.0 : settings.getFaceGlow());
    compose.optics[2] = static_cast<float>(settings.getStoreLevel());
    compose.optics[3] = 0.0f;
}

double
CrtDisplay::getRefreshEstimate() const
{
    const double period = processor.getNewestPassPeriod();
    if (period <= 0.0 || processor.getModel() == DisplayModel::STORAGE) {
        return 0.0;
    }
    return 1.0 / period;
}

long int
CrtDisplay::getSpotCount() const
{
    const BeamDisplayFile *file = processor.getNewestFile();
    return file == nullptr ? 0L
        : java::Math::round(file->getTraceLength() / settings.getSpotSpacing());
}

double
CrtDisplay::getPassPeriod() const
{
    return processor.getPassPeriod();
}

double
CrtDisplay::getPassProgress() const
{
    return processor.getPassProgress(simulatedTime);
}

const BeamDisplayFile *
CrtDisplay::getActiveFile() const
{
    return processor.getActiveFile();
}
