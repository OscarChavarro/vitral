#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinHierarchyComparison.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/GalerkinBatchedVisibility.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinDirectPotentials.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementCandidateTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/QueuedLightTransport.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/QueuedLinkEvaluator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementThreads.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWorker.h"

namespace {

const double EPSILON = 1.0e-6;

/** A room with a light, a block in the middle and enough links for several sections in the commit */
void
bindScene(GalerkinTestScene *scene, GalerkinSolver *solver, double linkError, double minimumArea) {
    scene->addRoom(0.5, 0);
    scene->addCeiling(0.35, 0.35, 0.95, 0.3, 0, 10.0 * M_PI);
    scene->addFloor(0.3, 0.3, 0.4, 0.4, 0.5, 0);
    scene->addCeiling(0.3, 0.3, 0.2, 0.4, 0.5, 0);
    scene->addRectangle(Vector3Dd(0.3, 0.3, 0.2), Vector3Dd(0.4, 0, 0), Vector3Dd(0, 0, 0.2), 0.5, 0);
    scene->groupFaces(3);
    scene->bind(solver);
    GalerkinState *state = solver->getState();
    state->setRelLinkErrorThreshold(linkError);
    state->setRelMinElemArea(minimumArea);
    state->setBasisType(GalerkinBasisType::GALERKIN_LINEAR);
    state->setClustered(1);
    state->setLazyLinking(0);
    state->setScratchFrameBufferSize(32);
}

/**
An evaluator that computes the groups with a worker of the CPU, for the order
of its calls
*/
class EvaluatorOnTheCpu final : public QueuedLinkEvaluator {
  private:
    GalerkinState *state;
    RefinementWorker *worker;
    RefinementCandidateTable groups[NUMBER_OF_SLOTS];
    int firstPairs[NUMBER_OF_SLOTS];
    long int rays[NUMBER_OF_SLOTS];
    bool busy[NUMBER_OF_SLOTS];
    int numberOfElements;
    int committedElements;

    const RefinementCandidate &candidate(int slot, int pair) const { return groups[slot].get(firstPairs[slot] + pair); }

  public:
    int numberOfGroups;
    int problems;
    bool radianceIsGiven; // What `start` is to say

    explicit EvaluatorOnTheCpu(GalerkinState *inState) :
        state(inState), worker(nullptr), numberOfElements(0), committedElements(0), numberOfGroups(0), problems(0), radianceIsGiven(true)
    {
        for ( int i = 0; i < NUMBER_OF_SLOTS; i++ ) {
            firstPairs[i] = 0;
            rays[i] = 0;
            busy[i] = false;
        }
    }

    ~EvaluatorOnTheCpu() override { delete worker; }

    void start(const LinkEvaluatorSettings &settings, bool isRadianceGiven) override {
        problems += isRadianceGiven == radianceIsGiven ? 0 : 1;
        problems += settings.getCoefficientsPerLink() == 9 && settings.hasOccluders() ? 0 : 1;
        if ( worker == nullptr ) {
            worker = new RefinementWorker(state, EPSILON);
        }
    }

    void addElements(int newNumberOfElements) override {
        problems += newNumberOfElements > numberOfElements ? 0 : 1;
        numberOfElements = newNumberOfElements;
    }

    int getNumberOfElements() const override { return numberOfElements; }

    void setElement(int number, const LinkEvaluatorElement &element) override {
        // (called by several threads)
        EXPECT_LT(number, numberOfElements);
        EXPECT_EQ(state->getElements()->getElement(number)->getArea(), element.getArea());
    }

    void setRadiance(int number, int count, const ColorRgb * /*radiance*/) override {
        EXPECT_EQ(state->getElements()->getElement(number)->isCluster() ? 2 : 3, count);
    }

    void commitElements() override { committedElements = numberOfElements; }

    void place(int slot, int numberOfPairs) override {
        problems += busy[slot] ? 1 : 0;
        firstPairs[slot] = groups[slot].append(numberOfPairs);
        numberOfGroups++;
    }

    void setPair(int slot, int pair, int receiver, int source, bool unoccluded) override {
        EXPECT_LT(receiver, committedElements);
        EXPECT_LT(source, committedElements);
        groups[slot].get(firstPairs[slot] + pair).start(receiver, source, unoccluded);
    }

    void submit(int slot) override { busy[slot] = true; }

