#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise both launchers in a disposable tree with no game or player data."""
from pathlib import Path
import os
import shutil
import struct
import subprocess
import tempfile
import unittest


REPO = Path(__file__).resolve().parents[1]
BASE = b"ResGameHi=800x600x8\nResGameLo=320x200x8\nResMenu=800x600x8\n"


def header(path, size):
    # Only the signature and IHDR dimensions are inspected.
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + struct.pack(">I4sII", 13, b"IHDR", size, size))


class Launch(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="syndwars launcher ")
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.work = self.root / "analysis/work"
        self.port = self.work / "port"
        self.work.parent.mkdir()
        for name in ("avvia-gl.sh", "avvia-wide.sh", "analysis/verifica-installazione.py"):
            shutil.copy2(REPO / name, self.root / name)

    def launch(self, *args, backend="gl", status=0):
        result = subprocess.run(
            [self.root / f"avvia-{backend}.sh", *args],
            cwd=self.root.parent, env={"PATH": os.environ["PATH"], "HOME": str(self.root)},
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=10)
        self.assertEqual(result.returncode, status, result.stdout)
        return result.stdout

    def install(self):
        for folder in ("conf", "data", "language", "levels", "maps", "qdata", "sound"):
            (self.port / folder).mkdir(parents=True)
        (self.port / "config.ini").write_bytes(BASE)
        for backend in ("gl", "wide"):
            exe = self.work / backend / "syndwarsfx"
            exe.parent.mkdir()
            exe.write_text("""#!/bin/bash
echo "stub ${PWD##*/} ${XDG_CONFIG_HOME##*/} $SWFX_RADAR $SWFX_TEXT"
printf '<%s>' "$@"
""")
            exe.chmod(0o755)

    def test_before_build(self):
        for backend in ("gl", "wide"):
            self.assertIn("--verifica", self.launch("--help", backend=backend))
            self.assertIn("Eseguibile", self.launch("--verifica", backend=backend, status=1))
            self.assertIn("Eseguibile", self.launch(backend=backend, status=1))
        self.launch("--af=3", status=2)
        self.launch("640x480", status=2)
        self.assertFalse(self.work.exists())

    def test_read_only(self):
        self.install()
        for backend in ("gl", "wide"):
            self.assertIn("Gioco non avviato", self.launch("--verifica", backend=backend))
        self.assertFalse((self.work / "gl/1280x720").exists())
        self.assertFalse((self.work / "profiles-wide").exists())
        (self.port / "sound").rmdir()
        self.assertIn("sound", self.launch("--verifica", status=1))
        (self.port / "config.ini").unlink()
        self.assertIn("config.ini", self.launch(status=1))
        self.assertFalse((self.work / "gl/1280x720").exists())

    def test_packs(self):
        self.install()
        pack = self.root / "mods/custom"
        pack.mkdir(parents=True)
        (pack / "materiali.txt").write_text("# test\n0 0 0 32 32 strada.png vetro\n")
        (pack / "sprite.txt").write_text("frame 1 273 0 agente.png\n")
        opts = ("--texture=custom", "--sprite=custom", "--verifica")
        self.assertIn("strada.png", self.launch(*opts, status=1))
        header(pack / "strada.png", 256)
        header(pack / "agente.png", 256)
        self.assertIn("agente.png", self.launch(*opts, status=1))
        header(pack / "agente.png", 128)
        self.assertIn("Gioco non avviato", self.launch(*opts))
        self.assertFalse((self.work / "gl/1280x720").exists())

    def test_vga_base_poses(self):
        self.install()
        metro = self.root / "mods/metro"
        neon = self.root / "mods/neon"
        poses = metro / "impermeabile-vga"
        poses.mkdir(parents=True)
        neon.mkdir()
        (metro / "sprite.txt").write_text("frame 1 273 0 agente.png\n")
        (neon / "materiali.txt").write_text("0 0 0 32 32 strada.png\n")
        header(neon / "strada.png", 256)
        header(metro / "agente.png", 128)
        for prefix in ("sagoma", "zone", "arma0", "arma1"):
            for number in (*range(1, 49), *range(273, 281)):
                header(poses / f"{prefix}-{number}.png", 256)
        args = ("--verifica", "--vga", "--ambiente", "960x540")
        self.assertIn("224 PNG", self.launch(*args))
        (poses / "arma1-280.png").unlink()
        self.assertIn("arma1-280.png", self.launch(*args, status=1))
        self.assertFalse((self.work / "gl/960x540").exists())

    def test_resolution_only_and_native_arguments(self):
        self.install()
        for backend in ("wide", "gl"):
            for mode in ("960x540", "1280x720", "1920x1080"):
                out = self.launch(mode, "--radar=grande", "--testo-grande",
                                  "--", "-m", "0,1", "two words", backend=backend)
                self.assertIn(f"stub {mode} profiles-{backend} large large", out)
                self.assertIn("<-W><-H><-q><-m><0,1><two words>", out)
                run = self.work / backend / mode
                self.assertEqual((run / "config.ini").read_text().split(), [
                    f"ResGameHi={mode}x8", "ResGameLo=640x480x8", "ResMenu=640x480x8"])
                self.assertTrue((run / "maps").samefile(self.port / "maps"))
                self.assertFalse((run / "music").is_symlink())
        self.assertEqual((self.port / "config.ini").read_bytes(), BASE)

    def test_preserve_local_content(self):
        self.install()
        source = b'  resgameHI = 800x600x8\r\n\tRESMENU=none\r\n;ResMenu=keep\r\nSound="Max"'
        (self.port / "config.ini").write_bytes(source)
        run = self.work / "gl/1280x720"
        (run / "sound").mkdir(parents=True)
        (run / "config.ini.tmp").write_text("keep")
        (run / "music").symlink_to("optional")
        for _ in range(2):
            self.assertIn("<-W><-H><-q><-g>", self.launch())
        self.assertEqual(list((run / "sound").iterdir()), [])
        self.assertEqual(os.readlink(run / "music"), "optional")
        self.assertEqual((run / "config.ini.tmp").read_text(), "keep")
        self.assertEqual((self.port / "config.ini").read_bytes(), source)
        self.assertEqual((run / "config.ini").read_bytes(),
                         b';ResMenu=keep\r\nSound="Max"\nResGameHi=1280x720x8\n'
                         b'ResGameLo=640x480x8\nResMenu=640x480x8\n')
        (run / "config.ini").unlink()
        (run / "config.ini").symlink_to(self.port / "config.ini")
        self.launch("--verifica", status=1)
        self.launch(status=1)
        self.assertTrue((run / "config.ini").is_symlink())
        self.assertEqual((self.port / "config.ini").read_bytes(), source)

    def test_existing_paths(self):
        self.install()
        run = self.work / "gl/1280x720"
        run.symlink_to(self.port)
        self.launch("--verifica", status=1)
        self.launch(status=1)
        self.assertEqual((self.port / "config.ini").read_bytes(), BASE)
        run.unlink()
        run.mkdir()
        (run / "sound").symlink_to("missing")
        self.assertIn("sound", self.launch("--verifica", status=1))
        (run / "sound").unlink()
        (run / "sound").mkdir()
        (self.port / "sound").rmdir()
        self.assertIn("Gioco non avviato", self.launch("--verifica"))
        self.assertFalse((run / "config.ini").exists())


if __name__ == "__main__":
    unittest.main(verbosity=2)
