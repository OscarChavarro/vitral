import { ArrayList } from "../../../../java/util/ArrayList.js";
import { Collections } from "../../../../java/util/Collections.js";
import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../../java/lang/IllegalStateException.js";

import type { Image } from "../../media/image/Image.js";
import { RasterTileArea } from "./RasterTileArea.js";
import { RasterTileGenerationStrategy } from "./RasterTileGenerationStrategy.js";

/**
Generates image sub-regions ("tiles") according to a scheduling strategy.

Current strategies:
  - `LINEAR`: creates horizontal bands.
  - `SERIAL`: creates one tile for the whole requested region.
*/
export class RasterTileGenerator {
    private readonly strategy: RasterTileGenerationStrategy;
    /// BORROW: image of the caller; must outlive this object
    private readonly imageRef: Image;
    private readonly startX: number;
    private readonly startY: number;
    private readonly width: number;
    private readonly height: number;
    private readonly numberOfThreads: number;
    private readonly tiles: ArrayList<RasterTileArea>;

    /// BORROW: `imageRef`: kept in attribute `imageRef`
    public constructor(
        strategy: RasterTileGenerationStrategy,
        imageRef: Image,
        width: number,
        height: number,
        numberOfThreads: number,
    );
    /// BORROW: `imageRef`: kept in attribute `imageRef`
    public constructor(
        strategy: RasterTileGenerationStrategy,
        imageRef: Image,
        startX: number,
        startY: number,
        width: number,
        height: number,
        numberOfThreads: number,
    );
    public constructor(
        strategy: RasterTileGenerationStrategy,
        imageRef: Image,
        a: number,
        b: number,
        c: number,
        d?: number,
        e?: number,
    ) {
        const startX: number = e === undefined ? 0 : a;
        const startY: number = e === undefined ? 0 : b;
        const width: number = e === undefined ? a : c;
        const height: number = e === undefined ? b : d!;
        const numberOfThreads: number = e === undefined ? c : e;

        if (strategy === null) {
            throw new IllegalArgumentException("strategy can not be null");
        }
        if (imageRef === null) {
            throw new IllegalArgumentException("image can not be null");
        }
        if (startX < 0 || startY < 0) {
            throw new IllegalArgumentException("origin must be >= 0");
        }
        if (width <= 0) {
            throw new IllegalArgumentException("width must be > 0");
        }
        if (height <= 0) {
            throw new IllegalArgumentException("height must be > 0");
        }
        if (startX + width > imageRef.getXSize() || startY + height > imageRef.getYSize()) {
            throw new IllegalArgumentException("requested tile area must be inside image");
        }
        if (numberOfThreads <= 0) {
            throw new IllegalArgumentException("numberOfThreads must be > 0");
        }

        this.strategy = strategy;
        this.imageRef = imageRef;
        this.startX = startX;
        this.startY = startY;
        this.width = width;
        this.height = height;
        this.numberOfThreads = numberOfThreads;
        this.tiles = Collections.unmodifiableList(this.generateTiles());
    }

    public getTiles(): ArrayList<RasterTileArea> {
        return this.tiles;
    }

    private generateTiles(): ArrayList<RasterTileArea> {
        switch (this.strategy) {
            case RasterTileGenerationStrategy.LINEAR:
                return this.generateLinearTiles();
            case RasterTileGenerationStrategy.SERIAL:
                return this.generateSerialTile();
            default:
                throw new IllegalStateException("Unsupported tile strategy: " + String(this.strategy));
        }
    }

    private generateLinearTiles(): ArrayList<RasterTileArea> {
        const out: ArrayList<RasterTileArea> = new ArrayList<RasterTileArea>();

        let workerBands: number = this.numberOfThreads;
        if (workerBands > this.height) {
            workerBands = this.height;
        }

        const baseBandHeight: number = Math.trunc(this.height / workerBands);
        const extraRows: number = this.height % workerBands;
        let y = 0;

        for (let i = 0; i < workerBands; i++) {
            const currentBandHeight: number = baseBandHeight + (i < extraRows ? 1 : 0);
            out.add(new RasterTileArea(this.imageRef, this.startX, this.startY + y, this.width, currentBandHeight));
            y += currentBandHeight;
        }

        return out;
    }

    private generateSerialTile(): ArrayList<RasterTileArea> {
        const out: ArrayList<RasterTileArea> = new ArrayList<RasterTileArea>();
        out.add(new RasterTileArea(this.imageRef, this.startX, this.startY, this.width, this.height));
        return out;
    }
}
