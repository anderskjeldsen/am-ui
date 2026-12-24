# Multi-Layer Paint + Cross-View Dirty-Rect Design

Status: design review (no code changes yet).

## Goal

Let am-ui draw views in **multiple stacked layers** (popups, overlays, drag
shadows, in-canvas dialogs, hover tooltips, drag-and-drop ghosts), and when
any single view is repainted or relaid-out:

1. Mark the screen region it occupies as dirty.
2. Repaint **every other view that overlaps that region** — except the
   view's own ancestors (the parents are the geometric container, not a
   peer that owns pixels in that region).
3. Skip everything else.

The current system supports neither overlapping siblings nor cross-view
invalidation: it tracks a single window-level dirty rect and assumes
sibling views don't overlap. This document maps what's already in place,
where it falls short, and proposes a concrete redesign.

## Current state (am-ui as of this review)

### Paint loop

`Window.paint()` ([Window.aml](src/am-lang/Am/Ui/Window.aml)):

```
off = getOffscreenGraphics()
if fullRepaintRequested:
    off.requestRepaintAll()
resetDirtyBounds()
rootView.paintAll(off)
overlayPane.requestRepaintTree()   # ← unconditional every cycle
overlayPane.paintAll(off)
flushDirtyBounds(...)              # blit only the union rect
```

So Window already does:

- Offscreen buffering (`RenderableBitmap` + cached `Graphics`).
- A **single axis-aligned dirty rect** (`dirtyMinX/Y/MaxX/MaxY` + `dirtyValid`).
- Selective blit via `flushOffscreenRect(x, y, w, h)`.

What it does **not** do:

- Track multiple dirty rects per cycle.
- Track per-layer dirty rects.
- Invalidate siblings/peers that overlap a freshly-painted view's bounds.
- Honor overlay dirtiness — overlay is always fully repainted, on every
  cycle. (This was a flicker-fix workaround for partial-root repaints
  leaving stale pixels under a transparent overlay.)

The `overlayPane` field on Window is also a layering smell — Window
shouldn't know about overlays. Layering is generic; an app that wants
stacked layers should mount a `LayeredPane` as its rootView and call
`addLayer` on it. See **Prerequisite** below.

### View paint protocol

`View.paintAll(g)`:

```
if g.shouldRepaintAll() OR this.repaintRequested:
    push clip + translate to (this.x, this.y, this.width, this.height)
    paint(g)
    reportPaintedBounds(g, this.width, this.height)   # → window.expandDirtyBounds
    pop
```

`View.requestRepaint()` sets the per-view flag and signals
`window.requestRepaint()`. `requestRepaintTree()` recurses through children
(ViewGroup, Panel, ScrollView override it).

### ViewGroup / LayeredPane

- `ViewGroup.paintAll` paints self if dirty, **then always walks children**
  (even if self is clean) so a deep descendant's per-view flag can reach
  the painter.
- `LayeredPane` stores parallel `children: List<View>` + `zs: List<Int>`,
  kept sorted ascending. Mouse-down/up/wheel walk **top-down**; paint walks
  **bottom-up** (ViewGroup's default child loop).
- No layer-level dirty bookkeeping. Each layer paints if its own
  per-view flag is set — there is no "layer X overlaps the area layer Y
  just dirtied, therefore X also needs to paint."

### Clipping + geometry

- `Graphics` has a `pushClipRect/popClipRect` stack.
- `ClipRect.createInnerClipRect(x, y, w, h)` returns the **intersection**
  of the parent clip with the requested rect — there is no union /
  region primitive.
- `Rectangle.aml` has rect math but no `intersects` shortcut in heavy
  use; we'd want one (or reuse ClipRect intersection logic and check for
  non-empty).

## Gap summary

