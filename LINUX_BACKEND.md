# am-ui on Linux

## Goal

Run **am-ide** on Linux as a real desktop application — open a workspace,
edit files with the existing text editor, drive the JS extension panel and
the sprite-pixler tab, use git sidebar / aminet client / ChatGPT panel,
quit cleanly. Same .aml sources, same forms, same extensions; only the
native backend differs.

The "without too many Linux packages" constraint is real but not absolute.
The yardstick: a developer should be able to **`apt install <one package>`**
(plus a font package the distro probably already has) and be done. Anything
more than that pushes us toward a private vendor tree, which is its own
ongoing cost.

## What we already have

```
am-ui/src/native-c/
    amigaos/             — full implementation (Window, LayerGraphics, Bitmap,
                            Font, Screen, FolderRequester, ScreenModeRequester,
                            GadgetViews, etc.) on top of Intuition + Layers +
                            Graphics + ASL. Real AmigaOS only.
    morphos-ppc/         — peer of amigaos, PowerPC MorphOS.
    amigaos-sim/         — software-only headless painter (`headless_painter.[ch]`)
                            for unit tests: byte-per-pixel buffer at 150x100,
                            pen indices, clip rect, no input, no font, no
                            window. Compiles on linux-x64 today.
    libc/                — stubs (a 6-line LayerGraphics.c, an 8-line Window.h,
                            etc.). Lets the codebase compile under libc/glibc
                            but draws nothing.
```

The amigaos backend is **~3.2k lines** across Window / Screen / Bitmap /
LayerGraphics / Font / Window Manager / requesters. The headless painter
is ~300 lines. A real Linux backend lands somewhere in between — closer
to amigaos than to the headless toy, because am-ide actually needs to
paint.

## What a backend has to deliver

am-ui's `View` hierarchy talks to a thin native surface. The contract is
small but specific:

| Native surface         | What it must do                                              |
|------------------------|--------------------------------------------------------------|
| **Window**             | open / close / poll-or-wait-for-event / resize / repaint     |
| **Screen** (palette)   | RGB triples for pen 0–31; or no-op if the backend is truecolor |
| **LayerGraphics**      | translate, clip, setForeground{Pen,Color}, fillRect, drawLine, drawString, drawBitmap, drawImage, scrollRect, beginPainting/endPainting |
| **Bitmap**             | empty(w,h,window-friend), fromImage / fromImageWithMask, mask blit |
| **RenderableBitmap**   | off-screen target with createGraphics() that draws into the bitmap |
| **Font**               | load by name + size; calculateStringWidth; baseline + height |
| **FolderRequester**    | "pick a folder" modal (used by File menu / project picker)   |
| **WindowManager**      | enumerate / focus / iconify (mostly a no-op on Linux WMs)    |
| **Event surface**      | mouse move / up / down / wheel; keyboard (incl. modifiers, repeats); refresh; close |

Events feed `View.onMouseEvent` / `View.onKeyEvent` / the window's
IDCMP-equivalent loop. The view tree does its own dirty-tracking and
issues paint calls — the backend just needs to deliver the messages
and clip + commit correctly.

## Backend options, ranked by package burden

### A. Pure framebuffer / DRM (no extra packages, kernel only)

* `/dev/fb0` for pixels, `/dev/input/event*` for mouse + keyboard.
* No font rendering primitives — would have to ship a bitmap font (Topaz
  port, or embed a small TTF + write or vendor a minimal glyph rasteriser).
* No window management — am-ide owns the whole screen.
* No clipboard, no system file picker.
* Usually needs the user in `video` and `input` groups, or root.

This is the "AmigaOS aesthetic" path — owns the screen the way amigaos
owns Workbench. Realistic only as a niche / kiosk mode, not as a primary
Linux experience. **Reject** for am-ide.

### B. X11 directly (libx11 / libxcb — almost always already installed)

* `libxcb` is on every modern distro by default (KDE, GNOME, anything
  with a GUI). No `apt install` needed in practice on a desktop box.
* XCB is async + small (~7k LOC of headers); `xcb_create_window`,
  `xcb_create_pixmap`, `xcb_image_put`, `xcb_poll_for_event`. The mental
  model maps cleanly to Intuition windows + IDCMP — one window owns its
  event stream, you blit pixels into a Pixmap and Copy it to the Window.
