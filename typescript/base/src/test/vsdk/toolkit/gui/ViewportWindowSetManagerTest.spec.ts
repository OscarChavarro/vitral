import { describe, expect, it } from "vitest";
import { ViewportWindow } from "vsdk/toolkit/gui/ViewportWindow.js";
import { ViewportWindowSetManager } from "vsdk/toolkit/gui/ViewportWindowSetManager.js";

/**
Translation of
`java/base/src/test/vsdk/toolkit/gui/ViewportWindowSetManagerTest.java`.
The layouts of one to five viewport windows over a canvas, the full
viewport mode, and the selection of a view with the pointer.
*/

const EPSILON = 1.0e-12;

function managerWithViews(n: number): ViewportWindowSetManager {
    const manager = new ViewportWindowSetManager();
    for (let i = 0; i < n; i++) {
        manager.getViews().add(new ViewportWindow());
    }
    return manager;
}

function assertRectangle(view: ViewportWindow, startX: number, startY: number, sizeX: number, sizeY: number): void {
    expect(view.getViewportStartXPercent()).toBeCloseTo(startX, 12);
    expect(view.getViewportStartYPercent()).toBeCloseTo(startY, 12);
    expect(view.getViewportSizeXPercent()).toBeCloseTo(sizeX, 12);
    expect(view.getViewportSizeYPercent()).toBeCloseTo(sizeY, 12);
}

/**
@return the sum of the areas of the active views
*/
function activeArea(manager: ViewportWindowSetManager): number {
    let area = 0;
    for (let i = 0; i < manager.getViews().size(); i++) {
        const view = manager.getViews().get(i);
        if (view.isActive()) {
            area += view.getViewportSizeXPercent() * view.getViewportSizeYPercent();
        }
    }
    return area;
}