| Need                                        | Today                                  | Gap                                                  |
| ------------------------------------------- | -------------------------------------- | ---------------------------------------------------- |
| Stacked overlapping views in same parent    | LayeredPane sorts by z                 | Adding a layer doesn't repaint underlying layers     |
| One repaint marks region dirty              | View.reportPaintedBounds expands union | Only the painter's rect, not anyone else's           |
| Overlapping peers also repaint              | —                                      | No cross-view propagation at all                     |
| Multiple disjoint dirty regions per cycle   | Single bounding rect                   | A small bottom-left edit + small top-right edit blits the whole diagonal |
| Overlay repaints only when actually dirty   | Overlay always repaints                | Burns CPU; the original flicker fix needs revisiting |
| Layering as a generic, composable primitive | Special `Window.overlayPane` field     | Window shouldn't have overlay policy — that's per-app composition |

## Architectural prerequisite: drop `Window.overlayPane`

Layering is a generic UI concern. Window today has a special
`overlayPane: LayeredPane` field plus `setOverlayView`,
`getOverlayView`, `openPopup`, `closePopup`. That puts compositing
policy inside the toolkit's window object and forces every app — even
ones that don't want overlays — to carry the dead field, and forces
the paint loop to always touch it.

The cleaner model is:

- **Window holds exactly one view: `rootView`.** It paints `rootView`,
  it dispatches events to `rootView`. Nothing else.
- **An app that wants stacked layers makes its `rootView` a
  `LayeredPane`** (or wraps its current root inside one) and uses
  `addLayer / removeLayer` to mount popups, overlays, drag ghosts,
  etc. Z-order is per-app data; no Window involvement.

