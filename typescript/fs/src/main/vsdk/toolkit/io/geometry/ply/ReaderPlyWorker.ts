import { assembleReaderPlyMeshPart } from "@vitral/base/vsdk/toolkit/io/geometry/ply/ReaderPlyMeshWorker";
import { installNodeWorkerRuntime } from "../../../../../java/concurrent/NodeWorkerRuntime.js";

installNodeWorkerRuntime(assembleReaderPlyMeshPart);
