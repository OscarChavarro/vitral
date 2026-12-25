import type { WrlNode } from "./WrlNode.js";

/**
`ROUTE from.eventOut TO to.eventIn` (VRML 97, 4.10.2). Routes are kept so
that documents can be written back; they are never executed.
*/
export class WrlRoute {
    /// ARENA: node of the document tables; released with its `WrlDocument`
    private fromNodeRef: WrlNode;

    private fromEvent: string;

    /// ARENA: node of the document tables; released with its `WrlDocument`
    private toNodeRef: WrlNode;

    private toEvent: string;

    private line: number;

    /// ARENA: `inFromNodeRef`, `inToNodeRef`: node of the document tables; released with its `WrlDocument`
    public constructor(
        inFromNodeRef: WrlNode,
        inFromEvent: string,
        inToNodeRef: WrlNode,
        inToEvent: string,
        inLine: number,
    ) {
        this.fromNodeRef = inFromNodeRef;
        this.fromEvent = inFromEvent;
        this.toNodeRef = inToNodeRef;
        this.toEvent = inToEvent;
        this.line = inLine;
    }

    /// ARENA (return): node of the document tables; released with its `WrlDocument`
    public getFromNode(): WrlNode {
        return this.fromNodeRef;
    }

    public getFromEvent(): string {
        return this.fromEvent;
    }

    /// ARENA (return): node of the document tables; released with its `WrlDocument`
    public getToNode(): WrlNode {
        return this.toNodeRef;
    }

    public getToEvent(): string {
        return this.toEvent;
    }

    public getLine(): number {
        return this.line;
    }
}
