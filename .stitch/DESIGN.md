# Design System: Lele Pulse

## 1. Visual Theme & Atmosphere
Fresh, crisp, gallery-airy yet playful color-blocked desktop music workstation. Confident geometric color blocks meet generous whitespace and tactile spring-physics drawers.
- Density: 5 (Balanced daily app)
- Variance: 7 (Offset asymmetric editorial hero)
- Motion: 7 (Expressive spring `cubic-bezier(0.22, 1, 0.36, 1)`)

## 2. Color Palette & Roles (Primary: Mint & Persimmon)
Light Mode:
- Mint Mist Canvas (#F3FAF7) — primary background
- Pure Ceramic Surface (#FFFFFF) — cards, floating dock, slide drawer
- Soft Eucalyptus Alt (#E6F4EE) — hover rows, recessed inputs, tracks
- Deep Teal Ink (#132A2E) — primary headings and titles
- Muted Slate Teal (#527075) — artists, albums, metadata
- Fresh Mint Primary (#0EA58A) — playback CTA, active nav, local mode
- Coral Persimmon Clash (#FF5A36) — clash accent, drawer handle, online mode, hearts
- Lemon Zest Highlight (#F4C430) — micro badges and active indicators
- Hairline Border (rgba(19, 42, 46, 0.10)) — crisp 1px borders

Dark Mode:
- Abyssal Teal Canvas (#0D1B1E) — dark backdrop (never pure black)
- Pine Slate Surface (#15292E) — elevated cards and dock
- Elevated Seaweed Alt (#1D373D) — recessed tracks and inputs
- Ice Mint Ink (#ECF7F4) — primary text
- Seafoam Muted (#8FB3B0) — secondary text
- Luminous Mint Primary (#2DD4BF) — primary accent
- Warm Persimmon Clash (#FF6B4A) — clash accent
- Bright Lemon Highlight (#FACC15) — micro highlights

Alternate Switchable Clash Palettes:
- Ultramarine & Lime: Light #FAF8F0 / #2552E8 / #BFE622; Dark #101424 / #5C82FF / #D4F542
- Sea Salt & Apricot: Light #F2F7FB / #0284C7 / #FF6E40; Dark #0F1824 / #38BDF8 / #FF865E

## 3. Typography Rules
- Display & Headings: `Outfit`, `Noto Sans SC`, sans-serif — tight tracking (-0.02em)
- Body & UI: `Plus Jakarta Sans`, `Noto Sans SC`, sans-serif — clean relaxed leading
- Numbers & Timestamps: `JetBrains Mono`, monospace — tabular numerals
- Banned: `Inter`, generic serifs, pure black (#000000)

## 4. Component Stylings
- Cards & Hero Color Blocks: 20px radius, hairline border, subtle hue-tinted shadow, flat contrast blocks.
- Buttons & Inputs: 14px radius, tactile active press, clean focus ring.
- Right-Edge Search Mode Drawer: Vertical clash-colored grip tab on right edge; expands via spring slide. Top contains a pill dual-state sliding switch (Local <-> Online); switching slides the results panel horizontally.
- Theme Controls: Three dual-tone palette dots plus circular Light/Dark quick toggle triggering a radial circular ripple expanding from click point.
- Floating Player Dock: 20px rounded bottom bar with seek track, mono timestamps, mode cycle, lyric trigger, volume slider.
- Loading States: Soft pulsing skeleton rows matching track geometry.

## 5. Layout Principles
- Left compact navigation sidebar (brand, Library, Discover, Favorites, Recent, custom playlists, Import).
- Top header bar with title, list/grid toggle, palette dots, radial Light/Dark toggle, drawer trigger.
- Asymmetric main workspace with editorial color-block hero header above clean track rows or album cover cards.
- Persistent right-edge vertical drawer grip handle with slide-out search panel (380px desktop).
- Bottom floating dock bar with clear spatial separation.

## 6. Motion & Anti-Patterns
- Spring easing `cubic-bezier(0.22, 1, 0.36, 1)` on transforms, opacity, and clip-path only.
- Radial ripple theme transition expanding from click coordinates.
- No emojis, no `Inter`, no pure black, no purple neon glows, no fake metrics, no overlapping unmasked text.
