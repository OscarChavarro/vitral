import { describe, expect, it, vi } from "vitest";
import { CommandPreview } from "./CommandPreview";
import type { CheckAnswer, InteriorCommand } from "./InteriorTypes";

describe("CommandPreview", () => {
    it("asks only for the last command while an answer is on its way", async () => {
        const asked: unknown[] = [];
        const pending: (() => void)[] = [];
        const check = (command: InteriorCommand): Promise<CheckAnswer> => {
            asked.push(command["value"]);
            const result = { revision: 1, added: [], updated: [], removed: [], settings: false, notices: ["Near"] };
            return new Promise((resolve) => pending.push(() => resolve({ result, outlines: [] })));
        };
        const changed = vi.fn();
        const preview = new CommandPreview(check, changed);
        [1, 2, 3, 4].forEach((value) => preview.show({ command: "room_add", value }, []));
        expect(asked).toEqual([1]);
        pending[0]();
        await vi.waitFor(() => expect(asked).toEqual([1, 4]));
        pending[1]();
        await vi.waitFor(() => expect(preview.getMessage()).toBe("Near"));
        preview.clear();
        expect(preview.getMessage()).toBeNull();
        expect(asked).toEqual([1, 4]);
    });
});
