"""bent_spec.py - DualBank 2's BENT page: what goes on the red board (drawn by tools/bent_board.py).

The board is the filter bank's heart: two LTC1060 switched-capacitor filters (U1 = FILTER 1, U2 = FILTER 2), the
clock oscillator that drives them (U3 with its crystal), the envelope/LFO quad op-amp (U5) and the TL072 that buffers
everything off the +-15 V rails (U4). The bends:
  CLK SKEW  a trimpot in the clock oscillator          -> the clock is detuned from the cutoff: aliasing, whine
  TOUCH     two brass body contacts on the FREQ network -> the cutoff wobbles under a finger, 50 Hz hum gets in
  LOOP      an alligator lead from OUT back to IN       -> MS-20 style feedback through a saturator, up to a scream
  CHAOS     a bodge wire between the ENV and LFO pins   -> the envelope speeds the LFO, the LFO retriggers the env
  LEAK      a bleeder across the hold cap               -> the cutoff droops while a note holds, snaps back on a hit
  X-FM      two wires crossed between the filters       -> each filter's output sweeps the other's cutoff
  RAIL      the op-amp supply: +-15 V / 9 V / starved   -> lower, lopsided clipping, drifting bias, sputter
  BEND      the toggle that switches all of it in (down = the stock unit)
"""

import bent_board as bb

U1 = (420, 300)     # LTC1060, filter 1
U2 = (760, 300)     # LTC1060, filter 2
U3 = (214, 300)     # clock oscillator
Y1 = (214, 222)     # its crystal
U5 = (1100, 262)    # envelope / LFO quad op-amp
U4 = (1004, 356)    # TL072 on the rails


def parts(d, lyr):
    _ = lyr
    # the two filters
    bb.dip(d, U1[0], U1[1], 20, 190, 56, ["LTC1060", "FILTER 1"], print_size=15)
    bb.silk_text(d, (U1[0] - 105, U1[1] + 50), "U1", 14)
    bb.dip(d, U2[0], U2[1], 20, 190, 56, ["LTC1060", "FILTER 2"], print_size=15)
    bb.silk_text(d, (U2[0] - 105, U2[1] + 50), "U2", 14)
    # IN / OUT pads the Loop lead bites on
    bb.silk_text(d, (U1[0] - 132, U1[1] - 6), "IN", 14, anchor="mm")
    bb.solder_joint(d, U1[0] - 132, U1[1] + 14, 6)
    bb.silk_text(d, (U2[0] + 132, U2[1] - 6), "OUT", 14, anchor="mm")
    bb.solder_joint(d, U2[0] + 132, U2[1] + 14, 6)
    # the clock: oscillator, crystal, the SKEW trimpot
    bb.dip(d, U3[0], U3[1], 8, 64, 40, ["CLK", "OSC"], print_size=11)
    bb.silk_text(d, (U3[0] - 44, U3[1] + 40), "U3", 13)
    bb.crystal(d, Y1[0], Y1[1], "1.000")
    bb.silk_text(d, (Y1[0] + 34, Y1[1] - 22), "Y1", 13)
    bb.trimpot(d, 106, 256, 28, 30)
    bb.silk_text(d, (106, 282), "SKEW", 12, anchor="mm")
    # TOUCH: two body contacts on the FREQ network
    bb.body_contact(d, 452, 210)
    bb.body_contact(d, 512, 210)
    # envelope / LFO quad
    bb.dip(d, U5[0], U5[1], 14, 120, 40, ["TL074", "ENV/LFO"], print_size=12)
    bb.silk_text(d, (U5[0] - 78, U5[1] + 36), "U5", 13)
    # rails: TL072 + the two rail caps
    bb.dip(d, U4[0], U4[1], 8, 64, 38, ["TL072"], print_size=12)
    bb.silk_text(d, (U4[0] - 50, U4[1] + 30), "U4", 13)
    bb.electrolytic(d, 1092, 356, 14, "+15")
    bb.electrolytic(d, 1150, 356, 14, "-15")
    # LEAK: the hold cap and the bleeder soldered across it
    bb.film_box(d, 250, 420, 46, 20, "1u")
    bb.resistor(d, 222, 278, 448)
    bb.silk_text(d, (250, 396), "C7", 13, anchor="mm")
    # X-FM: the cross-over point
    bb.ceramic(d, 590, 398, 9, "10n")