    void wait(int slot) override {
        const long int before = worker->getStatistics().getShadowRays();
        worker->evaluateBlock(&groups[slot], firstPairs[slot], groups[slot].size());
        rays[slot] = worker->getStatistics().getShadowRays() - before;
        problems += busy[slot] ? 0 : 1;
        busy[slot] = false;
    }

    LinkEvaluation getEvaluation(int slot, int pair) const override {
        const RefinementCandidate &evaluated = candidate(slot, pair);
        const int raysOfPair = pair == 0 ? static_cast<int>(rays[slot]) : 0; // Only their sum has a use
        if ( evaluated.getOutcome() == RefinementCandidate::ACCEPTED ) {
            const Interaction *link = state->getLinks()->getLink(evaluated.getResultRow());
            return LinkEvaluation(link->getDeltaK(), evaluated.getNodesTooClose(), raysOfPair, link->getVisibility(),
                InteractionEvaluationCode::ACCURATE_ENOUGH);
        }
        const bool subdivided = evaluated.getOutcome() == RefinementCandidate::SUBDIVIDED;
        return LinkEvaluation(0.0, evaluated.getNodesTooClose(), raysOfPair, subdivided ? 255 : 0,
            subdivided ? evaluated.getSubdivision() : InteractionEvaluationCode::ACCURATE_ENOUGH);
    }

    void copyCoefficients(int slot, int pair, int count, double *coefficients) const override {
        const double *k = state->getLinks()->getLink(candidate(slot, pair).getResultRow())->getK();
        for ( int i = 0; i < count; i++ ) {
            coefficients[i] = k[i];
        }
    }
};

/**
A light transport that keeps its own links, hierarchy and radiance, as a device
does, with the arithmetic of the host
*/
class TransportOnTheCpu final : public QueuedLightTransport {
  private:
    static const int COEFFICIENTS = 3; // Linear basis

    struct Link {
        const GalerkinElement *source;
        double error;
        double coefficients[COEFFICIENTS * COEFFICIENTS];
    };

    struct Group {
        int element;
        long int firstItem;
        int numberOfItems;
        long int reorderedItem;
        int numberOfReorderedItems;
    };

    struct Light {
        ColorRgb coefficients[COEFFICIENTS];
    };

    GalerkinState *state;
    RefinementWorker *worker;
    bool started;
    bool keepsHostUpdated; // For the evaluator, which has the radiance of the host
    double epsilon;
    java::ArrayList<LightTransportElement> elements;
    java::ArrayList<int> clusterChildren;
    java::ArrayList<int> levelElements;
    java::ArrayList<int> levelEnds;
    java::ArrayList<Light> radiances;
    java::ArrayList<Light> received;
    java::ArrayList<Link> links;
    java::ArrayList<int> rowsOfGroup;
    java::ArrayList<Link> linksOfGroup;
    java::ArrayList<Group> groups;
    java::ArrayList<int> items;
    java::ArrayList<InteractionEvaluationCode> decisions;

    const GalerkinElement *hostElement(int number) const { return state->getElements()->getElement(number); }

    int basisSize(int number) const { return hostElement(number)->isCluster() ? 1 : hostElement(number)->getBasisSize(); }

    double filter(int child, int alpha, int beta) const {
        return GalerkinBasis::basisForVertexCount(state->getFaces()->getFace(hostElement(child)->getFaceIndex()).getNumberOfVertices())
            ->getRegularFilter(elements.get(child).getChildNumber(), alpha, beta);
    }

    Light push(int child, const java::ArrayList<Light> &light) const {
        Light pushed;
        const int parent = elements.get(child).getParent();
        if ( parent < 0 ) {
            return pushed;
        }
        if ( hostElement(parent)->isCluster() ) {
            pushed.coefficients[0] = light.get(parent).coefficients[0];
            return pushed;
        }
        for ( int beta = 0; beta < basisSize(child); beta++ ) {
            for ( int alpha = 0; alpha < basisSize(parent); alpha++ ) {
                const double factor = filter(child, alpha, beta);
                if ( factor < -epsilon || factor > epsilon ) {
                    pushed.coefficients[beta] = pushed.coefficients[beta].addScaled(factor, light.get(parent).coefficients[alpha]);
                }
            }
        }
        return pushed;
    }

