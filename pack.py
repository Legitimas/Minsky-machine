import argparse
import os
import secrets
import shutil
import tempfile
import zipfile
from pathlib import Path

MAGIC = b"MPK1"
KEY = 0xA7
EXTENSION = ".mpk"


def transform(data: bytes) -> bytes:
    return bytes(b ^ KEY for b in data)


def pack(folder: Path):
    folder = folder.resolve()

    if not folder.is_dir():
        raise ValueError(f"Not a directory: {folder}")

    output = folder.parent / (folder.name + EXTENSION)

    with tempfile.NamedTemporaryFile(suffix=".zip", delete=False) as tmp:
        temp_zip = Path(tmp.name)

    try:
        # Compress the folder while preserving its name.
        with zipfile.ZipFile(
            temp_zip, "w", compression=zipfile.ZIP_DEFLATED
        ) as archive:
            for file in folder.rglob("*"):
                if file.is_file():
                    archive.write(
                        file,
                        file.relative_to(folder.parent)
                    )

        # Encode ZIP data and prepend a custom signature.
        zip_data = temp_zip.read_bytes()
        encoded = MAGIC + transform(zip_data)

        output.write_bytes(encoded)

    finally:
        temp_zip.unlink(missing_ok=True)

    print(f"Created: {output}")


def unpack(package: Path):
    package = package.resolve()

    if not package.is_file():
        raise ValueError(f"File not found: {package}")

    data = package.read_bytes()

    if not data.startswith(MAGIC):
        raise ValueError("Invalid or unsupported package")

    zip_data = transform(data[len(MAGIC):])

    output = package.parent

    with tempfile.NamedTemporaryFile(suffix=".zip", delete=False) as tmp:
        temp_zip = Path(tmp.name)
        tmp.write(zip_data)

    try:
        with zipfile.ZipFile(temp_zip, "r") as archive:
            # Reject paths that could escape the output directory.
            for info in archive.infolist():
                target = (output / info.filename).resolve()

                if not target.is_relative_to(output.resolve()):
                    raise ValueError(
                        f"Unsafe archive path: {info.filename}"
                    )

            archive.extractall(output)

    finally:
        temp_zip.unlink(missing_ok=True)

    print(f"Extracted into: {output}")


def main():
    parser = argparse.ArgumentParser(
        description="Simple reversible ZIP packaging utility"
    )

    subparsers = parser.add_subparsers(dest="command", required=True)

    pack_parser = subparsers.add_parser("pack")
    pack_parser.add_argument("folder", type=Path)

    unpack_parser = subparsers.add_parser("unpack")
    unpack_parser.add_argument("package", type=Path)

    args = parser.parse_args()

    try:
        if args.command == "pack":
            pack(args.folder)
        else:
            unpack(args.package)

    except (OSError, ValueError, zipfile.BadZipFile) as e:
        parser.exit(1, f"Error: {e}\n")


if __name__ == "__main__":
    main()