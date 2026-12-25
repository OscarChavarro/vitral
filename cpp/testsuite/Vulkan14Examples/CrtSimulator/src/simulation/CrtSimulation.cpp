#include <cmath>
#include <cstdio>

#include "java/util/ArrayList.txx"

#include "calligraphic/HiddenLineDisplayFileBuilder.h"
#include "model/DisplayFile.h"
#include "model/PolyhedralScene.h"
#include "render/CrtFrame.h"
#include "simulation/CrtSimulation.h"
#include "vsdk/toolkit/environment/camera/Camera.h"

/** Longest real frame the simulation follows; longer stalls drop time */
static const double MAX_REAL_FRAME = 0.1;
static const double MIN_REAL_FRAME = 1.0e-4;
/** A storage tube waits this long (real seconds) after the camera stops */
static const double STORAGE_QUIET_TIME = 0.15;
static const double ERASE_FLASH = 0.5;
static const double ERASE_FLASH_TIME = 0.12;
/** Charge of a single storage tube write pass, in units of the gain */
static const double STORAGE_WRITE_CHARGE = 3.0;
static const double SQRT_TWO_PI = 2.5066282746310002;

CrtSimulation::CrtSimulation()
    : scene(nullptr), camera(nullptr), tubeWidth(1), tubeHeight(1),
      simulatedTime(0.0), realTime(0.0), redrawRequested(true), quietTime(0.0),
      pendingFlags(0), flash(0.0), refreshPhosphorIndex(0),
      lastAppelMilliseconds(0.0), lastLineCount(0)
{
    currentPhosphor = PhosphorModel::getPreset(settings.phosphorIndex);
}

void
CrtSimulation::init(PolyhedralScene *inScene, Camera *inCamera)
{
    scene = inScene;
    camera = inCamera;
    lineBuilder.setNumberOfThreads(settings.appelThreads);
    currentPhosphor = PhosphorModel::getPreset(settings.phosphorIndex);
    processor.setModel(settings.displayModel);
    processor.setMaxRefreshRate(settings.maxRefreshRate);
    redrawRequested = true;
}

CrtSettings &
CrtSimulation::getSettings()
{
    return settings;
}

const PhosphorModel &
CrtSimulation::phosphor() const
{
    return currentPhosphor;
}

void
CrtSimulation::requestRedraw()
{
    redrawRequested = true;
}

void
CrtSimulation::eraseAll()
{
    processor.clear();
    redrawRequested = false;
    pendingFlags |= PushConstantDecay::ERASE | PushConstantDecay::ERASE_BURN |
        PushConstantDecay::ERASE_HISTORY;
    if (settings.displayModel == DisplayModel::STORAGE) {
        flash = ERASE_FLASH;
    }
}

void
CrtSimulation::burnInAndErase()
{
    // The dose is the recent average of what was shown (history), as if it
    // had stayed on the screen for days
    processor.clear();
    redrawRequested = false;
    pendingFlags |= PushConstantDecay::APPLY_BURN_DOSE | PushConstantDecay::ERASE |
        PushConstantDecay::ERASE_HISTORY;
    if (settings.displayModel == DisplayModel::STORAGE) {
        flash = ERASE_FLASH;
    }
}

void
CrtSimulation::toggleSlowMotion()
{
    settings.slowMotion = !settings.slowMotion;
}

void
CrtSimulation::changeSlowMotionFactor(double multiplier)
{
    double factor = settings.slowMotionFactor * multiplier;
    if (factor < 1.0e-5) {
        factor = 1.0e-5;
    }
    if (factor > 0.5) {
        factor = 0.5;
    }
    settings.slowMotionFactor = factor;
}

void
CrtSimulation::toggleDisplayModel()
{
    if (settings.displayModel == DisplayModel::REFRESH) {
        settings.displayModel = DisplayModel::STORAGE;
        refreshPhosphorIndex = settings.phosphorIndex;
        settings.phosphorIndex = PhosphorModel::STORAGE_TUBE_PRESET;
        flash = ERASE_FLASH;
    }
    else {
        settings.displayModel = DisplayModel::REFRESH;
        settings.phosphorIndex = refreshPhosphorIndex;
    }
    currentPhosphor = PhosphorModel::getPreset(settings.phosphorIndex);
    processor.setModel(settings.displayModel);
    pendingFlags |= PushConstantDecay::ERASE;
    redrawRequested = true;
    quietTime = STORAGE_QUIET_TIME;
}

void
CrtSimulation::nextPhosphor()
{
    settings.phosphorIndex =
        (settings.phosphorIndex + 1) % PhosphorModel::getPresetCount();
    currentPhosphor = PhosphorModel::getPreset(settings.phosphorIndex);
}