    Light pull(int number) const {
        const LightTransportElement &element = elements.get(number);
        Light light;
        if ( hostElement(number)->isCluster() ) {
            for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
                const int child = clusterChildren.get(element.getFirstChild() + i);
                light.coefficients[0] = light.coefficients[0].addScaled(
                    elements.get(child).getAreaRatio(), radiances.get(child).coefficients[0]);
            }
        } else if ( element.getNumberOfChildren() == 0 ) {
            for ( int i = 0; i < basisSize(number); i++ ) {
                light.coefficients[i] = hostElement(number)->getRd().multiply(received.get(number).coefficients[i]);
            }
            light.coefficients[0] = light.coefficients[0].add(element.getSelfEmittedRadiance());
        } else {
            for ( int i = 0; i < 4; i++ ) {
                const int child = element.getFirstChild() + i;
                for ( int alpha = 0; alpha < basisSize(number); alpha++ ) {
                    ColorRgb sum;
                    for ( int beta = 0; beta < basisSize(child); beta++ ) {
                        const double factor = filter(child, alpha, beta);
                        if ( factor < -epsilon || factor > epsilon ) {
                            sum = sum.addScaled(factor, radiances.get(child).coefficients[beta]);
                        }
                    }
                    light.coefficients[alpha] = light.coefficients[alpha].addScaled(0.25, sum);
                }
            }
        }
        return light;
    }

  public:
    int numberOfReorderedItems;
    int problems;

    TransportOnTheCpu(GalerkinState *inState, bool inKeepsHostUpdated) :
        state(inState), worker(nullptr), started(false), keepsHostUpdated(inKeepsHostUpdated), epsilon(0.0), numberOfReorderedItems(0), problems(0) {}

    ~TransportOnTheCpu() override { delete worker; }

    void start(int coefficientsPerElement, int coefficientsPerLink, double inEpsilon) override {
        problems += coefficientsPerElement == COEFFICIENTS && coefficientsPerLink == COEFFICIENTS * COEFFICIENTS ? 0 : 1;
        problems += worker == nullptr ? 0 : 1;
        epsilon = inEpsilon;
        worker = new RefinementWorker(state, epsilon);
    }

    void setClusterChildren(const java::ArrayList<int> &children) override { clusterChildren.addAll(children); }

    void addElements(int first, int end) override {
        problems += first == elements.size() && end > first ? 0 : 1;
        for ( int i = first; i < end; i++ ) {
            elements.add(LightTransportElement());
            radiances.add(Light());
            received.add(Light());
        }
    }

    void setElement(int number, const LightTransportElement &element) override { elements.set(number, element); }

    void commitElements(bool pushesRadiance) override {
        for ( int i = 0; i < elements.size(); i++ ) {
            const LightTransportElement element = elements.get(i);
            const int parent = element.getParent();
            if ( parent < 0 || hostElement(parent)->isCluster() || elements.get(parent).getNumberOfChildren() > 0 ) {
                continue;
            }
            // The first child: the other ones follow it
            const LightTransportElement &old = elements.get(parent);
            elements.set(parent, LightTransportElement(old.getParent(), old.getChildNumber(), i, 4, old.getInverseArea(),
                old.getAreaRatio(), old.getSelfEmittedRadiance()));
            for ( int k = 0; pushesRadiance && k < 4; k++ ) {
                radiances.set(i + k, push(i + k, radiances));
            }
        }
    }

    void setLevels(const java::ArrayList<int> &newElements, const java::ArrayList<int> &ends) override {
        levelElements.clear();
        levelElements.addAll(newElements);
        levelEnds.clear();
        levelEnds.addAll(ends);
    }

    void reserveLinks(int rows) override {
        while ( links.size() < rows ) {
            links.add(Link());
        }
    }

    int getLinksPerGroup() const override { return 1000; }

    void placeLinks(int numberOfLinks) override {
        problems += numberOfLinks <= getLinksPerGroup() ? 0 : 1;
        rowsOfGroup.clear();
        linksOfGroup.clear();
        for ( int i = 0; i < numberOfLinks; i++ ) {
            rowsOfGroup.add(-1);
            linksOfGroup.add(Link());
        }
    }

    void setLink(int index, int row, const GalerkinLinkTable &table) override {
        Link link;
        link.source = hostElement(table.getSource(row));
        link.error = table.getDeltaK(row);
        for ( int i = 0; i < table.getReceiverBasisSize(row) * table.getSourceBasisSize(row); i++ ) {
            link.coefficients[i] = table.getCoefficients(row)[i];
        }
        rowsOfGroup.set(index, row);
        linksOfGroup.set(index, link);
    }