def on_tape(d, lyr):
    _ = lyr


PRODUCT = "DualBank 2"
TABS = ["FILTERS", "ENV LFO", "PATCH", "BENT"]
ACTIVE = 3
DEMO = {"Clk Skew": (0.45, "26:1"), "Touch": (0.6, "60 %"), "Loop": (0.3, "30 %"), "Chaos": (0.0, "Off"),
        "Leak": (0.5, "50 %"), "X-FM": (0.35, "35 %"), "Rail": (1, ""), "Bend": (1, "")}

SPEC = dict(
    mask="red",
    title="DUALBANK 2",
    rev="REV GC-6",
    mascot=("tank", 30, 336, 0.6),
    seed=6,
    top=[
        dict(kind="knob", param="Clk Skew", name="Clk Skew", to=(106, 240), pad_dx=100),
        dict(kind="knob", param="Touch", name="Touch", to=(482, 228)),
        dict(kind="knob", param="Loop", name="Loop", to=(802, 258)),
        dict(kind="knob", param="Chaos", name="Chaos", to=(1122, 228)),
    ],
    bottom=[
        dict(kind="knob", param="Leak", name="Leak", to=(250, 460), pad_dx=227),
        dict(kind="knob", param="X-FM", name="X-FM", to=(590, 410), pad_dx=247),
        dict(kind="seg", param="Rail", name="Rail", options=["±15V", "9V", "Starve"]),
        dict(kind="toggle", param="Bend", name="BEND"),
    ],
    traces=[
        [(Y1[0], Y1[1] + 12), (Y1[0], 268)],                          # Y1 -> U3
        [(U3[0] + 44, 292), (290, 292), (306, 276), (325, 276)],         # clock -> U1
        [(U3[0] + 44, 308), (296, 308), (312, 324), (325, 324)],
        [(515, 286), (565, 286), (581, 270), (665, 270)],                # U1 -> U2
        [(515, 314), (665, 314)],
        [(855, 286), (920, 286), (936, 270), (1040, 270)],               # U2 <-> ENV/LFO
        [(855, 330), (950, 330), (966, 346), (972, 346)],                # U2 -> rails
        [(1036, 356), (1078, 356)],
    ],
    parts=parts,
    tape=[(770, 458, 220, 40, -2, 31)],
    on_tape=on_tape,
    wires=[
        ((116, 250), (150, 222), (170, 240), (U3[0] - 20, U3[1] - 20), (240, 200, 40)),   # SKEW trimpot -> clock
        ((452, 210), (430, 240), (400, 250), (380, 268), (236, 236, 236)),                  # finger -> FREQ 1
        ((512, 210), (600, 196), (720, 220), (740, 268), (236, 236, 236)),                  # finger -> FREQ 2
        ((480, 332), (560, 360), (640, 230), (700, 268), (60, 160, 236)),                   # X-FM: F1 out -> F2 freq
        ((480, 268), (560, 230), (640, 360), (700, 332), (80, 200, 90)),                    # X-FM: F2 out -> F1 freq
        ((1070, 238), (1060, 196), (1150, 196), (1140, 238), (240, 200, 40)),               # CHAOS: ENV <-> LFO
    ],
    leads=[((U2[0] + 132, U2[1] + 14), (U1[0] - 132, U1[1] + 14), 90, 90, (220, 40, 40), 30)],
    glue=[(590, 300, 16, 12)],
    kapton=[(282, 430, 30, 13, 14, 21)],
    sticker=(1196, 172),
    notes=[
        (168, 160, "detune the clock", 19, -3),
        (536, 158, "touch me", 20, 3),
        (846, 182, "out -> in", 20, -2),
        (994, 160, "chaos!", 21, 4),
        (300, 412, "leaky caps", 19, -4),
        (610, 410, "cross-feed", 19, 3),
        (720, 446, "starve it", 20, -3),
        (1086, 456, "flip it", 20, -5),
    ],
    arrows=[],
    skulls=[(1238, 236, 10)],
    stars=[(44, 196), (1246, 300)],
    tag=(470, 430),
    legend=(846, 404),
)