void
CrtSimulation::toggleHiddenLines()
{
    settings.showHiddenLines = !settings.showHiddenLines;
    redrawRequested = true;
    quietTime = STORAGE_QUIET_TIME;
}

void
CrtSimulation::onTubeResized(uint32_t width, uint32_t height)
{
    tubeWidth = width > 0 ? width : 1;
    tubeHeight = height > 0 ? height : 1;
    if (camera != nullptr) {
        camera->updateViewportResize(
            static_cast<int>(tubeWidth), static_cast<int>(tubeHeight));
    }
    // The renderer recreated (erased) the tube images: the old display
    // file is obsolete too
    processor.clear();
    redrawRequested = true;
    quietTime = STORAGE_QUIET_TIME;
}

double
CrtSimulation::beamSigmaPixels() const
{
    return settings.beamSigmaPixelsAt768 * static_cast<double>(tubeHeight) / 768.0;
}

double
CrtSimulation::energyScale() const
{
    // A line traced at the refresh writing speed, 60 times per second, has
    // a fast luminance of about 1 (see phosphor.glsl)
    const double speedPixels =
        settings.refreshWriteSpeed * 0.5 * static_cast<double>(tubeHeight);
    return speedPixels / (beamSigmaPixels() * SQRT_TWO_PI * 60.0);
}

void
CrtSimulation::sendPicture()
{
    redrawRequested = false;
    if (scene == nullptr || camera == nullptr) {
        return;
    }
    const double aspect =
        static_cast<double>(tubeWidth) / static_cast<double>(tubeHeight);
    java::ArrayList<BeamLine> lines;
    lastAppelMilliseconds = lineBuilder.buildLines(*scene,
        *camera, settings.showHiddenLines, aspect, settings.hiddenLineDashLength,
        lines);
    lastLineCount = lines.size();
    scheduler.setAspectRatio(aspect);
    scheduler.configure(settings);
    const bool refresh = settings.displayModel == DisplayModel::REFRESH;
    DisplayFile *file = scheduler.schedule(lines, refresh);
    if (!refresh) {
        // Page erase before writing the new picture
        pendingFlags |= PushConstantDecay::ERASE;
        flash = ERASE_FLASH;
    }
    processor.submit(file, simulatedTime);
}

void
CrtSimulation::update(double realSeconds, bool cameraMoving, CrtFrame &outFrame)
{
    double realDt = realSeconds;
    if (realDt > MAX_REAL_FRAME) {
        realDt = MAX_REAL_FRAME;
    }
    if (realDt < MIN_REAL_FRAME) {
        realDt = MIN_REAL_FRAME;
    }
    realTime += realDt;

    if (cameraMoving) {
        redrawRequested = true;
        quietTime = 0.0;
    }
    else {
        quietTime += realDt;
    }
    if (redrawRequested) {
        if (settings.displayModel == DisplayModel::REFRESH ||
            quietTime >= STORAGE_QUIET_TIME) {
            sendPicture();
        }
    }

    const double simulatedDt = realDt * settings.getTimeScale();
    simulatedTime += simulatedDt;
    flash *= std::exp(-realDt / ERASE_FLASH_TIME);
    fillFrame(simulatedDt, realDt, outFrame);
}