    void commitLinks() override {
        for ( long int i = 0; i < rowsOfGroup.size(); i++ ) {
            links.set(rowsOfGroup.get(i), linksOfGroup.get(i));
        }
    }

    void placeLists(int numberOfGroups, long int numberOfItems, long int newNumberOfReorderedItems) override {
        numberOfReorderedItems += static_cast<int>(newNumberOfReorderedItems);
        groups.clear();
        for ( int i = 0; i < numberOfGroups; i++ ) {
            groups.add(Group());
        }
        items.clear();
        for ( long int i = 0; i < numberOfItems + newNumberOfReorderedItems; i++ ) {
            items.add(-1);
        }
    }

    void setGroup(int group, int element, long int firstItem, int numberOfItems, long int reorderedItem,
        int numberOfReordered) override
    {
        groups.set(group, Group{element, firstItem, numberOfItems, reorderedItem, numberOfReordered});
    }

    void setItem(long int item, int linkRow) override { items.set(item, linkRow); }

    void commitLists() override {
        for ( long int i = 0; i < items.size(); i++ ) {
            problems += items.get(i) >= 0 ? 0 : 1;
        }
    }

    void evaluateLinks() override {
        decisions.clear();
        for ( long int g = 0; g < groups.size(); g++ ) {
            for ( int i = 0; i < groups.get(g).numberOfItems; i++ ) {
                Interaction *link = state->getLinks()->getLink(items.get(decisions.size()));
                problems += links.get(link->getRow()).error == link->getDeltaK() ? 0 : 1;
                RefinementCandidate root;
                root.start(link->getReceiverElement()->getNumber(), link->getSourceElement()->getNumber(), false);
                decisions.add(worker->evaluateLink(link, &root) ? root.getSubdivision() : InteractionEvaluationCode::ACCURATE_ENOUGH);
            }
        }
    }

    InteractionEvaluationCode getDecision(long int item) const override { return decisions.get(item); }

    void transport(bool usesReorderedItems) override {
        if ( !started ) {
            // The first radiance is the one of the host, by the evaluator
            for ( int i = 0; i < elements.size(); i++ ) {
                for ( int k = 0; k < basisSize(i); k++ ) {
                    radiances.get(i).coefficients[k] = hostElement(i)->getRadiance()[k];
                }
            }
            started = true;
        }
        for ( int i = 0; i < elements.size(); i++ ) {
            received.set(i, Light());
        }
        for ( long int g = 0; g < groups.size(); g++ ) {
            const Group &group = groups.get(g);
            const int reordered = usesReorderedItems ? group.numberOfReorderedItems : 0;
            const int size = basisSize(group.element);
            for ( int i = 0; i < group.numberOfItems; i++ ) {
                const Link &link = links.get(items.get((i < reordered ? group.reorderedItem : group.firstItem) + i));
                const int source = link.source->getNumber();
                for ( int beta = 0; beta < basisSize(source); beta++ ) {
                    for ( int alpha = 0; alpha < size; alpha++ ) {
                        ColorRgb &sum = received.get(group.element).coefficients[alpha];
                        sum = sum.addScaled(link.coefficients[alpha * basisSize(source) + beta], radiances.get(source).coefficients[beta]);
                    }
                }
            }
        }
        for ( long int i = 0; i < levelElements.size(); i++ ) {
            const int number = levelElements.get(i);
            Light light = push(number, received);
            for ( int k = 0; k < basisSize(number); k++ ) {
                light.coefficients[k] = light.coefficients[k].addScaled(
                    elements.get(number).getInverseArea(), received.get(number).coefficients[k]);
            }
            received.set(number, light);
        }
        problems += levelEnds.get(levelEnds.size() - 1) == levelElements.size() ? 0 : 1;
        for ( long int i = levelElements.size() - 1; i >= 0; i-- ) {
            radiances.set(levelElements.get(i), pull(levelElements.get(i)));
        }
        for ( long int i = 0; keepsHostUpdated && i < levelElements.size(); i++ ) {
            const int number = levelElements.get(i);
            copyRadiance(number, false, basisSize(number), state->getElements()->getElement(number)->getRadiance());
        }
    }

    void readRadiance() override {}

