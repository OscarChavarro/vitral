#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringClusteredStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringSimpleStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/ShootingStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterCreationStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ScratchVisibilityStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"

GalerkinSolver::GalerkinSolver():
    isolationBefore(),
    state(),
    isolationAfter(),
    gatheringStrategy(nullptr),
    clusterWorld(),
    sceneWorld(),
    visibilityWorkspace(nullptr),
    noDirectPotentials()
{
}

GalerkinSolver::~GalerkinSolver() {
    if ( state.getClusteringStrategy() == GalerkinClusteringStrategy::Z_VISIBILITY ) {
        ScratchVisibilityStrategy::scratchTerminate(&state);
    }
    destroyClusters();
    deleteTopLevelElements();
    deleteGatheringStrategy();
    state.setFaces(nullptr);
    state.setGeometries(nullptr);
    state.setWorlds(nullptr, nullptr);
    state.setDirectPotentials(nullptr);
    deleteVisibilityWorkspace();
}

GalerkinState *
GalerkinSolver::getState() {
    return &state;
}

const GalerkinState *
GalerkinSolver::getState() const {
    return &state;
}

void
GalerkinSolver::setFaces(const GalerkinFaceTable *faces) {
    state.setFaces(faces);
}

const GalerkinFaceTable *
GalerkinSolver::getFaces() const {
    return state.getFaces();
}

void
GalerkinSolver::createTopLevelElement(const int faceIndex) {
    destroyTopLevelElement(faceIndex);
    state.setTopLevelElement(faceIndex, GalerkinElement::createTopLevel(&state, faceIndex));
}

void
GalerkinSolver::destroyTopLevelElement(const int faceIndex) {
    if ( faceIndex < 0 || faceIndex >= state.getNumberOfTopLevelElements() ) {
        return;
    }
    GalerkinElement *element = state.topLevelElementOrNull(faceIndex);
    if ( element != nullptr ) {
        state.setTopLevelElement(faceIndex, nullptr);
        delete element;
    }
}

/**
Deletes the top-level elements still kept in the state, with their regular
sub-elements
*/
void
GalerkinSolver::deleteTopLevelElements() {
    for ( int i = 0; i < state.getNumberOfTopLevelElements(); i++ ) {
        destroyTopLevelElement(i);
    }
}

void
GalerkinSolver::setGeometries(const GalerkinGeometryTable *geometries) {
    state.setGeometries(geometries);
}

void
GalerkinSolver::setRadiometry(const GalerkinRadiometry &radiometry) {
    state.setRadiometry(radiometry);
}

void
GalerkinSolver::setDirectPotentials(const GalerkinDirectPotentials *directPotentials) {
    if ( directPotentials == nullptr ) {
        bindNoDirectPotentials();
    } else {
        state.setDirectPotentials(directPotentials);
    }
}

/**
Binds the solver's own zero potentials, sized to the bound faces: the
refinement reads the potentials of every solve, importance-driven or not
*/
void
GalerkinSolver::bindNoDirectPotentials() {
    const GalerkinFaceTable *faces = state.getFaces();
    noDirectPotentials.setNumberOfFaces(faces != nullptr ? faces->getNumberOfFaces() : 0);
    noDirectPotentials.setMaximums(0.0, 0.0);
    state.setDirectPotentials(&noDirectPotentials);
}

void
GalerkinSolver::setVisibility(const GalerkinVisibilityQuery *visibility, GalerkinVisibilityWorkspace *serialWorkspace) {
    state.setVisibility(nullptr, nullptr);
    deleteVisibilityWorkspace();
    if ( visibility == nullptr ) {
        delete serialWorkspace;
        return;
    }
    visibilityWorkspace = serialWorkspace != nullptr ? serialWorkspace : visibility->newWorkspace();
    state.setVisibility(visibility, visibilityWorkspace);
}

void
GalerkinSolver::deleteVisibilityWorkspace() {
    if ( state.getVisibilityWorkspace() == visibilityWorkspace ) {
        state.setVisibility(nullptr, nullptr);
    }
    delete visibilityWorkspace;
    visibilityWorkspace = nullptr;
}

void
GalerkinSolver::deleteGatheringStrategy() {
    delete gatheringStrategy;
    gatheringStrategy = nullptr;
}

