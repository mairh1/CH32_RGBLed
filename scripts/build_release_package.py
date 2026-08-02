#!/usr/bin/env python3
"""Build and verify the reproducible CH32_RGBled V2.1.0 firmware package."""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
import zipfile
from pathlib import Path


RELEASE_NAME = "CH32_RGBled-V2.1.0"
FIXED_ZIP_TIME = (1980, 1, 1, 0, 0, 0)
EXCLUDED_TOP_LEVEL = {".git", "dist", "obj", "release"}
EXCLUDED_SUFFIXES = {".o", ".d", ".elf", ".hex", ".map", ".lst", ".bin", ".log"}
ARTIFACTS = {
    "elf": "CH32L103F8U.elf",
    "hex": "CH32L103F8U.hex",
    "map": "CH32L103F8U.map",
    "lst": "CH32L103F8U.lst",
}
EVIDENCE_FILES = (
    "build-1.txt",
    "build-2.txt",
    "build-record.json",
    "contracts-validation.json",
    "elf-header.txt",
    "elf-symbols.txt",
    "firmware-gate.json",
    "header-probes.json",
    "integrity-check.json",
    "map-check.json",
    "size.txt",
    "toolchain-lock.json",
)


class PackageError(RuntimeError):
    pass


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def run_git(root: Path, *arguments: str) -> bytes:
    completed = subprocess.run(
        ["git", "-C", str(root), *arguments],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if completed.returncode != 0:
        detail = completed.stderr.decode("utf-8", errors="replace").strip()
        raise PackageError(detail or f"git {' '.join(arguments)} failed")
    return completed.stdout


def nul_paths(raw: bytes) -> set[str]:
    return {
        item.decode("utf-8", errors="surrogateescape").replace("\\", "/")
        for item in raw.split(b"\0")
        if item
    }


def source_paths(root: Path) -> list[Path]:
    candidates = nul_paths(run_git(root, "ls-files", "-z"))
    candidates |= nul_paths(run_git(root, "ls-files", "--others", "--exclude-standard", "-z"))
    selected: list[Path] = []
    for relative in sorted(candidates):
        parts = Path(relative).parts
        if not parts or parts[0].casefold() in EXCLUDED_TOP_LEVEL:
            continue
        if any(part.casefold() in {"__pycache__", ".pytest_cache"} for part in parts):
            continue
        path = root / relative
        if not path.is_file() or path.suffix.casefold() in EXCLUDED_SUFFIXES or path.suffix.casefold() == ".pyc":
            continue
        selected.append(path)
    if not selected:
        raise PackageError("source snapshot is empty")
    return selected


def json_bytes(value: object) -> bytes:
    return (json.dumps(value, ensure_ascii=False, indent=2, sort_keys=True) + "\n").encode("utf-8")


def entry_record(name: str, data: bytes) -> dict[str, object]:
    return {"path": name, "size": len(data), "sha256": sha256(data)}


def add_payload(payload: dict[str, bytes], name: str, data: bytes) -> None:
    normalized = name.replace("\\", "/")
    if normalized in payload:
        raise PackageError(f"duplicate package entry: {normalized}")
    payload[normalized] = data


def validate_release_inputs(root: Path) -> dict[str, object]:
    build_record_path = root / "release" / "V2.1.0" / "evidence" / "build-record.json"
    contract_path = root / "docs" / "ch32" / "hardware-contract.v1.json"
    try:
        build_record = json.loads(build_record_path.read_text(encoding="utf-8"))
        contract = json.loads(contract_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise PackageError(f"invalid release input: {exc}") from exc
    if build_record.get("exit_code") != 0 or build_record.get("deterministic") is not True:
        raise PackageError("build-record.json does not prove deterministic successful builds")
    if contract.get("acceptance", {}).get("claim") != "V3":
        raise PackageError("hardware contract acceptance claim is not V3")
    builds = build_record.get("builds")
    if not isinstance(builds, list) or len(builds) != 2:
        raise PackageError("build-record.json must contain exactly two builds")
    if builds[0].get("artifacts") != builds[1].get("artifacts"):
        raise PackageError("recorded build artifact hashes are not identical")
    return build_record


def build_payload(root: Path) -> tuple[dict[str, bytes], dict[str, object], dict[str, object]]:
    build_record = validate_release_inputs(root)
    payload: dict[str, bytes] = {}
    source_records: list[dict[str, object]] = []
    for path in source_paths(root):
        relative = path.relative_to(root).as_posix()
        data = path.read_bytes()
        archive_name = f"source/{relative}"
        add_payload(payload, archive_name, data)
        source_records.append(entry_record(relative, data))

    source_manifest = {
        "schema_version": "1.0",
        "release": "CH32_RGBled V2.1.0",
        "git_head": run_git(root, "rev-parse", "HEAD").decode("ascii").strip(),
        "git_branch": run_git(root, "rev-parse", "--abbrev-ref", "HEAD").decode("utf-8").strip(),
        "working_tree_snapshot": True,
        "files": source_records,
    }
    source_manifest_data = json_bytes(source_manifest)
    add_payload(payload, "metadata/source-manifest.json", source_manifest_data)

    recorded_hashes = build_record["builds"][1]["artifacts"]
    for key, filename in ARTIFACTS.items():
        path = root / "obj" / filename
        if not path.is_file():
            raise PackageError(f"firmware artifact missing: {path}")
        data = path.read_bytes()
        actual_hash = sha256(data)
        if actual_hash != recorded_hashes.get(key):
            raise PackageError(f"firmware artifact hash drift: {filename}")
        add_payload(payload, f"firmware/{RELEASE_NAME}.{key}", data)

    evidence_root = root / "release" / "V2.1.0" / "evidence"
    for filename in EVIDENCE_FILES:
        path = evidence_root / filename
        if not path.is_file():
            raise PackageError(f"release evidence missing: {path}")
        add_payload(payload, f"evidence/{filename}", path.read_bytes())

    release_manifest = {
        "schema_version": "1.0",
        "product": "CH32_RGBled",
        "firmware_version": "V2.1.0",
        "board_revision": "V1.1.0",
        "target": "CH32L103F8U6",
        "acceptance": "V3",
        "skill_baseline": "7685ca5e0c3435c49c619516bdc572071a96fb7a",
        "archive_format": "ZIP_STORED with fixed 1980-01-01 entry timestamps",
        "payload": [entry_record(name, payload[name]) for name in sorted(payload)],
    }
    add_payload(payload, "metadata/release-manifest.json", json_bytes(release_manifest))
    return payload, source_manifest, release_manifest


def write_archive(path: Path, payload: dict[str, bytes]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_STORED) as archive:
        for name in sorted(payload):
            info = zipfile.ZipInfo(name, date_time=FIXED_ZIP_TIME)
            info.compress_type = zipfile.ZIP_STORED
            info.external_attr = 0o100644 << 16
            archive.writestr(info, payload[name])


def verify_archive(path: Path, payload: dict[str, bytes]) -> None:
    with zipfile.ZipFile(path, "r") as archive:
        names = archive.namelist()
        if names != sorted(payload):
            raise PackageError("archive entry order or inventory mismatch")
        for name in names:
            data = archive.read(name)
            if data != payload[name]:
                raise PackageError(f"archive entry verification failed: {name}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project-root", default=".")
    parser.add_argument("--archive", default=f"dist/{RELEASE_NAME}.zip")
    args = parser.parse_args()
    try:
        root = Path(args.project_root).resolve()
        archive_path = (root / args.archive).resolve() if not Path(args.archive).is_absolute() else Path(args.archive).resolve()
        payload, source_manifest, release_manifest = build_payload(root)
        write_archive(archive_path, payload)
        verify_archive(archive_path, payload)

        metadata_root = root / "release" / "V2.1.0"
        metadata_root.mkdir(parents=True, exist_ok=True)
        (metadata_root / "source-manifest.json").write_bytes(json_bytes(source_manifest))
        (metadata_root / "release-manifest.json").write_bytes(json_bytes(release_manifest))
        archive_hash = sha256(archive_path.read_bytes())
        (metadata_root / "package.sha256").write_text(
            f"{archive_hash}  {archive_path.name}\n", encoding="ascii", newline="\n"
        )
        print(
            json.dumps(
                {
                    "status": "PASS",
                    "archive": str(archive_path),
                    "sha256": archive_hash,
                    "entry_count": len(payload),
                    "source_file_count": len(source_manifest["files"]),
                },
                ensure_ascii=False,
                indent=2,
            )
        )
        return 0
    except (OSError, PackageError, KeyError, TypeError, zipfile.BadZipFile) as exc:
        print(f"PACKAGE: FAIL - {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