void
CrtSimulation::fillFrame(double simulatedDt, double realDt, CrtFrame &frame)
{
    const PhosphorModel &p = phosphor();
    const bool storage = settings.displayModel == DisplayModel::STORAGE;
    processor.execute(simulatedTime - simulatedDt, simulatedTime, frame.draws);

    const double sigma = beamSigmaPixels();
    const double scale = energyScale();
    const double slowFraction = 1.0 - p.fastFraction;
    // Storage target: one write pass at the storage speed charges it to
    // STORAGE_WRITE_CHARGE (see slowLuminance in phosphor.glsl)
    const double storagePeak = scale * sigma * SQRT_TWO_PI /
        (settings.storageWriteSpeed * 0.5 * static_cast<double>(tubeHeight)) *
        slowFraction;
    const double slowScale = storage ? STORAGE_WRITE_CHARGE / storagePeak
                                     : 1.0 / p.tauSlow;
    const double eyeKeep = std::exp(-realDt / settings.eyeTime);
    const double eyeGain = (1.0 - eyeKeep) / simulatedDt;

    PushConstantDecay &decay = frame.decay;
    decay.flags = pendingFlags | (storage ? PushConstantDecay::STORAGE_MODE : 0u);
    pendingFlags = 0;
    decay.fastDecay = static_cast<float>(std::exp(-simulatedDt / p.tauFast));
    decay.slowDecay = storage ? 1.0f
                              : static_cast<float>(std::exp(-simulatedDt / p.tauSlow));
    decay.eyeKeep = static_cast<float>(eyeKeep);
    decay.eyeGain = static_cast<float>(eyeGain);
    decay.historyKeep =
        static_cast<float>(std::exp(-realDt / settings.burnHistoryTime));
    decay.slowLuminanceScale = static_cast<float>(slowScale);
    decay.burnDose = static_cast<float>(settings.burnDose);
    decay.storeLevel = static_cast<float>(settings.storeLevel);

    PushConstantBeam &beam = frame.beam;
    beam.sigma = static_cast<float>(sigma);
    beam.energyScale = static_cast<float>(scale);
    beam.eyeGain = static_cast<float>(eyeGain);
    beam.tauFast = static_cast<float>(p.tauFast);
    beam.tauSlow = storage ? 0.0f : static_cast<float>(p.tauSlow);
    beam.fastFraction = static_cast<float>(p.fastFraction);
    beam.slowFraction = static_cast<float>(slowFraction);

    // Slow motion is watched like high speed footage: the beam spot is
    // brighter than a refreshed line by about 1 / time scale (its light
    // comes in a shorter time), so the fast component gain follows the time
    // scale, and the afterglow, which is what remains of the older lines,
    // is boosted.
    PushConstantCompose &compose = frame.compose;
    double fastGain = 1.0;
    double slowGain = 1.0;
    if (settings.slowMotion) {
        fastGain = settings.slowMotionFactor * settings.slowMotionSpotGain;
        if (fastGain > 1.0) {
            fastGain = 1.0;
        }
        slowGain = settings.slowMotionExposureBoost;
    }
    for (int i = 0; i < 3; i++) {
        compose.fastColor[i] = static_cast<float>(p.fastColor[i] * fastGain);
        compose.slowColor[i] = static_cast<float>(p.slowColor[i] * slowGain);
        compose.ghostColor[i] = settings.ghostColor[i];
    }
    compose.fastColor[3] = static_cast<float>(settings.exposure);
    compose.slowColor[3] = static_cast<float>(slowScale);
    compose.ghostColor[3] = static_cast<float>(settings.burnEfficiencyLoss);
    compose.tube[0] = static_cast<float>(settings.curvature);
    compose.tube[1] = static_cast<float>(flash);
    compose.tube[2] = static_cast<float>(std::fmod(realTime, 1000.0));
    compose.tube[3] = storage ? 1.0f : 0.0f;
    compose.optics[0] = static_cast<float>(settings.halation);
    compose.optics[1] = static_cast<float>(settings.faceGlow);
    compose.optics[2] = static_cast<float>(settings.storeLevel);
    compose.optics[3] = 0.0f;
}

void
CrtSimulation::describe(char *buffer, int size) const
{
    const DisplayFile *file = processor.getActiveFile();
    const double period = processor.getPassPeriod();
    char timing[96];
    if (file == nullptr) {
        snprintf(timing, sizeof(timing), "no display file");
    }
    else if (settings.displayModel == DisplayModel::STORAGE) {
        snprintf(timing, sizeof(timing), "write %.2f s, %3.0f%% written",
            file->getDuration(), 100.0 * processor.getPassProgress(simulatedTime));
    }
    else {
        snprintf(timing, sizeof(timing), "pass %.1f ms (%.0f Hz)",
            1000.0 * file->getDuration(), period > 0.0 ? 1.0 / period : 0.0);
    }
    char motion[48];
    if (settings.slowMotion) {
        snprintf(motion, sizeof(motion), " | slow motion 1/%.0f",
            1.0 / settings.slowMotionFactor);
    }
    else {
        motion[0] = '\0';
    }
    snprintf(buffer, static_cast<size_t>(size),
        "CRT simulator | %s %s | %ld strokes, %d jumps | %s | Appel %.0f ms"
        " (%d threads)%s",
        DisplayModel::name(settings.displayModel), currentPhosphor.name.c_str(),
        file != nullptr ? file->getSegments().size() : 0L,
        file != nullptr ? file->getMoveCount() : 0, timing,
        lastAppelMilliseconds, lineBuilder.getNumberOfThreads(), motion);
}

void
CrtSimulation::printUsage() const
{
    printf(
        "Keys:\n"
        "  ESC          quit\n"
        "  SPACE        erase everything (display file, phosphor, burn-in)\n"
        "  0            burn-in: as if the picture stayed on for days, then erase\n"
        "  1            slow motion on / off (watch the beam trace the display file)\n"
        "  + / -        slow motion factor x2 / x0.5\n"
        "  ENTER        send the picture again\n"
        "  T            refresh vector CRT / storage tube\n"
        "  C            next phosphor (P4, P31, P7, P1)\n"
        "  H            hidden lines (dashed) on / off\n"
        "  mouse, arrows, other letters: vitral camera controller\n");
}