    void copyRadiance(int number, bool /*isCluster*/, int count, ColorRgb *radiance) const override {
        for ( int i = 0; i < count; i++ ) {
            radiance[i] = radiances.get(number).coefficients[i];
        }
    }

};

/** Solves with a transport of other processor, and compares with the serial solve */
void
compareTransportWithTheHost(const int threads, const bool readsEachIteration) {
    // Arrange
    GalerkinTestScene serialScene;
    GalerkinTestScene queuedScene;
    GalerkinSolver serial;
    GalerkinSolver queued;
    bindScene(&serialScene, &serial, 0.0001, 0.0003);
    bindScene(&queuedScene, &queued, 0.0001, 0.0003);
    queued.getState()->setGalerkinIterationMethod(GalerkinIterationMethod::PARALLEL_JACOBI);
    queued.getState()->setNumberOfThreads(threads);
    EvaluatorOnTheCpu evaluator(queued.getState());
    TransportOnTheCpu transport(queued.getState(), !readsEachIteration);
    queued.setLinkEvaluator(&evaluator);
    queued.setLightTransport(&transport, readsEachIteration);
    EXPECT_FALSE(queued.isSolutionOnDevice());
    serial.initialize();
    for ( int i = 0; i < 5; i++ ) {
        serial.doStep(false, EPSILON);
    }

    // Act
    queued.initialize();
    for ( int i = 0; i < 5; i++ ) {
        queued.doStep(false, EPSILON);
        evaluator.radianceIsGiven = false;
        EXPECT_EQ(!readsEachIteration, queued.isSolutionOnDevice());
    }
    queued.readSolution();

    // Assert
    EXPECT_FALSE(queued.isSolutionOnDevice());
    EXPECT_EQ(0, evaluator.problems);
    EXPECT_EQ(0, transport.problems);
    EXPECT_GT(transport.numberOfReorderedItems, 0);
    expectSameHierarchy(serial.getState(), queued.getState());
}

} // namespace

TEST(RefinementWavesTest, given_queuedTransport_when_solving_then_hierarchyLinksAndRadianceAreTheSerialOnes) {
    const int threads[2] = {1, 4};
    for ( int t = 0; t < 2; t++ ) {
        for ( int reads = 0; reads < 2; reads++ ) {
            compareTransportWithTheHost(threads[t], reads == 1);
            if ( HasFatalFailure() ) {
                FAIL() << threads[t] << " threads, reads each iteration: " << reads;
            }
        }
    }
}

TEST(RefinementWavesTest, given_queuedTransportWithoutEvaluator_when_stepping_then_isAnError) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    bindScene(&scene, &solver, 0.02, 0.02);
    TransportOnTheCpu transport(solver.getState(), true);
    solver.setLightTransport(&transport, false);
    solver.initialize();
    Logger::setWithSystemExit(false);

    // Act and assert
    EXPECT_ANY_THROW(solver.doStep(false, EPSILON));
    Logger::setWithSystemExit(true);
}

TEST(RefinementWavesTest, given_queuedEvaluator_when_refining_then_hierarchyAndLinksAreTheSerialOnes) {
    const GalerkinIterationMethod methods[2] = {GalerkinIterationMethod::JACOBI, GalerkinIterationMethod::PARALLEL_JACOBI};
    for ( int m = 0; m < 2; m++ ) {
        // Arrange: enough candidates for several groups in a wave
        GalerkinTestScene serialScene;
        GalerkinTestScene queuedScene;
        GalerkinSolver serial;
        GalerkinSolver queued;
        bindScene(&serialScene, &serial, 0.00001, 0.00003);
        bindScene(&queuedScene, &queued, 0.00001, 0.00003);
        queued.getState()->setGalerkinIterationMethod(methods[m]);
        queued.getState()->setNumberOfThreads(4);
        EvaluatorOnTheCpu evaluator(queued.getState());
        queued.setLinkEvaluator(&evaluator);
        ASSERT_TRUE(queued.canUseLinkEvaluator());
        // (one after the other: the ids of the elements come from one counter)
        serial.initialize();
        for ( int i = 0; i < 3; i++ ) {
            serial.doStep(false, EPSILON);
        }

        // Act
        queued.initialize();
        for ( int i = 0; i < 3; i++ ) {
            queued.doStep(false, EPSILON);
        }

        // Assert
        EXPECT_EQ(0, evaluator.problems);
        EXPECT_GT(evaluator.numberOfGroups, 5);
        EXPECT_EQ(serial.getState()->getShadowStatistics()->getShadowRays(),
            queued.getState()->getShadowStatistics()->getShadowRays());
        expectSameHierarchy(serial.getState(), queued.getState());
    }
}

