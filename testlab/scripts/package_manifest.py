"""Generate and verify a deterministic SHA-256 package manifest for a build directory."""

from __future__ import annotations

import argparse
import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path


def sha256_file(path: Path) -> str:
    """Compute the lowercase hex SHA-256 digest of a file."""
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def collect_files(
    build_dir: Path,
    patterns: list[str] | None = None,
    recursive: bool = False,
) -> list[Path]:
    """Collect matching files in build_dir, deduplicated and sorted by relative POSIX path."""
    if not build_dir.is_dir():
        raise FileNotFoundError(f"Build directory not found: {build_dir}")

    active_patterns = patterns if patterns else ["*"]
    found: dict[str, Path] = {}
    for pattern in active_patterns:
        iterator = build_dir.rglob(pattern) if recursive else build_dir.glob(pattern)
        for path in iterator:
            if path.is_file():
                rel = path.relative_to(build_dir).as_posix()
                found[rel] = path

    return [found[key] for key in sorted(found)]


def build_manifest(
    build_dir: Path,
    patterns: list[str] | None = None,
    recursive: bool = False,
) -> dict:
    """Build a JSON-serializable SHA-256 manifest for files matching patterns in build_dir."""
    active_patterns = list(patterns) if patterns else ["*"]
    files = collect_files(build_dir, active_patterns, recursive=recursive)

    entries = []
    total_bytes = 0
    for path in files:
        size = path.stat().st_size
        total_bytes += size
        entries.append(
            {
                "path": path.relative_to(build_dir).as_posix(),
                "size": size,
                "sha256": sha256_file(path),
            }
        )

    return {
        "schema_version": 1,
        "generated_at_utc": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "patterns": active_patterns,
        "recursive": recursive,
        "file_count": len(entries),
        "total_bytes": total_bytes,
        "files": entries,
    }


def format_sha256sums(manifest: dict) -> str:
    """Format manifest entries as standard sha256sum lines."""
    lines = [f"{entry['sha256']}  {entry['path']}" for entry in manifest["files"]]
    return "\n".join(lines) + ("\n" if lines else "")


def verify_manifest(
    build_dir: Path,
    manifest: dict,
    strict: bool = False,
) -> tuple[list[str], list[str], list[str]]:
    """Verify files in build_dir against a manifest.

    Returns (missing, mismatched, extra).
    """
    if not build_dir.is_dir():
        raise FileNotFoundError(f"Build directory not found: {build_dir}")

    expected = {entry["path"]: entry for entry in manifest["files"]}
    missing: list[str] = []
    mismatched: list[str] = []

    for rel, entry in sorted(expected.items()):
        target = build_dir / rel
        if not target.is_file():
            missing.append(rel)
            continue
        actual_size = target.stat().st_size
        actual_sha = sha256_file(target)
        if actual_size != entry["size"] or actual_sha != entry["sha256"]:
            mismatched.append(rel)

    extra: list[str] = []
    if strict:
        patterns = manifest.get("patterns") or ["*"]
        recursive = bool(manifest.get("recursive", False))
        current = {
            p.relative_to(build_dir).as_posix()
            for p in collect_files(build_dir, patterns, recursive=recursive)
        }
        extra = sorted(current - set(expected.keys()))

    return missing, mismatched, extra


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Generate or verify a SHA-256 package manifest.")
    parser.add_argument("--dir", type=Path, required=True, help="Target build directory.")
    parser.add_argument(
        "--include",
        nargs="+",
        default=["*.dll", "*.exe"],
        help="Glob patterns to include (default: *.dll *.exe).",
    )
    parser.add_argument("--recursive", action="store_true", help="Recurse into subdirectories.")
    parser.add_argument("--out", type=Path, help="Write JSON manifest to this path.")
    parser.add_argument("--sha256sums", type=Path, help="Write SHA256SUMS text file to this path.")
    parser.add_argument("--verify", type=Path, help="Verify --dir against an existing JSON manifest.")
    parser.add_argument("--strict", action="store_true", help="With --verify, also fail on extra matching files.")
    args = parser.parse_args(argv)

    if args.verify:
        manifest = json.loads(args.verify.read_text(encoding="utf-8"))
        missing, mismatched, extra = verify_manifest(args.dir, manifest, strict=args.strict)
        print(
            f"verified={len(manifest['files'])} missing={len(missing)} "
            f"mismatched={len(mismatched)} extra={len(extra)}"
        )
        return 0 if not (missing or mismatched or extra) else 1

    manifest = build_manifest(args.dir, patterns=args.include, recursive=args.recursive)
    payload = json.dumps(manifest, indent=2) + "\n"
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(payload, encoding="utf-8")
    else:
        print(payload, end="")

    if args.sha256sums:
        args.sha256sums.parent.mkdir(parents=True, exist_ok=True)
        args.sha256sums.write_text(format_sha256sums(manifest), encoding="utf-8")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