describe("ViewportWindowSetManagerTest", () => {
    it("given_newManager_when_created_then_hasNoViewsAndNoCanvas", () => {
        // Action
        const manager = new ViewportWindowSetManager();

        // Assert
        expect(manager.getViews().isEmpty()).toBe(true);
        expect(manager.getGlobalViewportXSize()).toBe(0);
        expect(manager.getGlobalViewportYSize()).toBe(0);
        expect(manager.getViewOrderStyle()).toBe(0);
        expect(manager.getSelectedViewIndex()).toBe(0);
        expect(manager.isFullViewportScreen()).toBe(false);
    });

    it("given_twoViews_when_laidOut_then_theStyleChoosesColumnsOrRowsAndWrapsAround", () => {
        // 1. Arrange
        const manager = managerWithViews(2);
        const styles = [0, 1, 2, 3, -1];
        const columns = [true, false, true, false, false];

        for (let i = 0; i < styles.length; i++) {
            // Action
            manager.setViewOrderStyle(styles[i]!);
            manager.updateLayout();

            // Assert
            if (columns[i]!) {
                assertRectangle(manager.getViews().get(0), 0, 0, 0.5, 1);
                assertRectangle(manager.getViews().get(1), 0.5, 0, 0.5, 1);
            } else {
                assertRectangle(manager.getViews().get(0), 0, 0.5, 1, 0.5);
                assertRectangle(manager.getViews().get(1), 0, 0, 1, 0.5);
            }
        }
    });

    it("given_threeOrFourViews_when_laidOutWithEachStyle_then_theyCoverTheCanvas", () => {
        // 1. Arrange
        const counts = [3, 4];
        const styles = [6, 5];

        for (let c = 0; c < counts.length; c++) {
            const manager = managerWithViews(counts[c]!);
            for (let style = 0; style < styles[c]!; style++) {
                // Action
                manager.setViewOrderStyle(style);
                manager.updateLayout();

                // Assert
                expect(manager.countActiveViews()).toBe(counts[c]);
                expect(Math.abs(activeArea(manager) - 1.0)).toBeLessThanOrEqual(EPSILON);
            }
        }
    });

    it("given_fourViews_when_laidOutWithTheFirstStyle_then_theSecondViewIsTheLargeOne", () => {
        // 1. Arrange
        const manager = managerWithViews(4);
        manager.setViewOrderStyle(5);

        // Action
        manager.updateLayout();

        // Assert
        assertRectangle(manager.getViews().get(0), 0, 0, 1.0 / 3.0, 1.0 / 3.0);
        assertRectangle(manager.getViews().get(1), 1.0 / 3.0, 0, 2.0 / 3.0, 1);
        assertRectangle(manager.getViews().get(2), 0, 2.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0);
        assertRectangle(manager.getViews().get(3), 0, 1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0);
    });

    it("given_oneOrFiveViews_when_laidOut_then_theFirstViewCoversTheCanvas", () => {
        // 1. Arrange
        const one = managerWithViews(1);
        const five = managerWithViews(5);
        five.getViews().get(0).setViewportSizeXPercent(0.5);

        // Action
        one.updateLayout();
        five.updateLayout();

        // Assert
        assertRectangle(one.getViews().get(0), 0, 0, 1, 1);
        assertRectangle(five.getViews().get(0), 0, 0, 1, 1);
    });

    it("given_noViews_when_laidOut_then_nothingChanges", () => {
        // 1. Arrange
        const manager = new ViewportWindowSetManager();

        // Action
        manager.updateLayout();

        // Assert
        expect(manager.getSelectedViewIndex()).toBe(0);
        expect(manager.countActiveViews()).toBe(0);
    });

    it("given_severalSelectedViews_when_laidOut_then_onlyTheFirstOneStaysSelected", () => {
        // 1. Arrange
        const manager = managerWithViews(3);
        manager.getViews().get(0).setSelected(false);

        // Action
        manager.updateLayout();

        // Assert
        expect(manager.getSelectedViewIndex()).toBe(1);
        expect(manager.getViews().get(0).getSelected()).toBe(false);
        expect(manager.getViews().get(1).getSelected()).toBe(true);
        expect(manager.getViews().get(2).getSelected()).toBe(false);
    });

    it("given_noSelectedView_when_laidOut_then_theFirstOneIsSelected", () => {
        // 1. Arrange
        const manager = managerWithViews(2);
        manager.getViews().get(0).setSelected(false);
        manager.getViews().get(1).setSelected(false);
        manager.setSelectedViewIndex(1);

        // Action
        manager.updateLayout();

        // Assert
        expect(manager.getSelectedViewIndex()).toBe(0);
        expect(manager.getViews().get(0).getSelected()).toBe(true);
    });

    it("given_fullViewportMode_when_laidOut_then_onlyTheSelectedViewIsActiveAndCoversTheCanvas", () => {
        // 1. Arrange
        const manager = managerWithViews(3);
        manager.setSelectedViewIndex(2);
        manager.setFullViewportScreen(true);

        // Action
        manager.updateLayout();

        // Assert
        expect(manager.isFullViewportScreen()).toBe(true);
        expect(manager.getSelectedViewIndex()).toBe(2);
        expect(manager.countActiveViews()).toBe(1);
        expect(manager.getViews().get(2).isActive()).toBe(true);
        expect(manager.getViews().get(2).getSelected()).toBe(true);
        expect(manager.getViews().get(0).getSelected()).toBe(false);
        assertRectangle(manager.getViews().get(2), 0, 0, 1, 1);

        // Action
        manager.toogleFullViewportScreen();
        manager.updateLayout();

        // Assert
        expect(manager.isFullViewportScreen()).toBe(false);
        expect(manager.countActiveViews()).toBe(3);
        expect(manager.getSelectedViewIndex()).toBe(2);
    });

    it("given_twoColumns_when_pointingAtThem_then_findsTheViewUnderThePointer", () => {
        // 1. Arrange
        const manager = managerWithViews(2);
        manager.setGlobalViewportXSize(200);
        manager.setGlobalViewportYSize(100);
        manager.updateLayout();

        // Action
        const right = manager.getSelectedViewFromPointerPosition(150, 30, false);
        const unchangedIndex = manager.getSelectedViewIndex();
        const left = manager.getSelectedViewFromPointerPosition(20, 80, true);
        const outside = manager.getSelectedViewFromPointerPosition(300, 50, false);

        // Assert
        expect(right).toBe(manager.getViews().get(1));
        expect(unchangedIndex).toBe(0);
        expect(left).toBe(manager.getViews().get(0));
        expect(outside).toBeNull();

        // Action
        const selected = manager.getSelectedViewFromPointerPosition(150, 30, true);

        // Assert
        expect(selected).toBe(manager.getViews().get(1));
        expect(manager.getSelectedViewIndex()).toBe(1);
        expect(manager.getViews().get(0).getSelected()).toBe(false);
        expect(manager.getViews().get(1).getSelected()).toBe(true);
    });

    it("given_inactiveView_when_pointingAtIt_then_itIsNotFound", () => {
        // 1. Arrange
        const manager = managerWithViews(2);
        manager.setGlobalViewportXSize(200);
        manager.setGlobalViewportYSize(100);
        manager.updateLayout();
        manager.getViews().get(1).setActive(false);

        // Action
        const found = manager.getSelectedViewFromPointerPosition(150, 30, true);

        // Assert
        expect(found).toBeNull();
        expect(manager.getViews().get(1).getSelected()).toBe(false);
        expect(manager.countActiveViews()).toBe(1);
    });
});
