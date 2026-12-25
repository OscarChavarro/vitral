import type { ConcurrentLinkedQueue } from "../../../../../java/util/concurrent/ConcurrentLinkedQueue.js";
import { AtomicLong } from "../../../../../java/util/concurrent/atomic/AtomicLong.js";

import { ProgressMonitor } from "../ProgressMonitor.js";
import { ParallelProgressMonitorCommand } from "./ParallelProgressMonitorCommand.js";
import { ParallelProgressMonitorEvent } from "./ParallelProgressMonitorEvent.js";

export class ParallelProgressMonitorProducer extends ProgressMonitor {
    /// BORROW: event queue of the caller, shared with the consumer; must outlive this producer
    private readonly sharedEventQueueRef: ConcurrentLinkedQueue<ParallelProgressMonitorEvent>;
    private readonly processedElements: AtomicLong;
    private totalElements: bigint;

    /// BORROW: `sharedEventQueueRef`: kept in attribute `sharedEventQueueRef`
    public constructor(sharedEventQueueRef: ConcurrentLinkedQueue<ParallelProgressMonitorEvent>) {
        super();
        this.sharedEventQueueRef = sharedEventQueueRef;
        this.processedElements = new AtomicLong(0n);
        this.totalElements = 0n;
    }

    public init(totalElementsToProcess: bigint): void {
        this.totalElements = totalElementsToProcess;
        this.processedElements.set(0n);
        this.sharedEventQueueRef.add(
            new ParallelProgressMonitorEvent(ParallelProgressMonitorCommand.INIT, totalElementsToProcess),
        );
    }

    public finish(): void {
        this.sharedEventQueueRef.add(new ParallelProgressMonitorEvent(ParallelProgressMonitorCommand.FINISH, 0n));
    }

    public begin(): void {}

    public end(): void {}

    public update(_minimumValue: number, _maximumValue: number, _currentValue: number): void {
        this.processedElements.incrementAndGet();
        this.sharedEventQueueRef.add(
            new ParallelProgressMonitorEvent(ParallelProgressMonitorCommand.PROCESS_NEXT_ELEMENT, 0n),
        );
    }

    public getCurrentPercent(): number {
        const total: bigint = this.totalElements;
        if (total <= 0n) {
            return 0;
        }
        return (100.0 * Number(this.processedElements.get())) / Number(total);
    }
}
