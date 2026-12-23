# Pattern Library

The gallery holds the native engines and the collection variants. `src/patterns/PatternCatalog.h` lists them in gallery order, which the thumbnails, the app's library and cycling follow. The order runs from chill to chaotic, judged as each pattern plays at its defaults: by how much of the panel changes in a second, how often that change turns back on itself, how fast what is lit moves and how busy a still looks, and by eye where those mislead. A pattern's stable ID is its native engine ID, or 16 + its collection variant. Retired IDs stay reserved, so a new pattern always takes a new ID.

## Controls and configuration

Each pattern has a few controls of its own, up to five in the collection, and each one visibly changes it. A control that only shifts colour, repeats another or vanishes at panel size stays at its default: a collection control without a label in its metadata is hidden, and the firmware refuses it. Colour adds the palette and Saturation, and brightness is a single device setting. A pattern keeps one configuration, saved automatically and loaded whenever it plays, by hand or by cycling, in the record [ARCHITECTURE.md](ARCHITECTURE.md) describes. Reset restores its compiled defaults and default palette.

## Palettes

`src/patterns/Palettes.h` defines 29 named palettes plus Original: ten warm and earthy ones, twelve that widen the range and seven single tones. Every palette orders its four stops shadow, body, highlight and accent. The colour palettes share one OKLCH lightness ladder: shadow (L .24–.36), body (.46–.68), highlight (.80–.96) and accent (.61–.77). A single tone, from Red to Magenta, keeps one hue: its highlight is the pure tone, and the other stops step it down in linear light to .45, .72 and .86 of its lightness. The app lists the colour palettes around the colour wheel, then the single tones. Cyclic sampling wraps from accent back to shadow without a jump, and two-role patterns such as Pong Wars set shadow against highlight. Saturation runs from grey through as designed to boosted. Hue comes from the palette alone, which `tools/test_collection.cpp` checks by rendering each pattern under a one-colour palette.

Original keeps a pattern's authored colours: `Palettes::NativeOriginals` for native engines and `originalColors` in the collection metadata. Collection patterns that draw source RGB show it unchanged under Original and remap it by hue under every other palette.

Design colours as sRGB hex values by lightness role. At brightness 2–5 shadow stops nearly vanish, so a pattern's features belong in body and highlight. Judge palettes on the 16×16 panel in its grid as well as on 64×64: a screen shows composition, and only the panel shows gamut and white balance.

## Flashing patterns

Chrono Iris, Rolling Silk and Lantern Garden, variants 65–67, flash. Pulse rate spans 0.25–8 Hz, Exposure width spans 8–80 % of a cycle, and Flash depth blends continuous light with pulsing. The defaults stay below 1 Hz at 16–20 % depth, and flashing light can still cause discomfort or seizures, so these patterns play only when picked: cycling skips them, a restart starts the gallery instead, and their thumbnails are single stills. `tools/test_collection.cpp` checks that cycling skips them.

## Lamp patterns

Variants 68 and up are made for a matrix that glows all day at low brightness. Dark is their default and light the event: at brightness 2 each lights 1–25 % of the 16×16 panel on average. They move slowly, and each has a kind of mark and motion of its own, so a new lamp has to look different from every other one even as a still.

| Pattern | Mark | Motion |
| --- | --- | --- |
| Lava Lamp | solid blobs of wax, yellow when hot, red when cooled | rise, neck, merge and sink |
| Last Light | one-cell streaks of cloud, denser towards the horizon | drift through the glow of a sun that has set |
| Smoulder | a ragged burning edge and a few embers | eats through paper, dies out and catches again |
| Undertow | one bright line across the panel, and foam | washes up, breaks and slides back under the next wave |
| Pinhole Suns | identical crescents or rings | turn together as a moon creeps round the sun they all show |
| Night Windows | pairs of cells in aligned rows, a stairwell | nothing moves; lamps go on and off as people live |
| Wick | a single candle | stands still, and its flame leans and breathes |
| Cinders | six single cells | rest, until a draught kindles each in turn and rolls it on |
| Tendril | one thin curling line, yellow at its tip | grows, winds up and dies back from its root |

