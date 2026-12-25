import {
  AfterViewInit,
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
import {
  HttpRangeByteSource,
  KeyEvent,
  MouseEvent as VitralMouseEvent,
  WebPersistenceElement,
} from '@vitral/base';
import { WebSystem } from '@vitral/webgl';
import { DoomMapViewer } from '@vitral/webgl/viewers/doom/DoomMapViewer';
import { attachWebGLContextRecovery } from '../_shared/webgl-context-recovery';

/**
 * TypeScript/WebGL port of `cpp/testsuite/OpenGL4Examples/DoomExample`, a
 * window that shows the maps of a WAD file with `DoomMapViewer`.
 *
 * The C++ command line, `DoomExample [file.wad] [--map name] [--sky flat]
 * [--sky-texture name]`, is the dialog reached by right-clicking
 * `DoomExample` in the explorer tree: the WAD is named by URL (by default
 * `/etc/wad/doom.wad`; VITRAL has no WAD files: copy yours to `etc/wad`,
 * doom.wad, or freedoom1.wad of Freedoom), and the map, the flat of the sky
 * (F_SKY1) and the sky texture are its other fields.
 *
 * The player walks on the map, without a game: no weapon, no doors that open,
 * no exits; it goes through the lines with a sector behind them (the doors),
 * and only the one sided walls stop it. Page Down and Page Up change the map,
 * going round; Shift-2 and Shift-1 go to the next and the previous map, and
 * stop at the last and the first one. The function keys change the
 * configuration of the renderer (F8 or T: textures); Escape ends it. Tab goes
 * to the free camera over the map, where a yellow arrow shows where the player
 * is and where it looks.
 *
 * The C++ GLFW loop draws a frame at least each tic of the engine while the
 * viewer is animated (`FRAMES_PER_SECOND`, twice the tics), and waits for
 * the events otherwise; here the animation frames of the browser do. The
 * title of the window is an overlay, and an error is reported in the status
 * overlay, where C++ ends the process.
 */
@Component({
  selector: 'app-doom-example',
  templateUrl: './doom-example.html',
  styleUrl: './doom-example.css',
  changeDetection: ChangeDetectionStrategy.OnPush,
})
export class DoomExample implements AfterViewInit, OnChanges, OnDestroy {
  @ViewChild('canvas', { static: true })
  private readonly canvasRef!: ElementRef<HTMLCanvasElement>;

  @Input({ required: true })
  wadUrl: string | null = null;

  @Input()
  mapName = '';

  @Input()
  skyFlat = 'F_SKY1';

  @Input()
  skyTexture = '';

  @Output()
  readonly deactivate = new EventEmitter<void>();

  protected readonly statusMessage = signal<string | null>(null);
  protected readonly title = signal<string | null>(null);

  private gl: WebGL2RenderingContext | null = null;
  private viewer: DoomMapViewer | null = null;
  private loadedKey: string | null = null;
  private prepared: Promise<void> | null = null;
  private detachContextRecovery: (() => void) | null = null;
  private resizeObserver: ResizeObserver | null = null;
  private animationFrame: number | null = null;
  private rendering = false;
  private repaintRequested = false;
  private destroyed = false;

  ngAfterViewInit(): void {
    try {
      const canvas = this.canvasRef.nativeElement;
      const gl = canvas.getContext('webgl2', { antialias: true });
      if (!gl) {
        throw new Error('This example requires WebGL2 support.');
      }
      this.gl = gl;
      this.detachContextRecovery = attachWebGLContextRecovery(
        canvas,
        () => {
          this.prepared = null;
          return this.prepareGlResources();
        },
        () => this.draw(),
        (error: unknown) => this.report(error),
      );
      this.resizeObserver = new ResizeObserver(() => this.draw());
      this.resizeObserver.observe(canvas);
      setTimeout(() => canvas.focus({ preventScroll: true }));
      void this.load();
    } catch (error) {
      this.report(error);
    }
  }

  ngOnChanges(): void {
    if (this.gl !== null) {
      void this.load();
    }
  }

  ngOnDestroy(): void {
    this.destroyed = true;
    if (this.animationFrame !== null) {
      cancelAnimationFrame(this.animationFrame);
      this.animationFrame = null;
    }
    this.detachContextRecovery?.();
    this.detachContextRecovery = null;
    this.resizeObserver?.disconnect();
    this.viewer?.dispose(this.gl);
    this.viewer = null;
    this.gl = null;
  }

  /** Opens the WAD of the inputs and shows its first map (or the one named) */
  private async load(): Promise<void> {
    if (this.wadUrl === null) {
      return;
    }
    const wadUrl = this.wadUrl;
    const key = [wadUrl, this.mapName, this.skyFlat, this.skyTexture].join('\n');
    if (key === this.loadedKey) {
      return;
    }
    this.loadedKey = key;
    try {
      this.statusMessage.set('Loading ' + wadUrl + ' ...');
      await this.prepareGlResources();
      const wad = await WebPersistenceElement.open(new HttpRangeByteSource(wadUrl));
      const viewer = new DoomMapViewer(wadUrl, wad, this.mapName, this.skyFlat, this.skyTexture);
      if (this.destroyed) {
        viewer.dispose(null);
        return;
      }
      this.viewer?.dispose(this.gl);
      this.viewer = viewer;
      this.statusMessage.set(null);
      this.title.set(viewer.getTitle());
      this.draw();
    } catch (error) {
      console.error(error);
      this.statusMessage.set(
        'Input/Output error: ' +
          (error instanceof Error ? error.message : String(error)) +
          '. VITRAL has no WAD files: copy yours to etc/wad',
      );
    }
  }

  private prepareGlResources(): Promise<void> {
    const gl = this.gl;
    if (gl === null) {
      return Promise.resolve();
    }
    if (this.prepared === null) {
      this.prepared = DoomMapViewer.prepare(gl);
    }
    return this.prepared;
  }

  private report(error: unknown): void {
    this.statusMessage.set(error instanceof Error ? error.message : 'WebGL Doom example failed');
  }

  protected onKeyDown(event: KeyboardEvent): void {
    const keyEvent: KeyEvent = WebSystem.toVitralKeyEvent(event);
    if (keyEvent.getKeycode() === KeyEvent.KEY_ESC) {
      event.preventDefault();
      event.stopPropagation();
      this.deactivate.emit();
      return;
    }
    if (this.viewer === null || event.ctrlKey || event.metaKey) {
      return;
    }
    event.preventDefault();
    try {
      this.viewer.keyPressed(keyEvent);
    } catch (error) {
      console.error(
        'Input/Output error: ' + (error instanceof Error ? error.message : String(error)),
      );
    }
    this.title.set(this.viewer.getTitle());
    this.draw();
  }

  protected onKeyUp(event: KeyboardEvent): void {
    if (this.viewer === null) {
      return;
    }
    this.viewer.keyReleased(WebSystem.toVitralKeyEvent(event));
    this.draw();
  }

  protected onPointerDown(event: PointerEvent): void {
    const canvas = this.canvasRef.nativeElement;
    canvas.focus({ preventScroll: true });
    canvas.setPointerCapture(event.pointerId);
    this.viewer?.mousePressed(WebSystem.toVitralMouseEvent(event, canvas));
    this.draw();
  }

  protected onPointerMove(event: PointerEvent): void {
    if (this.viewer === null) {
      return;
    }
    const vitralEvent: VitralMouseEvent = WebSystem.toVitralMouseEvent(
      event,
      this.canvasRef.nativeElement,
    );
    if (event.buttons !== 0) {
      this.viewer.mouseDragged(vitralEvent);
    } else {
      this.viewer.mouseMoved(vitralEvent);
    }
    this.draw();
  }

  protected onPointerUp(event: PointerEvent): void {
    const canvas = this.canvasRef.nativeElement;
    if (this.viewer !== null) {
      const vitralEvent = WebSystem.toVitralMouseEvent(event, canvas);
      this.viewer.mouseReleased(vitralEvent);
      this.viewer.mouseClicked(vitralEvent);
    }
    if (canvas.hasPointerCapture(event.pointerId)) {
      canvas.releasePointerCapture(event.pointerId);
    }
    this.draw();
  }

  protected onWheel(event: WheelEvent): void {
    event.preventDefault();
    this.viewer?.mouseWheelMoved(WebSystem.toVitralWheelEvent(event, this.canvasRef.nativeElement));
    this.draw();
  }

  /** Asks for a frame; while the viewer is animated, the frames go on */
  private draw(): void {
    this.repaintRequested = true;
    if (this.rendering) {
      return;
    }
    void this.renderLoop().catch((error: unknown) => this.report(error));
  }

  private async renderLoop(): Promise<void> {
    this.rendering = true;
    try {
      while (this.repaintRequested) {
        this.repaintRequested = false;
        await this.drawFrame();
      }
    } finally {
      this.rendering = false;
    }
    if (
      this.viewer !== null &&
      this.viewer.isAnimated() &&
      this.animationFrame === null &&
      !this.destroyed
    ) {
      this.animationFrame = requestAnimationFrame(() => {
        this.animationFrame = null;
        this.draw();
      });
    }
  }

  private async drawFrame(): Promise<void> {
    const gl = this.gl;
    const viewer = this.viewer;
    if (gl === null || viewer === null || gl.isContextLost()) {
      return;
    }
    const canvas = this.canvasRef.nativeElement;
    const width = Math.max(1, Math.floor(canvas.clientWidth * window.devicePixelRatio));
    const height = Math.max(1, Math.floor(canvas.clientHeight * window.devicePixelRatio));
    if (canvas.width !== width || canvas.height !== height) {
      canvas.width = width;
      canvas.height = height;
    }
    viewer.reshape(gl, width, height);
    if (viewer.isAnimated()) {
      viewer.tick(performance.now() / 1000.0);
    }
    await viewer.display(gl);
  }
}
