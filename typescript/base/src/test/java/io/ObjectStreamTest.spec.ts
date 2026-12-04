import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { IOException } from "java/io/IOException.js";
import { ObjectInputStream } from "java/io/ObjectInputStream.js";
import { ObjectOutputStream } from "java/io/ObjectOutputStream.js";

describe("ObjectStreamTest", () => {
    it("reads objects in the same order they were written", () => {
        // 1. Arrange
        const bytes = new ByteArrayOutputStream();
        const writer = new ObjectOutputStream(bytes);
        writer.writeObject({ id: 0x1000_0000_0000_0000n, name: "first\nitem" });
        writer.writeObject(["second"]);

        const reader = new ObjectInputStream(new ByteArrayInputStream(bytes.toByteArray()));

        // Action
        const firstObject = reader.readObject();
        const secondObject = reader.readObject();

        // Assert
        expect(firstObject).toEqual({ id: 0x1000_0000_0000_0000n, name: "first\nitem" });
        expect(secondObject).toEqual(["second"]);

        // Action / Assert
        expect(() => reader.readObject()).toThrow(IOException);
    });

    it("reads a single record written without the delimiting newline", () => {
        // 1. Arrange
        const legacy = new TextEncoder().encode('{"id":{"$vitralBigInt":"42"}}');

        // Action
        const object = new ObjectInputStream(new ByteArrayInputStream(legacy)).readObject();

        // Assert
        expect(object).toEqual({ id: 42n });
    });
});