Draw them in cells. The 16×16 panel sits behind a black grid that walls off every LED, so neighbours never blend: single cells, lines and crisp shapes read well, and a gradient shows as uneven steps. At brightness 2 a WS2812 drives full red at only four or five of its 255 steps, and green shows only near full value. `lampEmber` in `src/patterns/LampStudies.inc` turns that into a scale from the palette's highlight through its body to dark, which every lamp but Cinders uses: with Bonfire, their default, yellow cools through orange and red. Orange drives red alone at that brightness.

They follow the Berlin clock. Once NTP has set it, the firmware passes the time of day and year to `PatternflowPack::setLocalTime`, which turns it into a warmth that peaks at 14:00 and at the summer solstice and leans their colours slightly towards highlight, easing over about a minute. Night Windows also lives by the hour: it is fullest around half past eight in the evening, wakes again around seven and leaves a few lamps on at night. Without a clock, as in thumbnails and tests, it is evening and the colours are neutral. Like Ripples, the lamps play on without the hourly restart ([ARCHITECTURE.md](ARCHITECTURE.md#rendering)), so one left on never dips or replays an hour. A lamp has to renew whatever it uses up, or it ends dark within hours. `tools/test_collection.cpp` checks how much of the panel each lamp lights at first and an hour later, that moving a pace does not jump the picture and what the clock changes.

## Thumbnails

`.venv/bin/python tools/render_previews.py` plays every pattern from its compiled defaults and palette with the firmware's own code, built with each firmware's panel geometry, and embeds one atlas per panel size in `src/generated/PatternPreviewAtlas.h`. Matrix.16 and Matrix.22 get the panel's own 16- and 22-pixel frames, Matrix.64 its 64-pixel frames averaged down to 28. A row holds 24 frames from the fifth second on, 67 ms apart. A pattern that barely moves in that time gets a time lapse instead: `LAPSES` in the tool spaces its frames up to 1.6 s apart, and the tool starts them where four minutes of play are bright and busy and fades their end into the moment before their start, so the loop has no seam. Flashing patterns get a single still. Each atlas is quantised until it fits its flash budget. The header records a digest of its sources, and `tools/test_preview_tools.py` fails until the atlas is rendered again after a pattern, palette or gallery change.

## Adding a pattern

1. Write the renderer in a `src/patterns/*.inc` module: up to five controls that each visibly change it, coordinates from width and height, elapsed time, bounded memory, and the shared palette and pixel writer. Leave colour to the palette, and integrate each rate into a phase, so moving a control never jumps the motion. Pixel x is centred at x, so the panel centre is ((w−1)/2, (h−1)/2) and positions round to the nearest pixel. Counts and spacings tuned at 64 pixels thin out on smaller panels, so features stay at least two pixels apart; scale a control's range with the panel rather than capping it, so it still changes the pattern at 16. Tune its defaults at 16, 22 and 64 pixels. For every pixel, call only the `FastMath.h` and `Rgb565.h` helpers, lambdas marked `PIXEL_INLINE` and functions marked `IRAM_ATTR`, and keep divisions and libm calls outside the loop; [ARCHITECTURE.md](ARCHITECTURE.md) explains why.
2. Append a new variant ID and register it: metadata with control labels and `originalColors`, `reset` and `render` dispatch in `PatternflowPack.cpp`, the count in `PatternflowPack.h`, `Palettes::Variants`, `GALLERY` in `src/patterns/PatternCatalog.h`, between the patterns it is wilder and calmer than, and `collection` in `web/patterns.js`. A lamp also joins the range in `playsContinuously` there, and a slow pattern gets a time lapse in `LAPSES` in `tools/render_previews.py`.
3. Run `tools/render_previews.py` and the host tests, where `tools/test_collection.cpp` renders every pattern at each panel size and checks its timing, controls and colours, and build every environment. A control test cannot tell a changed picture from a shifted colour in a pattern that draws by palette position alone, as Soliton Echo, Ripple Grid, Poolside, Pong Wars and Plasma do, so judge such controls by eye. Measure its frame rate on the ESP32 itself, without network capture running: host render times and preview streaming both distort it.
4. Credit an adapted pattern in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), and keep the source or the licence that came with it in `patterns/imports/`.
