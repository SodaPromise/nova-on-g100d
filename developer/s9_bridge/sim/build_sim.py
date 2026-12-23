"""Build only the Windows PC simulator from a local copy of NOVA."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

from preview_version import VERSION
from ui_port_sources import generate

HERE = Path(__file__).resolve().parent
OUT = HERE / "out"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--upstream", type=Path, required=True, help="NOVA repository or source archive root")
    parser.add_argument("--cc", default="gcc", help="64-bit MinGW-w64 GCC")
    parser.add_argument("--test", action="store_true", help="run the PC suite with the two LUT fixtures")
    parser.add_argument("--lut-pack", type=Path, help="local NOVALUTS.BIN fixture")
    parser.add_argument("--sample-lut", type=Path, help="local TEALORNG.CUB fixture")
    args = parser.parse_args()
    upstream = args.upstream.resolve() / "developer" / "src"
    if not (upstream / "ui.c").is_file():
        parser.error("Expected developer/src/ui.c in the upstream root.")
    if args.test:
        if any(not fixture or not fixture.is_file() for fixture in (args.lut_pack, args.sample_lut)):
            parser.error("--test requires both --lut-pack and --sample-lut.")
        os.environ["NOVA_TEST_LUT_PACK"] = str(args.lut_pack.resolve())
        os.environ["NOVA_TEST_SAMPLE_LUT"] = str(args.sample_lut.resolve())

    OUT.mkdir(exist_ok=True)
    subprocess.run([sys.executable, str(HERE / "gen_zh_font.py")], check=True)
    generate(upstream, OUT)
    original = ["filmdb.c", "looks.c", "lutc.c", "lut3d.c", "cube.c"]
    local = ["menu_g100d_port.c", "feat_g100d.c", "pages_g100d.c", "i18n_g100d.c",
             "sim_v9_dll.c","adapter.c","s9_g100d.c", "grain_host.c", "still_grain.c"]
    dll = OUT / ("test_port.dll" if args.test else "g100d_v9_sim.dll")
    flags = ["-DG100D_REGRESSION"] if args.test else []
    subprocess.run([
        args.cc, "-Wl,--export-all-symbols", "-O2", "-shared", "-Wno-pointer-to-int-cast",
         "-DCUBE_HOST", *flags,
        "-I", str(HERE), "-I", str(OUT), "-I", str(upstream),
        *(str(upstream / name) for name in original),
        *(str(HERE / name) for name in local), str(OUT / "can_g100d_generated.c"), str(OUT / "gfx_g100d_generated.c"), str(OUT / "ui_g100d_generated.c"), str(OUT / "assets.c"),
        "-o", str(dll),
    ], check=True)
    print(f"{VERSION} {dll}", flush=True)
    if args.test:
        # Start a fresh process so the DLL's C runtime inherits the fixture paths.
        subprocess.run([
            sys.executable, "-c",
            "import ctypes, sys; sys.exit(ctypes.CDLL(sys.argv[1]).test_port())",
            str(dll),
        ], cwd=OUT, check=True)


if __name__ == "__main__":
    main()
