import type { OutputStream } from "../../../../../java/io/OutputStream.js";
import { Double } from "../../../../../java/lang/Double.js";
import { Float } from "../../../../../java/lang/Float.js";
import { IllegalStateException } from "../../../../../java/lang/IllegalStateException.js";
import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";

/**
Port of `vsdk.toolkit.io.geometry.stl._StlFacetEmitter`, a package-private
class of the Java module: the binary STL record layout — an eighty-byte
header, a little-endian facet count, and per facet a normal, three vertices
and a zero attribute word — written through the same `FilePersistenceElement`
little-endian helpers. Java's `getBytes(US_ASCII)` replaces each character
outside ASCII with `?`, which is spelled out here.
*/
export class _StlFacetEmitter {
    private constructor() {}

    public static writeBinaryStl(
        outputStream: OutputStream,
        name: string | null,
        facets: readonly _StlFacetEmitter.Facet[],
        scaleFactor: number,
    ): void {
        const header = new Uint8Array(80);
        const label: string = _StlFacetEmitter.buildHeader(name);
        const labelBytes = new Uint8Array(label.length);
        for (let k = 0; k < label.length; k++) {
            const code: number = label.charCodeAt(k);
            labelBytes[k] = code < 0x80 ? code : 0x3f;
        }
        const copyLength: number = Math.min(header.length, labelBytes.length);
        header.set(labelBytes.subarray(0, copyLength), 0);
        FilePersistenceElement.writeBytes(outputStream, header);
        FilePersistenceElement.writeLongLE(outputStream, facets.length);

        let i: number;
        for (i = 0; i < facets.length; i++) {
            const facet: _StlFacetEmitter.Facet = facets[i]!;
            _StlFacetEmitter.writeVector(outputStream, facet.getNormal(), 1.0, "normal", i);
            _StlFacetEmitter.writeVector(outputStream, facet.getVertex0(), scaleFactor, "vertex a", i);
            _StlFacetEmitter.writeVector(outputStream, facet.getVertex1(), scaleFactor, "vertex b", i);
            _StlFacetEmitter.writeVector(outputStream, facet.getVertex2(), scaleFactor, "vertex c", i);
            FilePersistenceElement.writeSignedShortLE(outputStream, 0);
        }
    }

    private static writeVector(
        outputStream: OutputStream,
        vector: Vector3Dd,
        scaleFactor: number,
        fieldName: string,
        facetIndex: number,
    ): void {
        _StlFacetEmitter.writeFloat(outputStream, vector.x() * scaleFactor, fieldName, facetIndex);
        _StlFacetEmitter.writeFloat(outputStream, vector.y() * scaleFactor, fieldName, facetIndex);
        _StlFacetEmitter.writeFloat(outputStream, vector.z() * scaleFactor, fieldName, facetIndex);
    }

    private static writeFloat(outputStream: OutputStream, value: number, fieldName: string, facetIndex: number): void {
        if (!Double.isFinite(value) || value < -Float.MAX_VALUE || value > Float.MAX_VALUE) {
            throw new IllegalStateException(
                "STL export rejected: facet " +
                    facetIndex +
                    " " +
                    fieldName +
                    " cannot be represented as 32-bit float (" +
                    Double.toString(value) +
                    ")",
            );
        }
        FilePersistenceElement.writeFloatLE(outputStream, Math.fround(value));
    }

    private static buildHeader(name: string | null): string {
        if (name === null || name.trim().length === 0) {
            return "Vitral STL binary";
        }
        return "Vitral STL binary: " + name.trim();
    }
}

export namespace _StlFacetEmitter {
    export class Facet {
        public constructor(
            private readonly normal: Vector3Dd,
            private readonly vertex0: Vector3Dd,
            private readonly vertex1: Vector3Dd,
            private readonly vertex2: Vector3Dd,
        ) {}

        public getNormal(): Vector3Dd {
            return this.normal;
        }

        public getVertex0(): Vector3Dd {
            return this.vertex0;
        }

        public getVertex1(): Vector3Dd {
            return this.vertex1;
        }

        public getVertex2(): Vector3Dd {
            return this.vertex2;
        }
    }
}
