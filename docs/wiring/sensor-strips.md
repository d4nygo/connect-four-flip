# Sensor strips on perfboard (10 Dec 2026)

Readable page with drawings, steps and tests: "Sensor strips on perfboard" (https://claude.ai/artifact/LwWKWuzjx8sVgxHSu8RRJa). Untested on hardware.

Replaces the "rows soldered as loose strips in the bar's wire trench" part of the ESP32 wiring plan v3 (PR #7). Everything after the bar (splice bay, 9-wire bundle, ESP32 pins D23 D22 D21 D19 D18 D5 D15, `INPUT_PULLUP` firmware) is unchanged. The printed entry bar (model v2.1) is used as it is: no reprint.

## The strip

- Pad-per-hole perfboard (not stripboard), **72 holes × 6 rows** (≈183 × 15 mm), two identical strips (front and back face of the bar). Needs a board at least 72 holes long (e.g. 10 × 22 cm); with a 9 × 15 cm board, make each strip from holes 1–50 + 51–72 and bridge the buses across the joint.
- Plain side against the bar, pads outside. Rows numbered 1–6 from the top, holes 1–72 from the left **as seen from outside**.
- Sensor for column position k (k = 0..6 from the left as seen from outside): **i = 3 + 11·k**. 11 holes = 27.94 mm vs 27.5 mm column pitch: ±1.3 mm error at the ends, taken up by the legs.
  - hole i, row 4: leg 3 (OUT) · hole i+1, row 4: leg 1 (+5 V) · hole i, row 5: leg 2 (GND, middle leg bent ~2.5 mm down towards leg 3)
  - +5 V link: (i+1) rows 4→3→2 · GND link: i rows 5→6 · signal: bridge i → i−1 on row 4, wire soldered on pad i−1
- Buses: row 2 = +5 V, row 6 = GND, bare wire holes 2–71.
- Front strip seen from the front: column 0 on the left, wires leave at the right end. Back strip seen from behind: column 6 on the left, wires leave at the left end (both = the end next to the right upright).
- Row 4 sits ≈9.5 mm above the bar's bottom edge (sensor centre at 12 mm); strip covers ≈3.2–18.4 mm. Strip ends at x = ±91.4 mm: the trench end, the 7 mm cross hole (x = 99.5) and the ears stay free. Clearance to the turning board > 6 mm (checked against flip_board.scad v2.1 dimensions).

## Build notes

- Sensors go into the pockets first (printed face against the 0.8 mm wall), legs pre-bent 90° outwards 1 mm from the body; strip is threaded over the legs, tack-soldered on the bar, then lifted off with the sensors and finished on the bench (protects the PLA).
- No resistors on the strip. Pull-ups are the ESP32's internal ones to 3.3 V; any external pull-up goes from column pin to **3V3** at the breadboard, never to the 5–6 V battery bus.
- Magnets: coins have a 4 × 2 mm pocket, so re-buy 4 × 2 mm (the first order never arrived). 6 × 3 mm only with reprinted coins.

## Wire cut list (measured on model v2.1, ~3 cm spare each)

One continuous wire per sensor, pad → splice bay (front / back strip, back is longer via the cross hole):
column 0 25/27 cm · 1 23/25 · 2 20/22 · 3 17/19 · 4 14/16 · 5 12/14 · 6 9/11 cm. Power leads per strip: 8 cm (front), 9 cm (back), red + black.
Bus wires: 4 × 19 cm bare. Links: leg offcuts. Bundle splice bay → breadboard: 9 × 65 cm (channel ≈20 cm + base ≈31 cm). Servo: own cable (~25 cm route; add a 15–20 cm extension if the cable is under 28 cm).
Totals: ≈2.9 m on the bar + 5.9 m bundle = ≈8.7 m insulated (2 m of 10-wire 28 AWG ribbon covers it), 0.8 m bare. 26–30 AWG on the bar, 24–28 AWG bundle; 14 sensors ≈60 mA total.
