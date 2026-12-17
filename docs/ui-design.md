# Digital face

The fixed 1024 x 600 layout follows the first supplied Clock Faces-selection.png
reference. There are no cards, buttons, touch controls or permanent hinge lines.
Background: #0B0B0C. Digits and weekday: #ECE8E0. Accent: #FF6A2E.
Secondary text: #7C7A76. Inactive marks: #29292B.

Four proportional glyph canvases show HH:MM. Hours are right-aligned before
the colon; minutes start at x=613. The fixed colon comprises 29 x 40 rectangles
at x=558, y=242 and y=371. No timer toggles it. The top row contains localized
weekday, abbreviated date, weather and actual Wi-Fi signal strength.

Sixty bottom marks start at x=56 with 864/60-pixel spacing and end at y=548.
Every fifth mark is 20 pixels tall; others are 11 pixels tall. At second N,
exactly N marks are orange. At 00 all marks become inactive again. The second
counter starts at x=945. Second-only updates do not animate the large digits.

Minute glyphs switch immediately without animation. Changed hour glyphs
retain the 350 ms two-stage transition: the old upper
half folds over 175 ms and the new lower half unfolds over 175 ms. Cached
RGB565 glyphs use one output canvas per digit. Proportional widths follow
the target font; the previous glyph is resampled into the target width during
a transition. The settled image has no seam. The first valid time appears
immediately. Before NTP, the large digits and second counter show dashes.

Digits use Barlow Condensed Light 300 at size 448, pinned to
@fontsource/barlow-condensed@5.2.5. Labels use Roboto Condensed Bold 700 at
size 32, pinned to @fontsource/roboto-condensed@5.2.5. The degree sign is
explicitly included. LV_FONT_FMT_TXT_LARGE=1 is shared by MCU and native builds.
The historical 256-size asset remains in the tree but is unused by this face.

Regenerate with sh tools/generate_fonts.sh, using lv_font_conv@1.5.3. Both SIL
OFL licenses accompany the fonts in src/fonts/. Firmware builds consume the
bundled C assets without npm downloads. Dates support Russian, Ukrainian and
English; weather descriptions use English. Twelve-hour mode shows 01..12.

Native captures use deterministic fixture data, not device photos. Physical
panel behavior, backlight brightness and animation smoothness require the board.

# Analog face

Selected with `face = "analog"` in `[display]`; `digital` stays the default.
The top row is shared with the digital face. The bottom seconds scale and
the second counter are not created in this mode.

The dial is a rectangle centred at x=512, y=332 with half-extents 452 x 228,
so it spans x=60..964 and y=104..560. Each minute's mark sits where that
minute's ray from the centre meets the rectangle and is drawn perpendicular
to that edge: minute marks 3 x 12 px in #3A3936, hour marks 6 x 26 px in
#ECE8E0, and the 12/3/6/9 marks 8 x 34 px in the accent colour. The numerals
12, 3, 6 and 9 use Barlow Condensed Light at size 72 (`clock_dial_72`, only
the glyphs 1, 2, 3, 6 and 9) in the secondary colour, 72 px (12, 6) or 70 px
(3, 9) inside the edge along their ray.

Hand length follows the edge distance `e` along the hand's angle, so the
hands keep reaching towards the marks on the wide dial. Hour hand: 16 px,
rounded, from -24 to 0.58 * (e - 40). Minute hand: 9 px, rounded, from -28
to e - 44. Both are #ECE8E0 and move continuously. Second hand: 3 px accent
line from -44 to e - 6, with a 9 px counterweight from -34 to -58; it jumps
once per second. Hands are LVGL lines re-placed on their own bounding box,
so a tick only redraws the area a hand covers. The hub is a 20 x 20 accent
square with a 6 x 6 background-coloured centre, echoing the digital colon.
Hands are hidden until NTP time arrives, and they update on any change of
the displayed time, not only on a new second. The face ignores the
12/24-hour setting.

# Text faces

`face = "calendar"`, `"poster"` and `"terminal"` in `[display]`. Words,
weekdays and month names follow `locale` (Russian, Ukrainian or English);
the number words, unit agreement and colloquial phrases live in
`src/clock_words.c` and are covered by `make test-words`. Each label is only
rewritten when its text changes, so an unchanged frame draws nothing.

## Calendar

A paper page (#ECE8E0, 420 x 536 at 40,32, radius 6) with two 14 px binder
holes. On the page: the month name in 32 px Roboto Condensed Bold, #B8431A
(4.8:1 on the paper); the day of the month in PT Serif Bold 250
(`clock_serif_250`, digits only); the weekday; a rule; sunrise, sunset and
day length in 20 px bold (`clock_label_20`) in #5A5853. Sunrise and sunset
come from `src/clock_sun.c` (the "Almanac for Computers" equation, about two
minutes accurate) for the configured weather coordinates and the local UTC
offset, recalculated once per date. Polar days and nights show `--:--`.

Right of the page: HH and MM in Barlow Condensed Light 200
(`clock_digits_200`) with two 20 px accent dots as the colon, the colloquial
phrase in Roboto Condensed Light 36 (`clock_words_36`, e.g. "двадцать четыре
минуты двенадцатого", "пів на другу", "quarter to nine") and the weather.
The face shows minutes only, so a new second changes nothing on screen.

## Poster

The shared top row, then a stack: hour words in Roboto Condensed Black
(the largest of 120, 92 and 72 px that fits 924 px), the hour unit in Light
72 in the accent colour, minute words, the minute unit, and the seconds in
words in 32 px bold #5A5853. Each step is 88 % of the line height. The
poster fonts hold only the capitals, space, hyphen and apostrophe used by the
three languages.

## Terminal

JetBrains Mono. Prompts `clock@esp32:~$` are recoloured labels (accent user
and host, warm white `~`, grey command). `date` prints the local date with
the zone abbreviation from `strftime("%Z")`; `watch` shows HH:MM in JetBrains
Mono Bold 150 with `:SS` in #3A3936; `weather` prints the temperature and the
Open-Meteo condition in lower case. The last prompt has a 16 x 30 block cursor
that is shown on even seconds.