TEST(RefinementWavesTest, given_queuedEvaluatorAndOtherIterations_when_stepping_then_isAnError) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    bindScene(&scene, &solver, 0.02, 0.02);
    solver.getState()->setGalerkinIterationMethod(GalerkinIterationMethod::GAUSS_SEIDEL);
    EvaluatorOnTheCpu evaluator(solver.getState());
    solver.setLinkEvaluator(&evaluator);
    solver.initialize();
    Logger::setWithSystemExit(false);

    // Act and assert
    EXPECT_FALSE(solver.canUseLinkEvaluator());
    EXPECT_ANY_THROW(solver.doStep(false, EPSILON));
    Logger::setWithSystemExit(true);
}

TEST(RefinementWavesTest, given_anyThreadsAndOptions_when_refining_then_hierarchyAndLinksAreTheSerialOnes) {
    const int threads[3] = {1, 2, 8};
    for ( int variant = 0; variant < 4; variant++ ) {
        for ( int t = 0; t < 3; t++ ) {
            // Arrange: isotropic, exact visibility, importance and Z-visibility
            GalerkinTestScene serialScene;
            GalerkinTestScene parallelScene;
            GalerkinSolver serial;
            GalerkinSolver parallel;
            // (the first two, with enough candidates for several sections in the commit)
            const double linkError = variant < 2 ? 0.00001 : 0.002;
            const double minimumArea = variant < 2 ? 0.00003 : 0.002;
            bindScene(&serialScene, &serial, linkError, minimumArea);
            bindScene(&parallelScene, &parallel, linkError, minimumArea);
            GalerkinDirectPotentials potentials[2];
            for ( int s = 0; s < 2; s++ ) {
                potentials[s].setNumberOfFaces(10);
                for ( int f = 0; f < 10; f++ ) {
                    potentials[s].set(f, 1.0);
                }
                potentials[s].setMaximums(1.0, 1.0);
            }
            serial.setDirectPotentials(&potentials[0]);
            parallel.setDirectPotentials(&potentials[1]);
            GalerkinState *states[2] = {serial.getState(), parallel.getState()};
            for ( int s = 0; s < 2; s++ ) {
                states[s]->setClusteringStrategy(
                    variant == 3 ? GalerkinClusteringStrategy::Z_VISIBILITY : GalerkinClusteringStrategy::ISOTROPIC);
                states[s]->setExactVisibility(variant == 1);
                states[s]->setImportanceDriven(variant == 2);
            }
            parallel.getState()->setGalerkinIterationMethod(GalerkinIterationMethod::PARALLEL_JACOBI);
            parallel.getState()->setNumberOfThreads(threads[t]);
            const int before = Interaction::getNumberOfInteractions();
            serial.initialize();
            for ( int i = 0; i < 3; i++ ) {
                serial.doStep(i == 0 && variant == 2, EPSILON);
            }
            const int links = Interaction::getNumberOfInteractions() - before;

            // Act
            parallel.initialize();
            for ( int i = 0; i < 3; i++ ) {
                parallel.doStep(i == 0 && variant == 2, EPSILON);
            }

            // Assert
            EXPECT_GT(links, variant < 2 ? 16384 : 100) << "variant " << variant;
            EXPECT_EQ(2 * links, Interaction::getNumberOfInteractions() - before);
            EXPECT_EQ(serial.getState()->getShadowStatistics()->getShadowRays(),
                parallel.getState()->getShadowStatistics()->getShadowRays());
            expectSameHierarchy(serial.getState(), parallel.getState());
            if ( HasFatalFailure() ) {
                FAIL() << "variant " << variant << " threads " << threads[t];
            }
        }
    }
}

