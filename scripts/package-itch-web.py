#!/usr/bin/env python3
"""Create an itch.io HTML ZIP from an existing Canis web export."""

import argparse
import json
from pathlib import Path
import re
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile

MAX_FILE_BYTES = 200_000_000
MAX_TOTAL_BYTES = 500_000_000
CHUNK_BYTES = 160 * 1024 * 1024
INDEX_SCRIPT = re.compile(
    r"""<script\b(?=[^>]*\bsrc\s*=\s*(?:"index\.js"|'index\.js'|index\.js)(?=\s|>))[^>]*>\s*</script\s*>""",
    re.IGNORECASE,
)

LOADER = """(() => {
    const base = document.currentScript.src;
    const parts = PARTS;
    const total = parts.reduce((sum, part) => sum + part.size, 0);
    const module = window.Module;
    let data = new Uint8Array(total);
    let loaded = 0;

    async function download(part) {
        const response = await fetch(new URL(part.name, base));
        if (!response.ok || !response.body) {
            throw new Error(`Could not download ${part.name} (HTTP ${response.status})`);
        }
        const reader = response.body.getReader();
        let offset = 0;
        while (true) {
            const { done, value } = await reader.read();
            if (done) break;
            if (offset + value.length > part.size) {
                throw new Error(`Unexpected data size for ${part.name}`);
            }
            data.set(value, part.offset + offset);
            offset += value.length;
            loaded += value.length;
            module.setStatus?.(`Downloading data… ${Math.floor(100 * loaded / total)}%`);
        }
        if (offset !== part.size) {
            throw new Error(`Incomplete download for ${part.name}`);
        }
    }

    module.setStatus?.("Downloading data…");
    Promise.all(parts.map(download)).then(() => {
        const previous = module.getPreloadedPackage;
        module.getPreloadedPackage = (name, size) => {
            if (new URL(name, base).pathname !== new URL("index.data", base).pathname) {
                return previous?.(name, size);
            }
            if (size !== total) throw new Error("The game data does not match this build");
            const buffer = data.buffer;
            data = null;
            module.getPreloadedPackage = previous;
            return buffer;
        };
        const script = document.createElement("script");
        script.src = new URL("index.js", base);
        script.onerror = () => module.setStatus?.("Could not load the game script.");
        document.body.append(script);
    }).catch(error => {
        console.error(error);
        module.setStatus?.(error.message);
    });
})();
"""


def package(export: Path, output: Path) -> None:
    export = export.resolve()
    output = output.resolve()
    if output.is_relative_to(export):
        raise ValueError("Place the ZIP outside the web export directory.")

    for name in ("index.html", "index.js", "index.wasm", "index.data"):
        if not (export / name).is_file():
            raise ValueError(f"Missing {name} in {export}")

    files = {p.relative_to(export).as_posix(): p for p in sorted(export.rglob("*")) if p.is_file()}
    files.pop("itch-upload.zip", None)
    sizes = {name: path.stat().st_size for name, path in files.items()}
    parts = []
    generated = {}
    if sizes["index.data"] > MAX_FILE_BYTES:
        if "itch-data.js" in files:
            raise ValueError("The export already contains itch-data.js.")
        data_size = sizes.pop("index.data")
        for offset in range(0, data_size, CHUNK_BYTES):
            part = {"name": f"index.data.part{len(parts) + 1}", "offset": offset,
                    "size": min(CHUNK_BYTES, data_size - offset)}
            if part["name"] in files:
                raise ValueError(f'The export already contains {part["name"]}.')
            parts.append(part)
            sizes[part["name"]] = part["size"]
        html, matches = INDEX_SCRIPT.subn('<script src="itch-data.js"></script>',
                                         files["index.html"].read_text(encoding="utf-8"))
        if matches != 1:
            raise ValueError("Expected one index.js script tag in index.html.")
        generated = {
            "index.html": html.encode("utf-8"),
            "itch-data.js": LOADER.replace("PARTS", json.dumps(parts), 1).encode("utf-8"),
        }
        sizes.update({name: len(data) for name, data in generated.items()})

    for name, size in sizes.items():
        if size > MAX_FILE_BYTES:
            raise ValueError(f"{name} exceeds itch.io's 200 MB per-file limit.")
        if len(name.encode("utf-8")) > 240:
            raise ValueError(f"{name} exceeds itch.io's filename length limit.")
    if len(sizes) > 1_000:
        raise ValueError("The ZIP would exceed itch.io's 1,000-file limit.")
    if sum(sizes.values()) > MAX_TOTAL_BYTES:
        raise ValueError("The extracted build would exceed itch.io's 500 MB total limit.")

    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=output.parent, suffix=".zip", delete=False) as handle:
        temp = Path(handle.name)
    try:
        with ZipFile(temp, "w", ZIP_DEFLATED, compresslevel=3) as archive:
            for name, path in files.items():
                if name in generated:
                    archive.writestr(name, generated[name])
                elif not parts or name != "index.data":
                    archive.write(path, name)
            if parts:
                archive.writestr("itch-data.js", generated["itch-data.js"])
                with files["index.data"].open("rb") as source:
                    for part in parts:
                        with archive.open(part["name"], "w") as target:
                            remaining = part["size"]
                            while remaining:
                                data = source.read(min(1024 * 1024, remaining))
                                if not data:
                                    raise ValueError("index.data changed while packaging.")
                                target.write(data)
                                remaining -= len(data)
                    if source.read(1):
                        raise ValueError("index.data changed while packaging.")
        temp.replace(output)
    finally:
        temp.unlink(missing_ok=True)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path, help="Directory containing index.html")
    parser.add_argument("output", type=Path, help="Destination ZIP outside the export directory")
    args = parser.parse_args()
    try:
        package(args.export, args.output)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print(args.output.resolve())


if __name__ == "__main__":
    main()
