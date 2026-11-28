import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { File } from "../../../java/io/File.js";

export class FileLocator {
    private searchPaths: ArrayList<string>;

    public constructor() {
        this.searchPaths = new ArrayList<string>();
    }

    public clearSearchPaths(): void {
        this.searchPaths.clear();
    }

    public addSearchPath(path: string): void {
        this.searchPaths.add(path);
    }

    public getSearchPaths(): ArrayList<string> {
        return this.searchPaths;
    }

    public locate(filename: string): File | null {
        let candidate = new File(filename);
        if (candidate.canRead()) {
            return candidate;
        }

        for (let i = 0; i < this.searchPaths.size(); i++) {
            candidate = new File(this.searchPaths.get(i) + File.separator + filename);
            if (candidate.canRead()) {
                return candidate;
            }
        }
        return null;
    }
}