TEST(RefinementWavesTest, given_clusters_when_computingTheirMaximum_then_isTheOneOfTheTraversal) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    bindScene(&scene, &solver, 0.02, 0.02);
    solver.initialize();
    solver.doStep(false, EPSILON);
    ClusterMaximumRadiance maximum;

    // Act
    maximum.compute(solver.getTopCluster());

    // Assert
    int clusters = 0;
    for ( int i = 0; i < solver.getState()->getElements()->size(); i++ ) {
        GalerkinElement *element = solver.getState()->getElements()->getElement(i);
        if ( element->isCluster() ) {
            const ColorRgb expected = ClusterTraversalStrategy::maxRadiance(element, solver.getState(), EPSILON);
            ASSERT_TRUE(maximum.contains(element->getNode()));
            EXPECT_TRUE(expected.getR() == maximum.get(element->getNode()).getR());
            clusters++;
        }
    }
    EXPECT_GT(clusters, 1);
    maximum.clear();
    EXPECT_FALSE(maximum.contains(0));
}

TEST(RefinementWavesTest, given_occludedPair_when_queryingInABatch_then_onlyWantedVisiblePairsAreSet) {
    // Arrange: a floor, a ceiling that faces it, and a square that hides one half
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 1, 1, 0.5, 1);
    const int occluder = scene.addFloor(0, 0, 0.5, 0.5, 0.5, 0);
    scene.addCeiling(0, 0, 0.5, 0.5, 0.5, 0);
    scene.groupFaces(2);
    GalerkinSolver solver;
    scene.bind(&solver);
    VisibilityBatch batch;
    batch.addNode(Vector3Dd(0.25, 0.25, 0));
    batch.addNode(Vector3Dd(0.75, 0.75, 0));
    batch.addNode(Vector3Dd(0.25, 0.25, 1));
    batch.addNode(Vector3Dd(0.75, 0.75, 1));
    VisibilityRequest request(0, 2, 2, 2);
    request.setExcludedFace(0, 0);
    request.setExcludedFace(2, 1);
    batch.addRequest(request);
    request.setExcludedInterval(0, occluder, occluder + 1);
    batch.addRequest(request);
    for ( int i = 0; i < 7; i++ ) {
        batch.setWanted(i);
    }
    GalerkinBatchedVisibility query(solver.getState(), EPSILON);

    // Act
    query.query(&batch);

    // Assert
    EXPECT_FALSE(batch.isVisible(0));
    EXPECT_TRUE(batch.isVisible(3));
    EXPECT_TRUE(batch.isVisible(4));
    EXPECT_FALSE(batch.isVisible(7));
    EXPECT_EQ(7, query.getStatistics().getShadowRays());
}

TEST(RefinementWavesTest, given_candidates_when_appendingOverAChunk_then_theEarlierOnesStay) {
    // Arrange
    RefinementCandidateTable table;
    table.append(1);
    table.get(0).start(3, 4, true);
    table.get(0).subdivide(InteractionEvaluationCode::SUBDIVIDE_SOURCE_CLUSTER, 5);
    table.get(0).setFirstChild(1);

    // Act
    const int first = table.append(200000);
    table.get(200000).start(7, 8, false);
    table.get(200000).accept(9);

    // Assert
    EXPECT_EQ(1, first);
    EXPECT_EQ(200001, table.size());
    EXPECT_EQ(3, table.get(0).getReceiver());
    EXPECT_TRUE(table.get(0).isUnoccluded());
    EXPECT_EQ(RefinementCandidate::SUBDIVIDED, table.get(0).getOutcome());
    EXPECT_EQ(InteractionEvaluationCode::SUBDIVIDE_SOURCE_CLUSTER, table.get(0).getSubdivision());
    EXPECT_EQ(5, table.get(0).getNumberOfChildren());
    EXPECT_EQ(RefinementCandidate::ACCEPTED, table.get(200000).getOutcome());
    EXPECT_EQ(9, table.get(200000).getResultRow());
}

TEST(RefinementWavesTest, given_blocks_when_sharingThem_then_eachIndexIsDoneOnceAndFailuresAreReported) {
    // Arrange
    RefinementThreads threads(4);
    java::AtomicLong sum(0);

    // Act
    threads.forBlocks(1000, 7, [&](int /*w*/, long int first, long int end) {
        for ( long int i = first; i < end; i++ ) {
            sum.addAndGet(i);
        }
    });
    threads.forBlocks(0, 7, [&](int /*w*/, long int /*first*/, long int /*end*/) { sum.set(-1); });

    // Assert
    EXPECT_EQ(499500, sum.get());
    Logger::setWithSystemExit(false);
    EXPECT_ANY_THROW(threads.forBlocks(100, 1, [&](int /*w*/, long int first, long int /*end*/) {
        if ( first == 50 ) {
            throw 1;
        }
    }));
    Logger::setWithSystemExit(true);
}
