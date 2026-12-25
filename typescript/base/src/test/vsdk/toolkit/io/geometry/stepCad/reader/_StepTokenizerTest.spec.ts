// Port of java/base/src/test/vsdk/toolkit/io/geometry/stepCad/reader/_StepTokenizerTest.java
import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import type { IntegerKeyHashMap } from "java/util/IntegerKeyHashMap.js";
import { _StepEntity } from "vsdk/toolkit/io/geometry/stepCad/reader/_StepEntity.js";
import { _StepTokenizer } from "vsdk/toolkit/io/geometry/stepCad/reader/_StepTokenizer.js";

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

function parse(text: string): IntegerKeyHashMap<_StepEntity> {
    return _StepTokenizer.parse(new ByteArrayInputStream(new TextEncoder().encode(text)));
}

describe("_StepTokenizerTest", () => {
    it("given_dataSection_when_parsing_then_splitsAtTopLevelOnly", () => {
        // 1. Arrange
        const text =
            "HEADER;\nFILE_NAME('x;y');\nENDSEC;\nDATA;\n" +
            "#1=NAME('a;b,(c''d)',(#2,(#3)),.T.);\n" +
            "#2=( A() B('))') );\n" +
            "garbage;\n#x=FOO(1);\n#4=BAR;\n#5 FOO(1);\n" +
            "#7 = lower ( 1.5E0 , $ ) ;\n" +
            "#6=FOO(1;\n#8=FOO(1);\n" +
            "ENDSEC;\nEND-ISO-10303-21;\n";

        // Action
        const entities = parse(text);

        // Assert
        expect(Array.from(entities.keySet()).sort()).toEqual([1, 2, 7]);
        expect(entities.get(1)!.getName()).toBe("NAME");
        expect(entities.get(1)!.getParams()).toEqual(["'a;b,(c''d)'", "(#2,(#3))", ".T."]);
        expect(entities.get(2)!.getName()).toBe(_StepEntity.COMPLEX_NAME);
        expect(entities.get(2)!.getParams()).toEqual(["( A() B('))') )"]);
        expect(entities.get(7)!.toString()).toBe("#7=LOWER[1.5E0, $]");
    });

    it("given_textsWithoutSections_when_parsing_then_throws", () => {
        // Action
        const noData = thrown(() => parse("HEADER;\nENDSEC;\n"));
        const noEnd = thrown(() => parse("DATA;\n#1=A(1);\n"));

        // Assert
        expect(noData).toBeInstanceOf(IllegalArgumentException);
        expect(noData.message).toContain("'DATA;'");
        expect(noEnd).toBeInstanceOf(IllegalArgumentException);
        expect(noEnd.message).toContain("'ENDSEC;'");
    });

    it("given_parameterTokens_when_decoding_then_givesTheirValues", () => {
        // Action / Assert
        expect(_StepTokenizer.parseRef(" #12 ")).toBe(12);
        expect(_StepTokenizer.parseDouble(" -1.5E2 ")).toBe(-150.0);
        expect(_StepTokenizer.parseAggregate(" (1, (2,3) ,'x,y') ")).toEqual(["1", "(2,3)", "'x,y'"]);
        expect(_StepTokenizer.parseAggregate("()")).toEqual([]);
        expect(_StepTokenizer.splitTopLevelParams("a,")).toEqual(["a"]);
        expect(_StepTokenizer.splitTopLevelParams(",a")).toEqual(["", "a"]);
        const notReference = thrown(() => _StepTokenizer.parseRef("12"));
        expect(notReference).toBeInstanceOf(IllegalArgumentException);
        expect(notReference.message).toContain("reference");
        expect(thrown(() => _StepTokenizer.parseRef(" "))).toBeInstanceOf(IllegalArgumentException);
        const notAggregate = thrown(() => _StepTokenizer.parseAggregate("#1"));
        expect(notAggregate).toBeInstanceOf(IllegalArgumentException);
        expect(notAggregate.message).toContain("aggregate");
        const unterminated = thrown(() => _StepTokenizer.parseAggregate("(1,(2)"));
        expect(unterminated).toBeInstanceOf(IllegalArgumentException);
        expect(unterminated.message).toContain("Unterminated");
    });
});