* Font rendering is the big gap. Three choices:
   * Ship a bitmap font (small, no deps; can't switch sizes).
   * Use Xft + freetype (`libxft-dev`, `libfreetype-dev`) — adds two
     packages, but gives real scalable font rendering and matches what
     every Linux IDE actually uses.
   * Embed `stb_truetype.h` (header-only, vendored, no package). Pure
     CPU rasterisation — fine for an IDE-sized text area; will saturate
     a core if a JS canvas tries to drawString in a tight loop.
* No clipboard primitive in core XCB — needs the selection-owner
  protocol implemented by hand (~200 LOC) or a copy of `libxcb-util`.
* File picker = render our own (we already have `FolderRequester`
  semantics; could be a styled `View` tree). No GTK dependency.

This is the "fewest packages, most ownership" path. **Strong fit** for
the constraint.

### C. SDL2 (`libsdl2-2.0-0` + headers — one package)

* SDL2 is the standard cross-distro single-package abstraction for
  window + input + accelerated framebuffer. Available on every distro,
  works on X11 + Wayland + framebuffer + macOS + Windows transparently.
* `SDL_Window` + `SDL_Renderer` + `SDL_Texture` map almost 1:1 to our
  Window + RenderableBitmap + Bitmap; `SDL_RenderCopyEx` is the
  drawBitmap equivalent with built-in scaling.
* Optional `SDL_ttf` for fonts — one more package, but gives the same
  freetype-quality glyphs as path B with no glyph code on our side.
* Clipboard primitives are in core SDL2 (`SDL_GetClipboardText`).
* macOS + Windows fall out for free (the IDE could ship on those too).

**Cost:** 1 package (libsdl2) for headless + drawing, 2 packages (+
libsdl2-ttf) for real text. Total binary footprint adds ~1.5 MB of
runtime libs the user already has on most distros.

### D. GTK / Qt

Rejected. Each pulls a dozen transitive packages, an event loop that
fights ours, theme dependencies, build-time codegen. Not the shape am-ui
wants.

## Recommendation

Go with **path C (SDL2) as the primary Linux backend**, and keep **path B
(XCB)** as a documented fallback for the "I have nothing installed"
scenario.

Reasoning:

* SDL2 is one package. The user's "without too many Linux packages"
  bar is met with room to spare.
* Every operation am-ui needs has a direct SDL2 primitive — fewer rough
  edges per line of native C than XCB, an order of magnitude faster to
  bring up. The amigaos backend took years of iteration; XCB from
  scratch is similar territory. SDL2 lets us reach feature parity in
  weeks.
* Cross-platform fallout. The same backend ships am-ide on macOS and
  Windows. That's worth more than the one extra package.
* Headless / test mode is `SDL_CreateRenderer(... SDL_RENDERER_SOFTWARE
  | offscreen target ...)` — no second backend to maintain for CI.
* The package burden is also already paid by every other piece of
  software the user has: VSCode, OBS, Chromium, Steam — SDL is on every
  serious dev box.

XCB as a fallback is a one-pager `LINUX_BACKEND_XCB.md` later, not work
to do upfront.

## Work breakdown (SDL2 path)

Each row = one C file under `am-ui/src/native-c/linux/Am/Ui/`. Sizes are
estimates against the amigaos peer.

| File                       | Maps to amigaos peer          | LOC est.   | Notes |
|----------------------------|--------------------------------|------------|-------|
| `Window.c` / `.h`          | Window.c (1203 loc)            | ~400       | One `SDL_Window` + `SDL_Renderer` per AmLang Window. Event loop translates SDL events to IDCMP-equivalents. |
| `Screen.c`                 | Screen.c (622 loc)             | ~80        | Truecolor everywhere — palette setRGB just stores into a 32-entry table the LayerGraphics path reads when a pen index is requested. |
| `LayerGraphics.c`          | LayerGraphics.c (653 loc)      | ~500       | The bulk. fillRect → SDL_RenderFillRect, drawLine → SDL_RenderDrawLine, drawBitmap → SDL_RenderCopy (with scaling), drawImage → upload ARGB pixels to a streaming texture then copy. setForeground{Pen,Color} resolve to an SDL_Color via the palette. Clip via SDL_RenderSetClipRect. |
| `Bitmap.c`                 | Bitmap.c (442 loc)             | ~250       | Empty bitmap = `SDL_CreateTexture(SDL_TEXTUREACCESS_TARGET)` for renderable, or a streaming ARGB surface for image-loaded ones. Mask = an SDL surface with per-pixel alpha; "mask-aware" blit is just alpha blending mode. |
| `RenderableBitmap.c`       | RenderableBitmap.c             | ~120       | Wrap an SDL_Texture with `SDL_TEXTUREACCESS_TARGET`, expose createGraphics that issues `SDL_SetRenderTarget`. |
| `Font.c`                   | Font.c (173 loc)               | ~150       | If we accept SDL_ttf: TTF_OpenFont + TTF_RenderUTF8_Blended cached per glyph. If we don't, vendor stb_truetype and rasterise to an internal atlas. |
| `FolderRequester.c`        | FolderRequester.c              | ~80 or 0   | Easiest path: render our own picker as a `View` tree (am-ui can already build folder lists). Defer the native GTK/Qt picker indefinitely. |
| `WindowManager.c`          | WindowManager.c (56 loc)       | ~40        | Trivial — one process, one Window list, no iconify equivalent. |
| `Startup.c` / signal hooks | Startup.generated.c            | ~60        | Init SDL once, install atexit, route SIGINT to a clean Window close so terminal-launched IDE still tears down. |

**Stub-able for v1:** ScreenModeRequester (no concept on Linux WMs;
return the SDL_Window's current pixel dimensions), GadToolsButton (we
already paint our own Buttons), NativeLibraryManager (no AmiSSL-equivalent
needed — Linux has system OpenSSL).

### What changes in am-ide for the Linux build

Mostly: **nothing**. am-ide is `.aml` and runs on top of am-ui's
abstractions. The places it'd want a hand:

1. **Path conventions.** `studio.fs` and friends use `/`-style paths, so
   no surgery there. But `Am.Lang.RunningProcess` on AmigaOS expects
   `CON:` device names and friends; the Linux equivalent has to spawn
   via `posix_spawn` + a real PTY. Already partially exists in
   `am-lang-core` (`libc` target). Audit before declaring done.
2. **Open-with-default-app.** Currently amigaos-only. Maps to `xdg-open`
   on Linux; one shellout.
3. **Workspace pickers.** Use our own `FolderRequester` re-skin (see above).
4. **Font defaults.** AmigaOS hardcodes "Topaz 8". Linux default should be
   a TrueType monospace; the IDE's syntax theme already speaks in pen
   indices and now in colours after M1, so font choice is orthogonal.

### Build target wiring

The makefile / `package.yml` already has the platform dispatch
(`amigaos_docker`, `morphos-ppc_docker`, `libc` for tests). Add:

```yaml
buildTargets:
  - id: linux_x64
    platform: linux
    nativeCDir: native/linux
    linker: -lSDL2 -lSDL2_ttf   # both optional; conditional via the SDL_ttf path
```

and a top-level `make build-linux` that fans out to `gcc -O2 -o app
... -lSDL2 -lSDL2_ttf`. No docker required for Linux (the amigaos targets
need docker only because they cross-compile to m68k).

## Phasing

**P1 — "draws something" (1–2 weeks of focused work).** Window opens,
View tree paints into an SDL renderer, mouse + keyboard events deliver
to onMouseEvent / onKeyEvent, FillRect / DrawLine / DrawString work,
amStudio launches and you can see the splash screen + the welcome view.
Topaz-fallback bitmap font for v1, no TTF dependency. Folder requester:
text input only.

**P2 — usable IDE (2–3 weeks).** TTF font path via SDL_ttf. ARGB
drawBitmap (sprite-pixler works). Clipboard. Real folder requester
(re-skinned View tree). Window resize honoured by the View layout.
RunningProcess on Linux audited so the CLI panel works. amStudio loads a
project, opens .aml + .js files, builds, runs tests.

**P3 — polish.** Window icon, HiDPI scaling (`SDL_GetWindowPixelDensity`),
key-repeat tuning, theme support for the WM's dark / light hint, native
xdg-open shellout, native NSPasteboard / Win32 clipboard on the macOS/
Windows fallout builds.

## Open questions

* **Truecolor vs pen palette in the View tree.** The amigaos backend
  has us thinking in pens. M1 of the styling work already lets views
  carry explicit colours; once Linux is on a truecolor surface, the
  palette becomes a compatibility shim — pen 7 = SDL_Color computed from
  Screen.setRGB. Worth deciding now whether the Linux build keeps
  Screen.setPalette as a real call or makes it a no-op that just
  populates the shim. Recommendation: keep it real so pen-coloured views
  still work cross-target; truecolor colour fields already win at paint
  time.

* **Where does the build target sit?** Two reasonable shapes:
  (a) New `linux` native-c dir alongside `amigaos`, full peer.
  (b) Promote `libc` from stub-graveyard to "the Linux backend" by
   fleshing out its SDL2 wiring.
  (a) keeps `libc` as the test-harness target it was designed for and
  isolates SDL2 dependence to the new tree. **Prefer (a).**

* **Bundling.** Eventually `am-ide-linux.tar.gz` ships with a Topaz
  bitmap font and a small `.desktop` file. Out of scope for this doc,
  worth flagging so we don't paint into a corner with hardcoded
  `/usr/share/fonts/` paths in P1.

* **Wayland.** SDL2 picks Wayland or X11 at runtime via
  `SDL_VIDEODRIVER`. No code on our side. If Wayland-specific quirks
  ever bite, that's a small backend-specific patch, not a new tree.