/**
The initial radiance of a face: its self-emitted radiance, or nothing on top
of the constant radiance of the constant radiance initialisation (Neumann et
al., "The Constant Radiosity Step", Eurographics Rendering Workshop 1995,
p. 336-344); the un-shot radiance of a shooting solve; the direct potential
of an importance-driven one
*/
void
GalerkinSolver::initializeFace(const int faceIndex) {
    GalerkinElement *element = state.topLevelElement(faceIndex);
    const bool shooting = state.getGalerkinIterationMethod() == GalerkinIterationMethod::SOUTH_WELL;
    if ( state.getUseConstantRadiance() ) {
        if ( shooting ) {
            element->getUnShotRadiance()[0] = element->getRadiance()[0].subtract(state.getConstantRadiance());
        }
    } else {
        element->getRadiance()[0] = element->getEd();
        if ( shooting ) {
            element->getUnShotRadiance()[0] = element->getRadiance()[0];
        }
    }

    if ( state.getImportanceDriven() ) {
        const double potential = state.getDirectPotentials()->get(faceIndex);
        switch ( state.getGalerkinIterationMethod() ) {
            case GalerkinIterationMethod::GAUSS_SEIDEL:
            case GalerkinIterationMethod::JACOBI:
            case GalerkinIterationMethod::PARALLEL_JACOBI:
                element->setPotential(potential);
                break;
            case GalerkinIterationMethod::SOUTH_WELL:
                element->setPotential(potential);
                element->setUnShotPotential(potential);
                break;
            default:
                Logger::reportMessage("GalerkinSolver", Logger::FATAL_ERROR, "initializeFace", "Invalid iteration method");
        }
    }
}

/**
The occluder candidates: the top-level nodes of the cluster hierarchy and of
the scene hierarchy of the geometry table
*/
void
GalerkinSolver::buildWorlds() {
    clusterWorld.clear();
    sceneWorld.clear();
    const GalerkinGeometryTable *geometries = state.getGeometries();
    if ( geometries != nullptr ) {
        for ( int i = 0; i < geometries->getClusterWorld().size(); i++ ) {
            clusterWorld.addNode(geometries->getClusterWorld().get(i));
        }
        for ( int i = 0; i < geometries->getSceneWorld().size(); i++ ) {
            sceneWorld.addNode(geometries->getSceneWorld().get(i));
        }
    }
    state.setWorlds(&clusterWorld, &sceneWorld);
}

void
GalerkinSolver::destroyClusters() {
    if ( state.getTopCluster() != nullptr ) {
        // The whole cluster hierarchy, the top cluster included (not its surface elements)
        ClusterCreationStrategy::destroyClusterHierarchy(state.getTopCluster());
        state.setTopCluster(nullptr);
    }
    state.clearClusterElements();
}

void
GalerkinSolver::initialize() {
    const GalerkinFaceTable *faces = state.getFaces();
    if ( faces == nullptr || state.getVisibility() == nullptr ) {
        Logger::reportMessage("GalerkinSolver", Logger::FATAL_ERROR, "initialize", "faces and visibility must be bound first");
        return;
    }

    if ( state.getDirectPotentials() == nullptr || state.getDirectPotentials() == &noDirectPotentials ) {
        bindNoDirectPotentials();
    }

    deleteGatheringStrategy();
    if ( state.getClustered() ) {
        gatheringStrategy = new GatheringClusteredStrategy();
    } else {
        gatheringStrategy = new GatheringSimpleStrategy();
    }

    state.setIterationNumber(0);
    state.setCpuSeconds(0.0);

    GalerkinElement::initializeBasis();
    state.prepareLinks();

    const ColorRgb &averageRadiance = state.getRadiometry().getEstimatedAverageRadiance();
    state.setConstantRadiance(averageRadiance);
    if ( state.getUseConstantRadiance() ) {
        state.setAmbientRadiance(ColorRgb(0.0, 0.0, 0.0));
    } else {
        state.setAmbientRadiance(averageRadiance);
    }

    for ( int k = 0; k < faces->getNumberOfOrderedFaces(); k++ ) {
        const int face = faces->getFaceInOrder(k);
        if ( face >= state.getNumberOfTopLevelElements() || state.topLevelElementOrNull(face) == nullptr ) {
            createTopLevelElement(face);
        }
        initializeFace(face);
    }

    destroyClusters();
    buildWorlds();
    const GalerkinGeometryTable *geometries = state.getGeometries();
    state.setTopCluster(ClusterCreationStrategy::createClusterHierarchy(
        geometries != nullptr ? geometries->getClusterRoot() : -1, &state));

    // A scratch software renderer for the operations on clusters
    if ( state.getClusteringStrategy() == GalerkinClusteringStrategy::Z_VISIBILITY ) {
        ScratchVisibilityStrategy::scratchInit(&state);
    }
}

