"""
Set or verify the release fields of `CITATION.cff`.

Usage:
    python dev/update-citation.py --version 0.6.0 [--date 2026-12-15]
    python dev/update-citation.py --check [--expect v0.6.0]

Pybes3 has no version bump commit: the version comes from the git tag, which is
created only after the metadata is already on `main`. A release therefore starts
here, not after the tag. `--version` writes the release that is being prepared,
and `--check` fails when `CITATION.cff` names an older release than the newest
tag, which is what happens when a release is tagged without preparing the
metadata first. `--expect` additionally requires the file to name exactly the tag
that is being published, so a tag created while the metadata is prepared for a
later release is refused as well. The `Validate citation metadata` and `Upload
Python Package` workflows run `--check`, so a stale file stops the upload to
PyPI.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from datetime import date
from pathlib import Path

CITATION = Path(__file__).resolve().parents[1] / "CITATION.cff"

RELEASE_VERSION = re.compile(r"^\d+\.\d+\.\d+$")
RELEASE_DATE = re.compile(r"^\d{4}-\d{2}-\d{2}$")


def git(*args: str) -> str:
    """
    Run git in the repository and return its trimmed standard output.

    Parameters:
        args: The git arguments, for example `("describe", "--tags")`.

    Returns:
        The output of the command without surrounding whitespace.

    Raises:
        SystemExit: When git fails, for example because the repository has no tag.
    """
    try:
        result = subprocess.run(
            ["git", *args],
            cwd=CITATION.parent,
            capture_output=True,
            check=True,
            text=True,
        )
    except (OSError, subprocess.CalledProcessError) as error:
        detail = getattr(error, "stderr", "") or str(error)
        raise SystemExit(f"git {' '.join(args)} failed: {detail.strip()}") from error
    return result.stdout.strip()


def newest_tag() -> str:
    """
    Get the newest release tag of the repository.

    The tags are version-sorted instead of taken from `git describe` so that a
    tag the current commit cannot reach still counts as released.

    Returns:
        The tag name, for example `v0.5.8`.

    Raises:
        SystemExit: When the repository has no tag at all.
    """
    tags = git("tag", "--sort=-v:refname").split()
    if not tags:
        raise SystemExit("the repository has no tag to compare CITATION.cff with")
    return tags[0]


def version_key(version: str) -> tuple[int, ...]:
    """
    Turn a release version into a tuple of integers that can be compared.

    Parameters:
        version: A version such as `0.6.0` or `v0.6.0rc1`; non-numeric leading
            parts of a component count as zero, so suffixes are ignored.

    Returns:
        The numeric components of the version, for example `(0, 6, 0)`.
    """
    key = []
    for component in version.strip().removeprefix("v").split("."):
        digits = re.match(r"\d+", component)
        key.append(int(digits.group()) if digits else 0)
    return tuple(key)


def is_older(version: str, other: str) -> bool:
    """
    Tell whether one release version is older than another.

    Parameters:
        version: The version to test.
        other: The version to compare with.

    Returns:
        `True` when `version` is older than `other`, and `False` otherwise.
        Missing components count as zero, so `0.6` equals `0.6.0`.
    """
    left, right = version_key(version), version_key(other)
    size = max(len(left), len(right))
    return left + (0,) * (size - len(left)) < right + (0,) * (size - len(right))


def read_fields(text: str) -> dict[str, str]:
    """
    Read the `version` and `date-released` values out of a CFF document.

    Parameters:
        text: The current content of `CITATION.cff`.

    Returns:
        A mapping from the two field names to their values.

    Raises:
        SystemExit: When `text` has no line for one of the two fields.
    """
    fields = {}
    for field in ("version", "date-released"):
        match = re.search(rf'^{field}:\s*"?(?P<value>[^"\s]*)"?\s*$', text, re.M)
        if match is None:
            raise SystemExit(f"CITATION.cff has no `{field}` line")
        fields[field] = match.group("value")
    return fields


def with_release_fields(text: str, version: str, released: str) -> str:
    """
    Set the `version` and `date-released` lines of a CFF document.

    Parameters:
        text: The current content of `CITATION.cff`.
        version: The version to write.
        released: The release date to write, in `YYYY-MM-DD` form.

    Returns:
        The content with both fields replaced. The values are quoted so that
        they stay strings and are not retyped by the YAML parser.

    Raises:
        SystemExit: When `text` has no line for one of the two fields.
    """
    for field, value in (("version", version), ("date-released", released)):
        text, count = re.subn(
            rf"^{field}:.*$", f'{field}: "{value}"', text, count=1, flags=re.M
        )
        if count != 1:
            raise SystemExit(f"CITATION.cff has no `{field}` line to update")
    return text


def check(text: str, expected: str | None = None) -> int:
    """
    Report whether the metadata already covers the newest tag.

    Parameters:
        text: The current content of `CITATION.cff`.
        expected: The tag that is about to be published. When given, the file
            must name exactly this release.

    Returns:
        The process exit status: 0 when the metadata is at or ahead of the newest
        tag and names `expected`, and 1 otherwise.
    """
    tag = newest_tag()
    released = tag.removeprefix("v")
    current = read_fields(text)["version"]

    if expected is not None:
        wanted = expected.strip().removeprefix("v")
        if is_older(current, wanted) or is_older(wanted, current):
            print(
                f"CITATION.cff names {current}, but v{wanted} is being released; "
                f"prepare the metadata for {wanted} and merge it before tagging",
                file=sys.stderr,
            )
            return 1
    if is_older(current, released):
        print(
            f"CITATION.cff names {current}, but {tag} is already released; run "
            f"`python dev/update-citation.py --version <next>` and merge it "
            f"before tagging",
            file=sys.stderr,
        )
        return 1
    if is_older(released, current):
        print(f"CITATION.cff is prepared for {current}, newest tag is {tag}")
    else:
        print(f"CITATION.cff matches the newest tag: {tag}")
    return 0


def parse_args(argv: list[str]) -> argparse.Namespace:
    """
    Parse the command line.

    Parameters:
        argv: The command line arguments that follow the script name.

    Returns:
        The parsed arguments, with `check`, `version` and `date` attributes.
    """
    parser = argparse.ArgumentParser(
        description="Set or verify the release fields of CITATION.cff.",
    )
    parser.add_argument(
        "--version",
        help="release version to write, for example 0.6.0 (before tagging)",
    )
    parser.add_argument(
        "--date",
        help="release date to write, YYYY-MM-DD (default: today)",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="verify that CITATION.cff is not older than the newest tag",
    )
    parser.add_argument(
        "--expect",
        metavar="TAG",
        help="require that CITATION.cff names exactly this tag (with --check)",
    )
    args = parser.parse_args(argv)

    if args.check and args.version:
        parser.error("--version and --check are mutually exclusive")
    if args.date and not args.version:
        parser.error("--date only applies together with --version")
    if args.expect and not args.check:
        parser.error("--expect only applies together with --check")
    if not args.check and not args.version:
        parser.error("one of --version or --check is required")

    if args.version is not None:
        args.version = args.version.strip().removeprefix("v")
        if not RELEASE_VERSION.fullmatch(args.version):
            parser.error(f"--version is not X.Y.Z: {args.version}")
    if args.date:
        if not RELEASE_DATE.fullmatch(args.date):
            parser.error(f"--date is not YYYY-MM-DD: {args.date}")
        try:
            date.fromisoformat(args.date)
        except ValueError:
            parser.error(f"--date is not a calendar date: {args.date}")
    return args


def main(argv: list[str]) -> int:
    """
    Write the release fields or verify them against the newest tag.

    Parameters:
        argv: The command line arguments that follow the script name.

    Returns:
        The process exit status: 0 on success, and 1 when `--check` finds a file
        that is older than the newest tag.
    """
    args = parse_args(argv)
    text = CITATION.read_text(encoding="utf-8")

    if args.check:
        return check(text, args.expect)

    released = args.date or date.today().isoformat()
    CITATION.write_text(with_release_fields(text, args.version, released), encoding="utf-8")
    print(f"CITATION.cff prepared for {args.version} ({released})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