For am-ide specifically, today's root is a `VStack`
([Program.aml line 1378](src/am-lang/AmIde/Program.aml#L1378)):

```aml
var root = new VStack(0S)
root.addChild(topSep)
root.addChild(topAppSlot)
root.addChild(mainRow)
root.addChild(bottomAppSlot)
root.addChild(statusBar)
window.setRootView(root)
```

After the change:

```aml
var chrome = new VStack(0S)          # the IDE's normal chrome
chrome.addChild(topSep)
chrome.addChild(topAppSlot)
chrome.addChild(mainRow)
chrome.addChild(bottomAppSlot)
chrome.addChild(statusBar)

var root = new LayeredPane()
root.addLayer(chrome, 0)             # base layer
window.setRootView(root)
```

Then anything that was previously
`window.setOverlayView(host)` becomes `root.addLayer(host, Z_OVERLAY)`,
and `window.openPopup(popup)` becomes `root.addLayer(popup, Z_POPUP)`.
Mouse-event dispatch already works because LayeredPane walks
top-down and the topmost layer that consumes wins (existing behavior).

Window-side API changes:

- Remove `Window.overlayPane`, `Window.setOverlayView`,
  `Window.getOverlayView`, `Window.openPopup`, `Window.closePopup`,
  `Window.POPUP_Z`, `Window.dockLayer`.
- `Window.paint()` collapses to `rootView.paintAll(off)` plus the
  dirty flush.
- `Window.layout()` similarly only lays out `rootView`.
- `Window.handleInput()` dispatches mouse / keyboard exclusively to
  `rootView`.
- `Window.requestRepaint`, `Window.requestFullRepaint`,
  `Window.expandDirtyBounds` keep their current contract.

This prerequisite is what makes the rest of the design clean: every
layer-related rule below is just about `LayeredPane`, not about a
Window-specific overlay channel.

### Caller migration (am-ide)

A bounded set of call sites need updating; everything else is
unaffected.

- `Program.aml` mounts the IDE chrome — replace the bare `VStack`
  root with a `LayeredPane` wrapping the VStack as layer 0.
- `openApp` (overlay branch) calls `window.setOverlayView(host)` —
  becomes `rootLayeredPane.addLayer(host, Z_OVERLAY)`. The
  IDE-specific `OverlayHost` already inherits from `ViewGroup`, so
  nothing else needs to change about how it composes.
- The footer-button toggle handlers that call
  `window.setOverlayView(null) / setOverlayView(host)` become
  `removeLayer(host) / addLayer(host, Z_OVERLAY)`.
- Popup menus that open via `window.openPopup(popup)` become
  `rootLayeredPane.addLayer(popup, Z_POPUP)`; close becomes
  `removeLayer(popup)`.

A reasonable home for `Z_OVERLAY` / `Z_POPUP` constants is am-ide
itself (or wherever the app keeps theme constants today) — the
toolkit doesn't need to define them. Apps that don't want stacking
just keep using a `VStack` (or any other view) as `rootView` and
pay no cost.

## Proposed design

### 1. Replace single dirty rect with a dirty-region list

`Window` keeps a `dirtyRegions: List<Rect>` (small struct, not a View).
`expandDirtyBounds(x, y, w, h)` becomes `addDirtyRect(x, y, w, h)`, which:

- Drops the rect if empty or fully inside an existing rect in the list.
- Coalesces if the new rect touches/overlaps an existing rect *and* the
  coalesced bounding rect is not "much larger" than the union of areas
  (cheap heuristic: coalesce when `bbox.area <= a.area + b.area * 1.5`,
  otherwise keep separate). This keeps the worst-case flush cost bounded
  without devolving into a full region algebra (which we don't need on
  AmigaOS m68k).
- Caps the list at e.g. 16 rects — over the cap, fall back to a single
  bounding rect (the cap should rarely hit in normal use).

`flushDirtyBounds()` iterates the list and calls `flushOffscreenRect()`
per rect. That's a small change to today's single-call flush.

Why a list and not full region math: on AmigaOS, blits dominate. Going
from one large rect to a handful of smaller rects is a net win when the
dirty regions are disjoint (the common case). Implementing real region
algebra (XOR, subtract) would buy us nothing here and cost loop overhead
on every paint cycle.

### 2. Per-View dirty rects, not just a flag

Today `repaintRequested` is a single Bool. Add:

- `dirtyRects: List<Rect>` — optional, view-local. Most callers just set
  the Bool (paint me entirely); refined callers (TextField, CliView,
  TextEditor) can mark sub-regions when only one row/cell changed.
- `requestRepaint()` (no args) sets the whole-view dirty (back-compat).
- `requestRepaint(x, y, w, h)` adds a view-local rect.

This is **opt-in**. Existing views keep working unchanged.

### 3. Cross-view dirty propagation

This is the core new behavior. When a view marks a region dirty:

```
view.requestRepaint(x, y, w, h):
    # 1. mark self
    self.dirtyRects.add(rect)
    # 2. translate rect to window-local coords
    winRect = view.toWindowCoords(rect)
    # 3. tell the window
    window.markDirty(winRect, sourceView=view)
    window.requestRepaint()
```

`Window.markDirty(winRect, sourceView)`:

```
addDirtyRect(winRect)
ancestorChain = collect ancestors of sourceView (including overlays)
for each layer-host (LayeredPane / Window root):
    for each child in layer-host that overlaps winRect:
        if child is NOT in ancestorChain AND child != sourceView:
            child.invalidateOverlapping(winRect)   # see below
```

`View.invalidateOverlapping(winRect)`:

```
mine = my window-local rect
overlap = intersect(mine, winRect)
if overlap empty: return
local = translate overlap to view-local coords
self.requestRepaintRect(local)
# ViewGroup also recurses into children:
#   for child: child.invalidateOverlapping(winRect)
```

Ancestors are excluded **when the source view is opaque** — they don't
"own" any pixel in the region the child fully covers, and re-running the
parent's bg fill would just paint over the child we're trying to redraw.
Layer order takes care of itself because the parent paints first and
the child paints on top.

If the source view is **translucent** (it does not fill its entire
bounds with its own bg — e.g. a chart that draws only stroke lines on
top of the parent, or a Label with `drawBackground = false`), the
immediate parent's pixels in `winRect` *are* visible through the source's
gaps. Repainting only the child draws the new strokes on top of stale
parent pixels (the parent's old bg + the *old* strokes that were never
cleared). For a translucent source we therefore also need to repaint:

- The immediate parent's portion of `winRect`. If that parent is itself
  translucent, recurse upward until we hit an opaque ancestor (or the
  Window's root).
- Any lower-z siblings of the source (in the source's LayeredPane, if
  any) that overlap `winRect`, since they're "behind" the source and
  their pixels show through it.

Concretely: add a virtual `View.isOpaque(): Bool` (default `true`).
Subclasses that skip their bg fill override to return `false`.
`markDirty` then expands its propagation set:

```
window.markDirty(winRect, source):
    addDirtyRect(winRect)
    # 1. translucent climb: parent chain while still translucent
    p = source.parent
    while source.isOpaque() == false AND p != null:
        p.invalidateOverlapping(winRect)
        if p.isOpaque(): break
        p = p.parent
    # 2. peers in every LayeredPane on the chain up to root
    for layerHost in layerHostsAbove(source):
        ancestorChain = ancestors(source) up to layerHost
        for child of layerHost overlapping winRect:
            # always repaint upper-z peers (z-order requires them on top)
            # repaint lower-z peers only if source is translucent
            if child in ancestorChain or child == source: continue
            if z(child) > z(source) OR not source.isOpaque():
                child.invalidateOverlapping(winRect)
```

Two key z-order facts the propagation has to honor:

- **Higher-z peers always repaint when a lower-z peer dirties.** Even
  if the source is fully opaque, an overlapping peer at a higher z owns
  pixels *on top of* the source and must redraw after the source so
  the stack order is preserved.
- **Lower-z peers only repaint if the source is translucent.** An
  opaque source fully covers them in `winRect`; their pixels aren't
  visible there.

(If the parent has its own pixels in the child's region — e.g. a Panel
border, or a parent painting a decoration that *crosses into* the
child's rect — that's a separate concern from translucency. The cleaner
fix is to model the border as a sibling view that paints last, not to
re-fill the entire parent on every child repaint.)

### 4. Layer-aware paint walk

Walking children bottom-up in `LayeredPane.paintAll` mostly works
today. Two refinements:

- **Skip layers whose own bounds don't intersect any dirty rect.** Each
  layer's paint cost is dominated by its `paint(g)` body; gating on
  rect intersection cheaply prunes whole subtrees.
- **For an overlapping layer that the dirty propagation marked, walk
  ITS subtree the same way** — skip children that don't intersect any
  dirty rect.

This generalizes the existing "always-walk-children, let each
descendant decide" pattern into "walk-children-only-if-they-overlap-a-dirty-rect".

### 5. Window.paint() becomes a one-liner over rootView

Once the prerequisite (`Window.overlayPane` removed) lands, the paint
loop collapses to:

```
off = getOffscreenGraphics()
if fullRepaintRequested:
    off.requestRepaintAll()
resetDirtyBounds()
rootView.paintAll(off)
flushDirtyBounds(...)
```

The unconditional `overlayPane.requestRepaintTree()` is gone — what
used to be the overlay is now just a high-z layer in the app's
LayeredPane root, and the cross-view dirty propagation handles its
invalidation correctly without the every-cycle hammer. Apps that
don't use a `LayeredPane` as root pay zero overhead.

### 6. Layout invalidation

`View.layout(x, y, w, h)` should also mark dirty if the bounds
changed. This already partially happens (callers `requestRepaint`
after layout), but with cross-view propagation we want layout to
automatically dirty:

- The **old** rect (so peers under the previously-occupied area repaint).
- The **new** rect (so peers under the new area repaint).

Concretely: `View.layout` snapshots `(oldX, oldY, oldW, oldH)`, calls
`base.layout`, then if anything changed, calls
`window.markDirty(oldRect, self)` and `window.markDirty(newRect, self)`.

This makes resize/scroll/insert/remove "just work" cross-layer — the
old footprint propagates dirty to whatever's underneath, the new
footprint propagates dirty to whatever it now occludes.

## Edge cases

- **Transparent/partial pens**: a view that doesn't fill its full
  bounds (e.g. a label with a transparent bg) still claims its full
  rect as dirty. Net: we may overdraw, but no stale pixels. This is the
  correct conservative default.
- **Scrolled content**: `ScrollView` already shifts child coords for
  paint. The dirty rect must be reported in *window* coords, not
  scrolled-content coords. Helper `view.toWindowCoords(localRect)` walks
  the parent chain summing translates.
- **Detached views**: a view that gets removed needs to dirty the rect
  it *used to* occupy. `removeChild()` can do this if the parent knows
  the child's old bounds (it does — they're still on the View). Already
  partially handled today via `requestFullRepaint()`; the new design
  replaces that hammer with a precise rect.
- **Popups / context menus**: today these mount via `LayeredPane.addLayer`
  at POPUP_Z. With the new design, mounting calls `markDirty(popup.rect)`
  and the layers below propagate-repaint their overlapping area.
  Unmount calls `markDirty(oldRect)` and below-layers repaint.
- **Z-order ambiguity at same z**: the LayeredPane comment says "Ties
  go to the later-added layer." That's fine for paint order; for dirty
  propagation we don't need stable order — we mark *every* overlapper.
- **Worst case (lots of small disjoint dirties)**: the 16-rect cap
  falls back to a single bbox. That's the same behavior as today, just
  triggered later. So worst-case perf ≥ today.

## What to ship in what order

0. **Drop `Window.overlayPane` + migrate am-ide to a `LayeredPane`
   rootView.** Pure refactor — no new behavior. Verify all current
   overlay / popup flows still work. This is the prerequisite for the
   rest; with it merged, "overlay" stops being a Window concept.
1. **Per-View dirtyRects + Window.dirtyRegions list** with coalescing.
   No behavior change unless callers opt-in via the new `requestRepaint(x,y,w,h)`.
2. **Window.markDirty(rect, source) cross-view propagation.** Disabled
   by default (`Window.crossLayerDirty = false`) until exercised.
3. **Enable for LayeredPane** — that's where the bug lives today,
   and after step 0 it's the only place overlays exist.
4. **Layout-time dirty propagation** (old rect + new rect).
5. **Collapse `Window.paint()` to the single-view loop** described in
   "Window.paint() becomes a one-liner over rootView" above. Verify no
   regression on the IDE flicker fix that originally motivated the
   unconditional overlay repaint.
6. **Opt-in fine-grained repaints in TextField / CliView / TextEditor**
   (one cell, one row) once the infrastructure is stable.

Each step is independently testable and reversible — the existing
"single bounding rect" behavior stays as the default code path until
each piece flips.

## Out of scope (deliberately)

- **Real region algebra (XOR, subtract).** The rect list with
  coalescing is sufficient for AmigaOS-class workloads.
- **Damage tracking across paint cycles.** We rebuild the dirty list
  each cycle; we don't try to remember "this region has been clean for
  N cycles".
- **Alpha compositing.** Translucency in this design is binary
  ("opaque" vs. "has gaps") via `View.isOpaque()`. We don't model
  partial alpha — under translucent views, peers below repaint in
  full, not blended. Real alpha would need a compositor pass and isn't
  worth the complexity until am-ui actually has a per-pixel alpha
  format.
- **Skipping painters fully covered from above.** Detecting "layer X
  is fully behind opaque layer Y, skip painting X" needs occlusion
  tracking and is the inverse problem to translucency. Skip until we
  have evidence a workload spends time painting hidden layers.
- **GPU/native acceleration of the blit list.** AmigaOS native blits
  are already what `flushOffscreenRect` does; doing N small blits
  instead of one big one is fine.

## Open questions

1. **Dirty-rect list location.** Window-level is the obvious home
   (matches today's `dirtyMinX/Y/MaxX/MaxY`). Per-LayeredPane lists
   could give better locality, but at the cost of two coalescing paths
   and a "which pane owns this rect" question. Recommendation: keep
   it Window-only; revisit only if a profile shows the cross-layer
   walk dominating.
2. **Layout-time propagation in a full re-layout.** A full
   `Window.layout()` pass touches every view; tracking old-vs-new
   rects for each one would balloon the list. Mitigation: short-circuit
   the layout-time `markDirty` when `Window.fullRepaintRequested` is
   already set (no point — the whole frame's getting blitted anyway).
3. **Ancestor exclusion granularity.** Should we exclude direct
   ancestors only, or every ancestor up to the root? Recommendation:
   every ancestor up to (and excluding) the rootView. The "source view's
   own chain to root never sees its own region as a peer dirty"
   invariant is what keeps the cross-view propagation finite. Nested
   `LayeredPane`s in the tree work the same way — they're just
   ancestors with a z-aware paint order.