void
GalerkinSolver::updateCpuSeconds() {
    const long long t = java::System::nanoTime();
    state.setCpuSeconds(state.getCpuSeconds() + (static_cast<double>(t - state.getLastClock()) / 1000000000.0));
    state.setLastClock(t);
}

bool
GalerkinSolver::doStep(const bool directPotentialsUpdated, const double epsilon) {
    if ( state.getIterationNumber() < 0 || gatheringStrategy == nullptr ) {
        Logger::reportMessage("GalerkinSolver", Logger::ERROR, "doStep", "solver not initialized");
        return true; // Done, don't continue!
    }

    state.setIterationNumber(state.getIterationNumber() + 1);
    state.setLastClock(java::System::nanoTime());

    bool done = true;
    switch ( state.getGalerkinIterationMethod() ) {
        case GalerkinIterationMethod::JACOBI:
        case GalerkinIterationMethod::PARALLEL_JACOBI:
        case GalerkinIterationMethod::GAUSS_SEIDEL:
            done = gatheringStrategy->doGatheringIteration(&state, directPotentialsUpdated, epsilon);
            break;
        case GalerkinIterationMethod::SOUTH_WELL:
            done = ShootingStrategy::doShootingStep(&state, directPotentialsUpdated, epsilon);
            break;
        default:
            Logger::reportMessage("GalerkinSolver", Logger::FATAL_ERROR, "doStep", "Invalid iteration method");
    }

    updateCpuSeconds();
    return done;
}

void
GalerkinSolver::terminate() {
    if ( state.getClusteringStrategy() == GalerkinClusteringStrategy::Z_VISIBILITY ) {
        ScratchVisibilityStrategy::scratchTerminate(&state);
    }
    destroyClusters();
    clusterWorld.clear();
    sceneWorld.clear();
    state.setGeometries(nullptr);
    state.setWorlds(nullptr, nullptr);
    deleteVisibilityWorkspace();
}

int
GalerkinSolver::getIterationNumber() const {
    return state.getIterationNumber();
}

double
GalerkinSolver::getCpuSeconds() const {
    return state.getCpuSeconds();
}

bool
GalerkinSolver::isRadianceChanged() const {
    return state.isRadianceChanged();
}

void
GalerkinSolver::acknowledgeRadianceChange() {
    state.setRadianceChanged(false);
}

const GalerkinElement *
GalerkinSolver::getTopLevelElement(const int faceIndex) const {
    if ( faceIndex < 0 || faceIndex >= state.getNumberOfTopLevelElements() ) {
        return nullptr;
    }
    return state.topLevelElementOrNull(faceIndex);
}

const GalerkinElement *
GalerkinSolver::getTopCluster() const {
    return state.getTopCluster();
}

ColorRgb
GalerkinSolver::getFaceRadiance(const int faceIndex) const {
    return state.topLevelElement(faceIndex)->getRadiance()[0];
}

ColorRgb
GalerkinSolver::getDisplayRadiance(const int faceIndex) const {
    const GalerkinElement *element = state.topLevelElement(faceIndex);
    if ( state.getUseAmbientRadiance() ) {
        return element->getRd().multiply(state.getAmbientRadiance()).add(element->getRadiance()[0]);
    }
    return element->getRadiance()[0];
}

ColorRgb
GalerkinSolver::radianceAt(const int faceIndex, double u, double v) const {
    if ( state.getFaces()->getFace(faceIndex).hasJacobian() ) {
        state.getFaces()->getFace(faceIndex).biLinearToUniform(&u, &v);
    }

    GalerkinElement *topLevelElement = GalerkinElement::fromFaceIndex(&state, faceIndex);
    const GalerkinElement *leaf = topLevelElement->regularLeafAtPoint(&u, &v);
    const ColorRgb radiance = GalerkinBasis::radianceAtPoint(leaf, leaf->getRadiance(), u, v);

    if ( state.getUseAmbientRadiance() ) {
        const ColorRgb &reflectivity = topLevelElement->getRd();
        const ColorRgb &ambient = state.getAmbientRadiance();
        return ColorRgb(radiance.getR() + reflectivity.getR() * ambient.getR(),
                        radiance.getG() + reflectivity.getG() * ambient.getG(),
                        radiance.getB() + reflectivity.getB() * ambient.getB());
    }
    return radiance;
}
