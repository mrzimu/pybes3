"""
Prepend release notes to `CHANGELOG.md`.

Usage:
    gh api --method POST "repos/OWNER/REPO/releases/generate-notes" \
        -f tag_name=v0.6.0 -f previous_tag_name=v0.5.8 --jq .body \
        | python dev/update-changelog.py --version 0.6.0

The notes come from GitHub's own generator, so the categories in
`.github/release.yml` and the pull request links match the GitHub release page.
The generated `## What's Changed` header, the `### <category>` headings, the
`made their first contribution` bullets and the trailing `**Full Changelog**`
line are dropped: `CHANGELOG.md` keeps one flat bullet list per version, like the
entries written before.
Running the script again for the same version replaces that section instead of
adding a second one, so a failed workflow can simply be dispatched again.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

CHANGELOG = Path(__file__).resolve().parents[1] / "CHANGELOG.md"

RELEASE_VERSION = re.compile(r"^\d+\.\d+\.\d+$")


def normalize(notes: str) -> str:
    """
    Turn generated release notes into a flat bullet list.

    Parameters:
        notes: The body returned by the `generate-notes` endpoint.

    Returns:
        The bullet lines, one per change, without headings or blank lines.

    Raises:
        SystemExit: When the notes contain no entry at all.
    """
    bullets = []
    for line in notes.splitlines():
        text = line.strip()
        if not text or text.startswith("#") or text.startswith("<!--"):
            continue
        if text.startswith("**Full Changelog**"):
            continue
        if "made their first contribution" in text:
            continue
        bullets.append(text)
    if not bullets:
        raise SystemExit("the release notes contain no entries")
    return "\n".join(bullets)


def render(version: str, bullets: str) -> str:
    """
    Build the changelog section of one release.

    Parameters:
        version: The release version, without the leading `v`.
        bullets: The changes, one bullet per line.

    Returns:
        A `## vX.Y.Z` heading followed by the bullets, ending with a newline.
    """
    return f"## v{version}\n\n{bullets}\n"


def insert(changelog: str, version: str, section: str) -> str:
    """
    Put a release section at the top of the changelog.

    Parameters:
        changelog: The current content of `CHANGELOG.md`.
        version: The release version, without the leading `v`.
        section: The section returned by `render`.

    Returns:
        The changelog with `section` first. An existing section for the same
        version is replaced, so the script is idempotent.
    """
    heading = re.compile(rf"^## v{re.escape(version)}\s*$", re.M)
    match = heading.search(changelog)
    if match is None:
        return section + "\n" + changelog

    following = re.compile(r"^## ", re.M).search(changelog, match.end())
    stop = following.start() if following else len(changelog)
    return changelog[: match.start()] + section + "\n" + changelog[stop:]


def main(argv: list[str]) -> int:
    """
    Read generated notes from standard input and update the changelog.

    Parameters:
        argv: The command line arguments that follow the script name.

    Returns:
        The process exit status, 0 when the changelog has been written.
    """
    parser = argparse.ArgumentParser(
        description="Prepend generated release notes to CHANGELOG.md.",
    )
    parser.add_argument(
        "--version",
        required=True,
        help="release version, for example 0.6.0 (a leading v is ignored)",
    )
    parser.add_argument(
        "--file",
        default=str(CHANGELOG),
        help="changelog to update (default: CHANGELOG.md at the project root)",
    )
    args = parser.parse_args(argv)

    version = args.version.strip().removeprefix("v")
    if not RELEASE_VERSION.fullmatch(version):
        parser.error(f"--version is not X.Y.Z: {args.version}")
    bullets = normalize(sys.stdin.read())

    path = Path(args.file)
    changelog = path.read_text(encoding="utf-8") if path.exists() else ""
    path.write_text(insert(changelog, version, render(version, bullets)), encoding="utf-8")
    print(f"{path}: wrote the v{version} section")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
