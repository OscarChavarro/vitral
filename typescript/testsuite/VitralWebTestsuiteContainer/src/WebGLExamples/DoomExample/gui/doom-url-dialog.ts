import {
  ChangeDetectionStrategy,
  Component,
  EventEmitter,
  Input,
  Output,
  signal,
} from '@angular/core';

/**
 * What the user chooses before `DoomExample` starts: the C++ command line
 * `DoomExample [file.wad] [--map name] [--sky flat] [--sky-texture name]`.
 */
export interface DoomSelection {
  readonly wadUrl: string;
  readonly mapName: string;
  readonly skyFlat: string;
  readonly skyTexture: string;
}

/**
 * The browser's place for the command line of the C++ `DoomExample`.
 *
 * Without a file, the C++ program reads `ASSETS_PATH + "etc/wad/doom.wad"`,
 * with `ASSETS_PATH` `../../../../`; a browser has no `etc` directory beside
 * the program, and the WAD is a URL served from `public/etc`, which this
 * dialog asks for, reached by right-clicking `DoomExample` in the explorer
 * tree. VITRAL has no WAD files: copy yours to `etc/wad` (doom.wad, or
 * freedoom1.wad of Freedoom). The options of the command line are its other
 * fields: the first map to show (empty for the first map of the file), the
 * flat of the ceilings of the sky (F_SKY1 by default; Hexen: F_SKY, Strife:
 * F_SKY001) and the sky texture of every map (empty for the one of the engine
 * for each map; Strife: SKYMNT02).
 */
@Component({
  selector: 'app-doom-url-dialog',
  templateUrl: './doom-url-dialog.html',
  styleUrl: './doom-url-dialog.css',
  changeDetection: ChangeDetectionStrategy.OnPush,
})
export class DoomUrlDialog {
  /** `ASSETS_PATH + "etc/wad/doom.wad"`, as the container serves it. */
  protected static readonly DEFAULT_WAD_URL = '/etc/wad/doom.wad';

  /** The flat of the sky of the Doom engine, without `--sky`. */
  protected static readonly DEFAULT_SKY_FLAT = 'F_SKY1';

  protected readonly wadUrl = signal<string>(DoomUrlDialog.DEFAULT_WAD_URL);
  protected readonly mapName = signal<string>('');
  protected readonly skyFlat = signal<string>(DoomUrlDialog.DEFAULT_SKY_FLAT);
  protected readonly skyTexture = signal<string>('');

  @Input()
  set initialWadUrl(value: string | null) {
    this.wadUrl.set(value ?? DoomUrlDialog.DEFAULT_WAD_URL);
  }

  @Input()
  set initialMapName(value: string | null) {
    this.mapName.set(value ?? '');
  }

  @Input()
  set initialSkyFlat(value: string | null) {
    this.skyFlat.set(value ?? DoomUrlDialog.DEFAULT_SKY_FLAT);
  }

  @Input()
  set initialSkyTexture(value: string | null) {
    this.skyTexture.set(value ?? '');
  }

  @Output()
  readonly accept = new EventEmitter<DoomSelection>();

  @Output()
  readonly cancel = new EventEmitter<void>();

  protected onWadUrlInput(event: Event): void {
    this.wadUrl.set((event.target as HTMLInputElement).value);
  }

  protected onMapNameInput(event: Event): void {
    this.mapName.set((event.target as HTMLInputElement).value);
  }

  protected onSkyFlatInput(event: Event): void {
    this.skyFlat.set((event.target as HTMLInputElement).value);
  }

  protected onSkyTextureInput(event: Event): void {
    this.skyTexture.set((event.target as HTMLInputElement).value);
  }

  protected onSubmit(event: Event): void {
    event.preventDefault();
    const wadUrl = this.wadUrl().trim();
    if (wadUrl.length === 0) {
      return;
    }
    const skyFlat = this.skyFlat().trim();
    this.accept.emit({
      wadUrl,
      mapName: this.mapName().trim(),
      skyFlat: skyFlat.length === 0 ? DoomUrlDialog.DEFAULT_SKY_FLAT : skyFlat,
      skyTexture: this.skyTexture().trim(),
    });
  }

  protected onCancel(): void {
    this.cancel.emit();
  }

  protected onKeyDown(event: KeyboardEvent): void {
    if (event.key === 'Escape') {
      event.preventDefault();
      event.stopPropagation();
      this.cancel.emit();
    }
  }
}
