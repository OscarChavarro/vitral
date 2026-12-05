import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { DialogSession } from "vsdk/toolkit/gui/dialog/runtime/DialogSession.js";
import { WidgetDialog } from "vsdk/toolkit/gui/widget/WidgetDialog.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/dialog/runtime/DialogSessionTest.java`.
A session runs one action at a time: the completion of an action that is not
the last one begun, or of one begun before the session was closed, is
ignored. A missing draft is undefined here (null in Java).
*/
describe("DialogSessionTest", () => {
    it("given_session_when_beginningAndCompletingActions_then_ignoresStaleAndClosedOnes", () => {
        // 1. Arrange
        const dialog = new WidgetDialog();
        const session = new DialogSession(dialog);

        // Action
        const first = session.beginAction();
        const begun1 = session.beginAction();
        const busy = session.isBusy();
        const completed1 = session.completeAction(first);
        const completed2 = session.completeAction(first);
        const second = session.beginAction();
        session.close();
        const completed3 = session.completeAction(second);
        const begun2 = session.beginAction();
        session.setDraft("serviceUrl", "ws://host");

        // Assert
        expect(session.getDefinition()).toBe(dialog);
        expect(first).toBeGreaterThan(0);
        expect(begun1).toBe(-1);
        expect(busy).toBe(true);
        expect(completed1).toBe(true);
        expect(completed2).toBe(false);
        expect(second).toBeGreaterThan(first);
        expect(completed3).toBe(false);
        expect(begun2).toBe(-1);
        expect(session.isOpen()).toBe(false);
        expect(session.isBusy()).toBe(false);
        expect(session.getDraft("serviceUrl")).toBe("ws://host");
        expect(session.getDraft("missing")).toBeUndefined();
    });

    it("given_noDefinition_when_creatingASession_then_rejectsIt", () => {
        // 1. Arrange / Action / Assert
        expect(() => new DialogSession(null)).toThrow(IllegalArgumentException);
        expect(() => new DialogSession(null)).toThrow("dialog definition");
    });
});
