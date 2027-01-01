#!/usr/bin/env python3
"""Stage the runtime tree for Android and apply the game's MD2ENC JSON format."""

from __future__ import annotations

import argparse
import hashlib
import hmac
import shutil
from pathlib import Path

MAGIC = b"MD2ENC\x01"
KEY = b"MD2-json-obfuscation-key-v1-32b!"


def encode_json(plain: bytes) -> bytes:
    mac = hmac.new(KEY, plain, hashlib.sha256).digest()
    cipher = bytes(
        value ^ KEY[index % len(KEY)] ^ ((index * 31 + 0x5A) & 0xFF) ^ ((index >> 3) & 0xFF)
        for index, value in enumerate(plain)
    )
    return MAGIC + mac + cipher


def prepare(source: Path, output: Path) -> None:
    for required in ("content", "detail", "default_config.json"):
        if not (source / required).exists():
            raise FileNotFoundError(f"Required asset source is missing: {source / required}")

    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True)
    shutil.copytree(source / "content", output / "content")
    shutil.copytree(source / "detail", output / "detail")
    shutil.copy2(source / "default_config.json", output / "default_config.json")

    for json_path in output.rglob("*.json"):
        data = json_path.read_bytes()
        if not data.startswith(MAGIC):
            json_path.write_bytes(encode_json(data))

    manifest_entries = []
    for file_path in sorted(path for path in output.rglob("*") if path.is_file()):
        relative = file_path.relative_to(output).as_posix()
        manifest_entries.append(f"{hashlib.sha256(file_path.read_bytes()).hexdigest()}  {relative}")
    manifest = ("\n".join(manifest_entries) + "\n").encode("utf-8")
    # asset_manifest.sha256 is consumed by MainActivity; manifest.sha256 is the
    # conventional build artifact requested by CI tooling. Neither hashes itself.
    (output / "asset_manifest.sha256").write_bytes(manifest)
    (output / "manifest.sha256").write_bytes(manifest)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-root", type=Path, default=Path(__file__).resolve().parent.parent / "hypersomnia")
    parser.add_argument("--output-dir", type=Path, default=Path(__file__).resolve().parent / "app/src/main/assets")
    args = parser.parse_args()
    prepare(args.source_root.resolve(), args.output_dir.resolve())
    print(f"Prepared encrypted Android assets in {args.output_dir.resolve()}")


if __name__ == "__main__":
    main()
