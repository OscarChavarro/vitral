import {
  ChangeDetectionStrategy,
  Component,
  ElementRef,
  EventEmitter,
  Input,
  OnChanges,
  OnDestroy,
  Output,
  ViewChild,
  signal,
} from '@angular/core';
import { HttpRangeByteSource, WebPersistenceElement, type PersistenceElement } from '@vitral/base';
import { AssetViewerRegistry, type AssetViewer, type CompanionResolver } from '@vitral/webgl';

/**
 * TypeScript/WebGL port of `java/testsuite/Jogl4Examples/MD2Example`
 * (`Md2MeshExample`), as a host of the MD2 asset viewer of `@vitral/webgl`.
 *
 * The viewer (`Md2AssetViewer`, loaded on demand through
 * `AssetViewerRegistry`) holds what the Java program does: the model, the
 * camera, the lights, the HUD, the animations and the keyboard and mouse
 * bindings. It is independent of Angular, and other applications host it the
 * same way. This component only gives it what the container knows:
 *
 *   - the model, named by URL in the dialog reached by right-clicking
 *     `MD2Example` in the explorer tree, read through a
 *     `WebPersistenceElement` over an `HttpRangeByteSource`;
 *   - the skin, the texture URL of the same dialog (an empty one means no
 *     skin), or, when none is given, the files next to the model that the
 *     viewer asks for;
 *   - Java's `System.exit(0)` on the escape key, which becomes the
 *     `deactivate` output that returns the container to its explorer.
 *
 * A failed read is reported in the status overlay and the module stays up,
 * where Java ends the process.
 */
@Component({
  selector: 'app-md2-example',
  templateUrl: './md2-example.html',
  styleUrl: './md2-example.css',
  changeDetection: ChangeDetectionStrategy.OnPush,
})
export class MD2Example implements OnChanges, OnDestroy {
  @ViewChild('host', { static: true })
  private readonly hostRef!: ElementRef<HTMLDivElement>;

  @Input({ required: true })
  md2Url: string | null = null;

  @Input()
  textureUrl: string | null = null;

  @Output()
  readonly deactivate = new EventEmitter<void>();

  protected readonly statusMessage = signal<string | null>(null);

  private viewer: Promise<AssetViewer> | null = null;
  private loadedKey: string | null = null;
  private loading: AbortController | null = null;
  private destroyed = false;

  async ngOnChanges(): Promise<void> {
    if (this.md2Url === null) {
      return;
    }
    const md2Url = this.md2Url;
    const textureUrl = this.textureUrl;
    const key = md2Url + '\n' + (textureUrl ?? '');
    if (key === this.loadedKey) {
      return;
    }
    this.loadedKey = key;
    this.loading?.abort();
    const loading = new AbortController();
    this.loading = loading;

    let primary: PersistenceElement | null = null;
    try {
      const viewer = await this.getViewer();
      this.statusMessage.set('Loading ' + md2Url + ' ...');
      primary = await WebPersistenceElement.open(new HttpRangeByteSource(md2Url));
      await viewer.load({
        primary,
        primaryName: MD2Example.fileNameOf(md2Url),
        companions: MD2Example.urlCompanions(md2Url, textureUrl),
        signal: loading.signal,
        reportStatus: (message) => this.statusMessage.set(message),
      });
    } catch (error) {
      console.error(error);
      this.statusMessage.set(
        'Failed to read "' +
          md2Url +
          '": ' +
          (error instanceof Error ? error.message : String(error)),
      );
    } finally {
      primary?.close();
    }
  }

  ngOnDestroy(): void {
    this.destroyed = true;
    this.loading?.abort();
    void this.viewer?.then((viewer) => viewer.dispose());
    this.viewer = null;
  }

  protected onKeyDown(event: KeyboardEvent): void {
    if (event.key === 'Escape') {
      event.preventDefault();
      event.stopPropagation();
      this.deactivate.emit();
    }
  }

  /** Loads the viewer's chunk and mounts it, once. */
  private getViewer(): Promise<AssetViewer> {
    if (this.viewer === null) {
      this.viewer = (async () => {
        const module = await AssetViewerRegistry.load('md2');
        const viewer = module.create();
        await viewer.attach(this.hostRef.nativeElement);
        if (this.destroyed) {
          viewer.dispose();
        }
        return viewer;
      })();
    }
    return this.viewer;
  }

  private static fileNameOf(url: string): string {
    const path = url.split(/[?#]/)[0] ?? url;
    return path.substring(path.lastIndexOf('/') + 1);
  }

  /**
   * Companions named by URL: the texture URL of the dialog for the skin, or,
   * when none was given, each candidate next to the model, in order.
   */
  private static urlCompanions(md2Url: string, textureUrl: string | null): CompanionResolver {
    return {
      open: async (role, candidates) => {
        if (role === 'skin' && textureUrl !== null) {
          return textureUrl.length === 0
            ? null
            : WebPersistenceElement.open(new HttpRangeByteSource(textureUrl));
        }
        const base = new URL(md2Url, document.baseURI);
        for (const candidate of candidates) {
          try {
            return await WebPersistenceElement.open(
              new HttpRangeByteSource(new URL(candidate, base).href),
            );
          } catch {
            // Not found: try the next candidate
          }
        }
        return null;
      },
    };
  }
}
