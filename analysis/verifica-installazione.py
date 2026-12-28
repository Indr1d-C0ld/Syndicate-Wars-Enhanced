# SPDX-License-Identifier: GPL-3.0-or-later
"""Read-only checks for the local data layout used by the launchers."""
import os
from pathlib import Path
import struct
import sys


def check_images(folder, names, size):
    """Check only the PNG signature and dimensions. The renderer decodes pixels."""
    header = b"\x89PNG\r\n\x1a\n" + struct.pack(">I4sII", 13, b"IHDR", size, size)
    bad = []
    for name in names:
        path = folder / name
        try:
            if path.is_file():
                with path.open("rb") as stream:
                    if stream.read(len(header)) == header:
                        continue
        except OSError:
            pass
        bad.append(name)
    if bad:
        return [f"{folder} richiede PNG da {size}×{size}. File mancanti o non validi "
                f"({len(bad)}), per esempio {bad[0]}. Controlla il pacchetto grafico."]
    if not names:
        return [f"Nessuna immagine dichiarata in {folder}."]
    print(f"OK  {folder.name}  ·  {len(names)} PNG da {size}×{size}")
    return []


def check_manifest(folder, manifest, column, size):
    source = folder / manifest
    try:
        lines = source.read_text(encoding="utf-8").splitlines()
    except (OSError, UnicodeError):
        return [f"Impossibile leggere {source}."]
    names = set()
    for number, line in enumerate(lines, 1):
        fields = line.split()
        if not fields or fields[0].startswith("#"):
            continue
        if len(fields) <= column or any(x in fields[column] for x in ("/", "\\", "..", "\0")):
            return [f"Nome immagine non valido in {source}, riga {number}."]
        names.add(fields[column])
    return check_images(folder, sorted(names), size)


def check_graphics():
    errors = []
    env = os.environ
    if env.get("SWFX_GL_PACK"):
        errors.extend(check_manifest(Path(env["SWFX_GL_PACK"]), "materiali.txt", 5, 256))
    if env.get("SWFX_GL_ACTORS"):
        folder = Path(env["SWFX_GL_ACTORS"])
        errors.extend(check_manifest(folder, "sprite.txt", 4, 128))
        if env.get("SWFX_GL_SHAPES"):
            vga = env.get("SWFX_GL_VGA")
            base = folder / ("impermeabile-vga" if vga else "impermeabile")
            prefixes = ["sagoma", "zone"] + (["arma0", "arma1"] if vga else [])
            poses = [*range(1, 49), *range(273, 281)]
            names = [f"{prefix}-{pose}.png" for prefix in prefixes for pose in poses]
            errors.extend(check_images(base, names, 256))
    return errors


def main(backend, mode):
    root = Path("analysis/work")
    run = root / backend / mode
    binary = root / backend / "syndwarsfx"
    config = root / "port/config.ini"
    print(f"Verifica locale  ·  {backend}  ·  {mode}")
    errors = []
    if not binary.is_file() or not os.access(binary, os.X_OK):
        errors.append(f"Eseguibile mancante o non avviabile in {binary.parent}. Controlla la compilazione.")
    if not config.is_file() or not os.access(config, os.R_OK):
        errors.append(f"Configurazione mancante o illeggibile in {config}.")
    if run.is_dir() and config.parent.is_dir() and run.samefile(config.parent):
        errors.append(f"La cartella di avvio {run} coincide con i dati originali.")
    elif (run.exists() or run.is_symlink()) and not run.is_dir():
        errors.append(f"Cartella di avvio non utilizzabile in {run}.")
    generated = run / "config.ini"
    if generated.is_symlink() or (generated.exists() and not generated.is_file()):
        errors.append(f"Impossibile rigenerare {generated} senza sostituire un collegamento o un file speciale.")
    for name in ("conf", "data", "language", "levels", "maps", "qdata", "sound"):
        path = run / name
        if not path.exists() and not path.is_symlink():
            path = root / "port" / name
        if not path.is_dir() or not os.access(path, os.R_OK | os.X_OK):
            errors.append(f"Cartella mancante o non accessibile in {path}.")
    if backend == "gl":
        errors.extend(check_graphics())
    for message in errors:
        print(message, file=sys.stderr)
    if errors:
        return 1
    print("OK  Eseguibile, configurazione e cartelle dati presenti. Gioco non avviato.")
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
