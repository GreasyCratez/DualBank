#!/usr/bin/env python3
"""DualBank 2: test, build and check both plugins (DualBank 2 and DualBank SC Send) with Akai's MPC Plugin SDK.

    python tools/build_all.py          DSP tests, then for each plugin: native build, rack-panel skin + previews
                                       (tools/make_skin.py), native + arm32 + arm64, validation (any validator
                                       warning fails the build), host_sim; dist/ zips
    python tools/build_all.py test     DSP tests only

Run it with a Python that has Pillow (the skin is drawn from code). The project lives in <sdk>/plugins/DualBank 2, with
the companion plugin in its "DualBank SC Send" subfolder; set MPC_SDK=/path/to/mpc-plugin-builder-sdk to build it from
anywhere else. Works on Windows, macOS and Linux. On Linux / WSL, tools/check_linux.sh adds the sanitizer checks, the
arm32 libc-import check and the end-to-end sidechain test with the two real libraries.
"""
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)
SDK = os.path.abspath(os.environ.get("MPC_SDK") or os.path.join(PROJ, "..", ".."))
PLUGINS = [   # (project folder, .so slug, product name)
    (PROJ, "dualbank-2", "DualBank 2"),
    (os.path.join(PROJ, "DualBank SC Send"), "dualbank-sc-send", "DualBank SC Send"),
]


def step(title, cmd, cwd=None):
    print("== " + title, flush=True)
    r = subprocess.call(cmd, cwd=cwd)
    if r != 0:
        sys.exit("FAILED: " + title)


def build_plugin(proj, slug, product):
    build = [sys.executable, os.path.join(SDK, "tools", "build.py"), proj]
    shutil.rmtree(os.path.join(proj, "skins"), ignore_errors=True)
    step("%s: native build (parameter list for the skin)" % product, build + ["--target", "native"])
    step("%s: rack-panel skin" % product,
         [sys.executable, os.path.join(HERE, "make_skin.py"), os.path.join(proj, "build", "params.json"),
          os.path.join(proj, "skins"), "--preview", os.path.join(PROJ, "docs", "skin-preview"), "--product", product])
    print("== %s: native + arm32 + arm64, validate" % product, flush=True)
    r = subprocess.run(build, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    with open(os.path.join(proj, "build", "validate.log"), "w", encoding="utf-8") as f:
        f.write(r.stdout)
    print(r.stdout)
    if r.returncode != 0:
        sys.exit("FAILED: %s: native + arm32 + arm64, validate (log: build/validate.log)" % product)
    warns = [ln for ln in r.stdout.splitlines() if re.search(r"\bWARN", ln)]
    if warns:
        sys.exit("FAILED: %s: %d validator warning(s), see above and build/validate.log" % (product, len(warns)))
    ext = ".dll" if os.name == "nt" else (".dylib" if sys.platform == "darwin" else ".so")
    host = os.path.join(SDK, ".sdk-tools", "host_sim" + (".exe" if os.name == "nt" else ""))
    step("%s: host_sim (the MPC host's load sequence and quirks)" % product,
         [host, os.path.join(proj, "build", "native", slug + ext), "test", "--wav", os.path.join(proj, "build", "test.wav")])


def main():
    if not os.path.isfile(os.path.join(SDK, "tools", "build.py")):
        sys.exit("No MPC Plugin SDK at %s: put this folder in <sdk>/plugins/ or set MPC_SDK." % SDK)
    step("DSP tests (engine + sidechain bus)", [sys.executable, os.path.join(HERE, "run_tests.py")])
    if len(sys.argv) > 1 and sys.argv[1] == "test":
        return
    for proj, slug, product in PLUGINS:
        build_plugin(proj, slug, product)
    dist = os.path.join(PROJ, "dist")
    shutil.rmtree(dist, ignore_errors=True)
    for proj, slug, product in PLUGINS:
        step("%s: package (dist/)" % product, [sys.executable, os.path.join(SDK, "tools", "package.py"), proj, "--out", dist])
    print("\nOutput:")
    for proj, slug, product in PLUGINS:
        print("  " + os.path.join(proj, "build", "GreasyCratez - VST - " + product))


if __name__ == "__main__":
    main()
