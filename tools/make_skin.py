#!/usr/bin/env python3
"""DualBank 2 skin (0.3.0): the rack filterbank's panel, drawn by tools/sherman_panel.py (shared with QuadBank).

The look follows photos of the hardware: a light grey aluminium front in a 19" rack (black rails with cage nuts, the
panel's ears and handles screwed to them), black knurled knobs with sky-blue caps on FREQ 1 / FREQ 2 and spun-aluminium
caps on the rotary selectors (Harmonics, the jack sources, LFO Sync / Mode, clock divide), square black push keys with a
red LED for every switch, printed black section plates and dark lettering.

Pages (function keys), every knob row = one Q-Link bank of four (RowTopDown), switches are touch keys in the bay at
the right (they stay parameters, so they can be automated):
  F1 FILTERS : FILTER 1 | FILTER 2 | INPUT (Input, Par<>Ser, Harmonics, FM) | OUTPUT (Volume, Byp<>Eff, AM, Feedback)
               keys: Effect, Limiter, Hi EQ, Sense, Track, Transpose, Channels
  F2 ENV LFO : ADSR | ENV AMOUNT (ADSR>F1, ADSR>F2, ADSR Speed, AR Speed) | AR / CLOCK (AR Attack, AR Release, Clk Div,
               Gate) | LFO (Speed, Depth, Sync, Mode)        keys: ADSR Mode, VCA, Clk Trig, Man Gate, Blk ADSR, Blk AR
  F3 PATCH   : JACKS (ADSR Trig, AR Trig, FM In, AM In) | FEEDBACK (Feedback, FB Tone, Noise, FB Path), the rear panel
  F4 BENT    : the circuit-bent board (tools/bent_board.py + tools/bent_spec.py); press F4 again for CALIB
DualBank SC Send: one SEND page (Gain, Channel, Source; Thru key).

Usage (tools/build_all.py runs it after the native build):
  make_skin.py <build/params.json> <out skins dir> [--preview <dir>] [--product "DualBank 2" | "DualBank SC Send"]
               [--marker-font sedgwick|<path>]
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(os.environ.get("MPC_SDK") or os.path.join(HERE, "..", "..", ".."), "tools"))
import sherman_panel as sp  # noqa: E402
import bent_board  # noqa: E402
import bent_spec   # noqa: E402

BIPOLAR = ["L-B-H 1", "L-B-H 2", "Corr 1", "Corr 2", "ADSR>F1", "ADSR>F2", "LFO Depth", "F1 Trim", "F2 Trim", "Gain"]
BX = sp.BAY_X + 6          # first key column in the switch bay

# Every knob's look (sherman_panel.INLAY). The hardware's own controls carry its colours, from its manual's colour key
# and photos of the panel: sky-blue caps on the cutoffs and HARMONICS, sky-blue lines on the LFO, yellow on the ADSR,
# teal-green on the levels, VCA and FM, orange on resonance and PAR <> SER, white on the balance knobs, red on the
# correction knobs. Controls the hardware does not have get the plugin family's own colours: violet for signal paths
# (jacks, feedback loop, sidechain), cobalt for time (speed scales, clock divide, gate, LFO sync / shape), gold for
# the factory trimmers; anodised caps mark selectors of our own.
STYLES = {
    # the hardware's
    "Freq 1": "cap_sky", "Freq 2": "cap_sky", "Harmonics": "cap_sky",
    "Reso 1": "stripe_orange", "Reso 2": "stripe_orange", "Par<>Ser": "stripe_orange",
    "L-B-H 1": "stripe_white", "L-B-H 2": "stripe_white", "Byp<>Eff": "stripe_white",
    "Corr 1": "stripe_red", "Corr 2": "stripe_red",
    "Attack": "stripe_yellow", "Decay": "stripe_yellow", "Sustain": "stripe_yellow", "Release": "stripe_yellow",
    "ADSR>F1": "stripe_yellow", "ADSR>F2": "stripe_yellow",
    "Input": "stripe_teal", "Volume": "stripe_teal", "AR Attack": "stripe_teal", "AR Release": "stripe_teal",
    "AM": "stripe_teal", "FM": "stripe_teal",
    "LFO Speed": "stripe_sky", "LFO Depth": "stripe_sky",
    # ours
    "ADSR Speed": "stripe_cobalt", "AR Speed": "stripe_cobalt", "Gate": "stripe_cobalt",
    "Clk Div": "anod_cobalt", "LFO Sync": "anod_cobalt", "LFO Mode": "anod_cobalt",
    "ADSR Trig": "anod_violet", "AR Trig": "anod_violet", "FM In": "anod_violet", "AM In": "anod_violet",
    "Feedback": "stripe_violet", "FB Tone": "stripe_violet", "Noise": "stripe_violet", "FB Path": "anod_violet",
    "Engine": "anod_gold", "Clk Ratio": "anod_gold", "Clk Feed": "stripe_gold", "Suppress": "stripe_gold",
    "F1 Trim": "stripe_gold", "F2 Trim": "stripe_gold", "Reso1 Max": "stripe_gold", "Reso2 Max": "stripe_gold",
    "Asymmetry": "stripe_gold", "Headroom": "stripe_gold", "Drift": "stripe_gold", "Hiss": "stripe_gold",
    # DualBank SC Send
    "Gain": "cap_violet", "Channel": "anod_violet", "Source": "anod_violet",
}


def filters_page():
    pg = sp.Page("FILTERS", "FILTERS")
    pg.row("FILTER 1", 0, [("Freq 1", "FREQ 1", "blue", "L"), ("Reso 1", "RESO 1", "black", "M"),
                           ("L-B-H 1", "L-B-H 1", "black", "M"), ("Corr 1", "CORR 1", "black", "M")], "LTC1060 · 12 dB|LP  BP  HP  NOTCH")
    pg.row("FILTER 2", 1, [("Freq 2", "FREQ 2", "blue", "L"), ("Reso 2", "RESO 2", "black", "M"),
                           ("L-B-H 2", "L-B-H 2", "black", "M"), ("Corr 2", "CORR 2", "black", "M")], "MORE RESONANCE|HARMONICS SLAVE")
    pg.row("INPUT", 2, [("Input", "INPUT", "black", "M", "num"), ("Par<>Ser", "PAR <> SER", "black", "M"),
                        ("Harmonics", "HARMONICS", "silver", "M"), ("FM", "FM", "black", "M", "num")], "DRIVE · ROUTING|FM = TRACK AMOUNT")
    pg.row("OUTPUT", 3, [("Volume", "VOLUME", "black", "M"), ("Byp<>Eff", "BYP <> EFF", "black", "M"),
                         ("AM", "AM", "black", "M", "num"), ("Feedback", "FEEDBACK", "black", "M", "num")], "VCA · AM · LOOP")
    y = 16
    pg.keys("Effect", BX, y, ["EFFECT"])
    pg.keys("Limiter", BX + 62, y, ["LIMIT"])
    rows = [("Hi EQ", ["BOOST", "FLAT", "CUT"], "HI EQ"), ("Sense", ["SENSI", "NORM", "LIMIT"], "SENSE"),
            ("Track", ["OFF", "TRACK", "LOW"], "TRACK"), ("Transpose", ["OFF", "+5TH", "+OCT"], "TRANSPOSE"),
            ("Channels", ["MONO", "STEREO", "SPLIT"], "CHANNELS")]
    for i, (n, lb, t) in enumerate(rows):
        pg.keys(n, BX, y + 98 + i * 88, lb, t)
    pg.deco(lambda im: sp.brand(im, sp.x1() - 14, 556, 22))
    return pg


def env_page():
    pg = sp.Page("ENV LFO", "ENV LFO")
    pg.row("ADSR", 0, [("Attack", "ATTACK", "black", "M", "num"), ("Decay", "DECAY", "black", "M", "num"),
                       ("Sustain", "SUSTAIN", "black", "M", "num"), ("Release", "RELEASE", "black", "M", "num")],
           "TRANSITION LEVEL|FOLLOW: A · SENS · R")
    pg.row("ENV AMOUNT", 1, [("ADSR>F1", "ADSR > F1", "black", "M"), ("ADSR>F2", "ADSR > F2", "black", "M"),
                             ("ADSR Speed", "ADSR SPEED", "black", "M"), ("AR Speed", "AR SPEED", "black", "M")],
           "DEPTH · POLARITY|TIME SCALE")
    pg.row("AR / CLOCK", 2, [("AR Attack", "AR ATTACK", "black", "M", "num"), ("AR Release", "AR RELEASE", "black", "M", "num"),
                             ("Clk Div", "CLOCK DIV", "silver", "M"), ("Gate", "GATE", "black", "M")], "VCA ENVELOPE|TEMPO TRIGGERS")
    pg.row("LFO", 3, [("LFO Speed", "SPEED", "black", "M"), ("LFO Depth", "DEPTH", "black", "M"),
                      ("LFO Sync", "SYNC", "silver", "M"), ("LFO Mode", "MODE", "silver", "M")], "LEFT: LFO · RIGHT: AUDIO|DEPTH LEFT: F1 INVERTED")
    pg.keys("ADSR Mode", BX, 30, ["ADSR", "FOLLOW"], "ENVELOPE")
    pg.keys("VCA", BX, 122, ["OPEN", "AR GATE"], "VCA")
    pg.keys("Clk Trig", BX, 214, ["OFF", "ADSR", "AR", "BOTH"], "CLOCK TRIGGER", pitch=60)
    pg.keys("Man Gate", BX, 306, ["GATE"])
    pg.keys("Blk ADSR", BX + 62, 306, ["BLK ADSR"])
    pg.keys("Blk AR", BX + 124, 306, ["BLK AR"])
    pg.deco(lambda im: sp.text(im, (BX - 2, 306 - 9), "MANUAL  ·  BLOCK AUDIO TRIGGERS", 13, sp.INK_DIM, anchor="lm", spacing=0.8))
    pg.deco(lambda im: sp.brand(im, sp.x1() - 14, 540, 26))
    return pg


def patch_page():
    pg = sp.Page("PATCH", "PATCH")
    pg.row("JACKS", 0, [("ADSR Trig", "TRIG ADSR", "silver", "M"), ("AR Trig", "TRIG AR", "silver", "M"),
                        ("FM In", "FM IN", "silver", "M"), ("AM In", "AM IN", "silver", "M")], "REAR INPUTS|SC 1-4 = SC SEND")
    pg.row("FEEDBACK", 1, [("Feedback", "FEEDBACK", "black", "M", "num"), ("FB Tone", "FB TONE", "black", "M", "num"),
                           ("Noise", "NOISE", "black", "M", "num"), ("FB Path", "FB PATH", "silver", "M")], "MAIN OUT > IN / FM|NOISE GENERATOR")

    def rear(im):
        # the rear panel as a printed patch strip: every source the JACKS knobs pick, as a socket
        sp.hairline(im, sp.x0() + 14, sp.BAY_X - 16, 312)
        sp.plate(im, sp.x0() + 18, 336, 168, 30, "REAR PANEL")
        sp.text(im, (sp.x0() + 20, 398), "SOURCES", 15, sp.INK, anchor="lm", spacing=1)
        js = [("INPUT", 360), ("SC 1", 440), ("SC 2", 520), ("SC 3", 600), ("SC 4", 680), ("ADSR", 780), ("MAIN", 860)]
        for lb, x in js:
            sp.jack(im, x, 398, lb)
        ins = [("TRIG ADSR", 360), ("TRIG AR", 470), ("FM IN", 580), ("AM IN", 690)]
        for lb, x in ins:
            sp.jack(im, x, 478, lb)
        sp.text(im, (sp.x0() + 20, 478), "INPUTS", 15, sp.INK, anchor="lm", spacing=1)
        sp.text(im, (360 - 18, 540), "SC 1-4: put DualBank SC Send on the key track and pick the same SC here.", 13,
                sp.INK_DIM, anchor="lm", semi=False)
        sp.text(im, (360 - 18, 558), "INPUT = the audio after the drive stage,  ADSR = this unit's envelope,"
                "  MAIN = the output (feedback into FM).", 13, sp.INK_DIM, anchor="lm", semi=False)
        sp.brand(im, sp.x1() - 14, 540, 26)
    pg.deco(rear)
    pg.deco(lambda im: sp.text(im, (BX - 2, 30), "SOURCES", 13, sp.INK_DIM, anchor="lm", spacing=0.8))
    pg.deco(lambda im: _legend(im, BX, 54))
    return pg


def _legend(im, x, y):
    lines = ["TRIG ADSR   Input · SC 1-4", "TRIG AR      Input · SC 1-4 · ADSR", "FM IN         Input · SC 1-4 · ADSR",
             "                    Main Out", "AM IN         Filter 2 · SC 1-4 · ADSR", "",
             "FB PATH      Input = loop round", "                    the drive; FM = the", "                    manual's MAIN > FM patch"]
    for i, ln in enumerate(lines):
        sp.text(im, (x, y + i * 19), ln, 13, sp.INK, anchor="lm", semi=False)


def calib_page():
    pg = sp.Page("CALIB", "BENT")
    pg.row("CLOCK", 0, [("Engine", "ENGINE", "silver", "M"), ("Clk Ratio", "CLK RATIO", "silver", "M"),
                        ("Clk Feed", "CLK FEED", "black", "S", "num"), ("Suppress", "SUPPRESS", "black", "S", "num")], "SWITCHED-CAP|CLOCK CHARACTER")
    pg.row("TRIM", 1, [("F1 Trim", "F1 TRIM", "black", "S"), ("F2 Trim", "F2 TRIM", "black", "S"),
                       ("Reso1 Max", "RESO 1 MAX", "black", "S", "num"), ("Reso2 Max", "RESO 2 MAX", "black", "S", "num")], "TRIMPOTS|BOTTOM FREQ · Q")
    pg.row("ANALOG", 2, [("Asymmetry", "ASYMMETRY", "black", "S", "num"), ("Headroom", "HEADROOM", "black", "S", "num"),
                         ("Drift", "DRIFT", "black", "S", "num"), ("Hiss", "HISS", "black", "S", "num")], "DRIVE · RAILS|DRIFT · NOISE FLOOR")

    def note(im):
        sp.plate(im, sp.x0() + 18, 498, 168, 30, "SERVICE")
        sp.text(im, (sp.x0() + 20, 548), "Factory trimmers: every curve the manual leaves open, to match a real unit by ear.",
                13, sp.INK_DIM, anchor="lm", semi=False)
        sp.text(im, (sp.x0() + 20, 566), "Hardware engine = sampled-data LTC1060 with clock tone;  Reference = clean.",
                13, sp.INK_DIM, anchor="lm", semi=False)
        sp.brand(im, sp.x1() - 14, 540, 26)
    pg.deco(note)
    return pg


def bent_page():
    pg = sp.Page("BENT", "BENT", brand=False)
    rows = bent_board.qlink_rows(bent_spec.SPEC)
    for row in rows:
        for n in row:
            sp.P(n)
    bdefs, bchildren, brects = bent_board.tui_page(bent_spec.SPEC, sp.H)
    bg = bent_board.render_page(bent_spec.SPEC)
    assets = bent_board.make_assets(bent_spec.SPEC)
    pg.custom = dict(defs=bdefs, children=bchildren, rects=brects, bg=bg, assets=assets, qrows=rows)
    return pg


def send_page():
    pg = sp.Page("SEND", "SEND")
    pg.row("SIDECHAIN", 1, [("Gain", "GAIN", "black", "L"), ("Channel", "CHANNEL", "silver", "M"),
                            ("Source", "SOURCE", "silver", "M")], "SEND THIS TRACK|TO SC 1-4")
    pg.keys("Thru", BX, ROWS_SEND_KEY, ["THRU"])

    def deco(im):
        sp.text(im, (BX + 66, ROWS_SEND_KEY + 18), "OFF = a silent ghost", 13, sp.INK_DIM, anchor="lm", semi=False)
        sp.text(im, (BX + 66, ROWS_SEND_KEY + 35), "trigger track", 13, sp.INK_DIM, anchor="lm", semi=False)
        sp.plate(im, sp.x0() + 18, 372, 168, 30, "RECEIVERS")
        for i, ln in enumerate(["On DualBank 2 or QuadBank, pick the same SC on a jack:",
                                "TRIG ADSR, TRIG AR, FM IN or AM IN (QuadBank: PATCH page, one row per bank).",
                                "The sidechain arrives 1-2 audio blocks late (about 3-6 ms at a 128-sample buffer)."]):
            sp.text(im, (sp.x0() + 20, 424 + i * 20), ln, 14, sp.INK_DIM, anchor="lm", semi=False)
        for k, x in enumerate((340, 420, 500, 580)):
            sp.jack(im, x, 500, "SC %d" % (k + 1))
        sp.brand(im, sp.x1() - 14, 540, 26)
    pg.deco(deco)
    return pg


ROWS_SEND_KEY = sp.ROWS[1] - 26


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("params")
    ap.add_argument("out")
    ap.add_argument("--preview")
    ap.add_argument("--product", default="DualBank 2")
    ap.add_argument("--marker-font", default="sedgwick")
    a = ap.parse_args()
    if a.marker_font != "sedgwick":
        bent_board.set_marker_font("slopdogz", a.marker_font)
    if a.product == "DualBank SC Send":
        sp.setup(a.params, "rack", "SC SEND", "SIDECHAIN FOR THE FILTERBANKS", bipolar=BIPOLAR, styles=STYLES)
        sp.build([send_page()], a.out, ["Gain", "Channel", "Source", "Thru"], a.preview, a.product)
        return
    sp.setup(a.params, "rack", "DUALBANK 2", "DUAL FILTERBANK  ·  RACK", bipolar=BIPOLAR, styles=STYLES)
    pages = [filters_page(), env_page(), patch_page(), bent_page(), calib_page()]
    sp.build(pages, a.out,
             ["Freq 1", "Reso 1", "Freq 2", "Reso 2", "L-B-H 1", "L-B-H 2", "Par<>Ser", "Input",
              "Attack", "Decay", "ADSR>F1", "LFO Speed", "LFO Depth", "FM", "AM", "Byp<>Eff"],
             a.preview, a.product)
    if a.preview:
        bg = pages[3].custom["bg"]
        bent_board.page_with_widgets(bg, bent_spec.SPEC, pages[3].custom["assets"], bent_spec.DEMO).convert("RGB").save(
            os.path.join(a.preview, "%s - BENT.png" % a.product))


if __name__ == "__main__":
    main()
