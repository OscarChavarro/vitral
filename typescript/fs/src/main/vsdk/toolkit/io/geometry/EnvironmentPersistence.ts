/*
Deep module specifiers rather than the `@vitral/base` barrel: this module is on
the import path of the raytracing worker thread, and the barrel makes every
worker compile the whole library (measured: 19.7 s versus 1.3 s to boot 72
workers on a 72-core host).
*/
// VSDK Classes
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { File } from "../../../../java/io/File.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { ReaderObj } from "./obj/ReaderObj.js";
import { Reader3ds } from "./max3ds/Reader3ds.js";
import { ReaderAse } from "./ReaderAse.js";
import { ReaderBinNeedForSpeed } from "./ReaderBinNeedForSpeed.js";
import { ReaderGts } from "./gts/ReaderGts.js";
import { ReaderPly } from "./ply/ReaderPly.js";
import { ReaderVtk } from "./vtk/ReaderVtk.js";
import { WrlFileResourceProvider } from "./vrml/WrlFileResourceProvider.js";
import { GzipPersistenceElement } from "../GzipPersistenceElement.js";
import { EOFException } from "@vitral/base/java/io/EOFException";
import { IOException } from "@vitral/base/java/io/IOException";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import { PersistenceWrl } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/PersistenceWrl";
import type { WrlDiagnostic } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlDiagnostic";

/**
Format dispatcher for scene import, as in the Java original.

The asynchronous entry point also reads PLY and waits for its mesh workers.
The synchronous entry point serves callers that parse OBJ inline.
*/
export class EnvironmentPersistence extends FilePersistenceElement {
    /**
    Sends a warning to `messages`, or to the log when there is no list.
    */
    private static reportWarning(messages: ArrayList<string> | null, text: string): void {
        if (messages !== null) {
            messages.add(text);
            return;
        }
        Logger.reportMessage("EnvironmentPersistence", Logger.WARNING, "importEnvironment", text);
    }

    /**
    @return the element of a VRML file to read: the file, or the bytes it
    inflates to when it is gzip-compressed
    @throws IOException when it cannot be read, or is compressed and
    cannot be inflated
    */
    private static openWrl(path: string): PersistenceElement {
        let file: FilePersistenceElement;
        try {
            file = FilePersistenceElement.open(new File(path), "read");
        } catch (caught) {
            if (caught instanceof IOException) {
                throw new IOException('VRML file "' + path + '" cannot be read');
            }
            throw caught;
        }
        if (!GzipPersistenceElement.startsWithGzipMagic(file)) {
            return file;
        }
        // Inflated whole before reading, so a corrupt stream is found before
        // anything is added to the scene
        const gzip = GzipPersistenceElement.of(file)!;
        const inflated = new ByteArrayOutputStream();
        try {
            while (true) {
                inflated.write(gzip.readUInt8());
            }
        } catch (caught) {
            if (!(caught instanceof EOFException)) {
                throw caught;
            }
            // The end of the inflated bytes
        }
        const problem = gzip.getProblem();
        gzip.close();
        if (problem.length > 0) {
            throw new IOException(path + ": " + problem);
        }
        return FilePersistenceElement.ofBytes(inflated.toByteArray());
    }

    /**
    Reads a VRML 97 file (plain or gzip-compressed), with the files and
    images it names from the local file system.
    @throws IOException when it cannot be read or has an error, with the
    first error and its line; nothing is added to the scene then
    */
    private static importWrl(sceneFile: File, scene: SimpleScene, messages: ArrayList<string> | null): void {
        const path = sceneFile.getAbsolutePath().toString();
        const source = EnvironmentPersistence.openWrl(path);
        const provider = new WrlFileResourceProvider();
        const diagnostics = new ArrayList<WrlDiagnostic>();
        let read: boolean;
        try {
            read = PersistenceWrl.importEnvironment(source, path, provider, scene, diagnostics);
        } finally {
            source.close();
        }
        for (let i = 0; i < diagnostics.size(); i++) {
            const diagnostic = diagnostics.get(i);
            if (!read && diagnostic.isError()) {
                throw new IOException(sceneFile.getName().toString() + ": " + diagnostic.toString());
            }
        }
        for (let i = 0; i < diagnostics.size(); i++) {
            EnvironmentPersistence.reportWarning(
                messages,
                sceneFile.getName().toString() + ": " + diagnostics.get(i).toString(),
            );
        }
    }

    /**
    Adds the contents of a scene file to `inoutScene`, by its extension:
    obj, 3ds, gts, ply, ase, vtk, bin, and VRML 97 (`.wrl`, and `.wrl.gz`
    or `.wrz` compressed with gzip; a `.wrl` compressed with gzip is read
    too). Without `messages` (Java's overload without them) the warnings go
    to the log.
    @param messages when not null, receives the warnings of the reading,
    one per text (VRML: each with its line); when null, they go to the log
    @throws IOException when a VRML file can not be read or has an error;
    the scene is then left as it was
    */
    public static importEnvironment(
        inSceneFileFd: File,
        inoutScene: SimpleScene,
        messages: ArrayList<string> | null = null,
    ): void {
        const type = EnvironmentPersistence.extractExtensionFromFile(inSceneFileFd).toLowerCase();

        if (type === "obj") {
            ReaderObj.importEnvironment(inSceneFileFd, inoutScene);
        } else if (type === "3ds") {
            const pathname = inSceneFileFd.getParentFile()!.getAbsolutePath().toString();
            const sourcename = inSceneFileFd.getName().toString();
            const source = FilePersistenceElement.open(inSceneFileFd);
            try {
                Reader3ds.importEnvironment(source, pathname, sourcename, inoutScene);
            } finally {
                source.close();
            }
        } else if (type === "gts") {
            ReaderGts.importEnvironment(inSceneFileFd, inoutScene);
        } else if (type === "ase") {
            ReaderAse.importEnvironment(inSceneFileFd, inoutScene);
        } else if (
            type === "wrl" ||
            type === "wrz" ||
            (type === "gz" && inSceneFileFd.getName().toString().toLowerCase().endsWith(".wrl.gz"))
        ) {
            EnvironmentPersistence.importWrl(inSceneFileFd, inoutScene, messages);
        } else if (type === "vtk") {
            ReaderVtk.importEnvironment(inSceneFileFd, inoutScene);
        } else if (type === "bin") {
            ReaderBinNeedForSpeed.importEnvironment(inSceneFileFd, inoutScene);
        } else {
            EnvironmentPersistence.reportWarning(
                messages,
                inSceneFileFd.getName().toString() + ": unsupported scene extension",
            );
        }
    }

    public static async importEnvironmentAsync(
        file: File,
        scene: SimpleScene,
        signal?: AbortSignal,
        messages: ArrayList<string> | null = null,
    ): Promise<void> {
        const type = EnvironmentPersistence.extractExtensionFromFile(file).toLowerCase();
        if (type === "ply") {
            await ReaderPly.importEnvironment(file, scene, signal);
        } else {
            EnvironmentPersistence.importEnvironment(file, scene, messages);
        }
    }
}
