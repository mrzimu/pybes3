"""
Tests for the release metadata scripts in `dev/`.

The scripts are standalone entry points rather than modules of a package, so
they are loaded from their paths.
"""

import importlib.util
import io
import subprocess
import sys
from pathlib import Path

import pytest

DEV = Path(__file__).resolve().parent.parent / "dev"

CFF = """\
cff-version: 1.2.0
title: Pybes3
version: "0.5.8"
date-released: "2026-12-07"
"""

NOTES = """\
<!-- Release notes generated using configuration in .github/release.yml -->
## What's Changed
### New Features
* feat: add a thing by @mrzimu in https://example.invalid/pull/1
### New Contributors
* @someone made their first contribution in https://example.invalid/pull/2
**Full Changelog**: https://example.invalid/compare/v0.5.7...v0.5.8
"""


def load(name):
    """
    Import `dev/<name>.py` as a module.

    Parameters:
        name: The file stem under `dev/`, for example `update-citation`.

    Returns:
        The imported module.
    """

    path = DEV / f"{name}.py"
    spec = importlib.util.spec_from_file_location(name.replace("-", "_"), path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


changelog = load("update-changelog")
citation = load("update-citation")


def test_normalize_keeps_only_the_change_bullets():
    """
    Headings, comments and contributor notes are not changelog entries.
    """

    assert changelog.normalize(NOTES) == (
        "* feat: add a thing by @mrzimu in https://example.invalid/pull/1"
    )


def test_normalize_rejects_notes_without_entries():
    """
    Empty notes are an error, so the workflow fails instead of writing a stub.
    """

    with pytest.raises(SystemExit):
        changelog.normalize("## What's Changed\n")


def test_insert_prepends_a_new_section():
    """
    A version that is not in the file yet goes first.
    """

    section = changelog.render("0.6.0", "* new")
    assert changelog.insert("## v0.5.8\n\n* old\n", "0.6.0", section) == (
        "## v0.6.0\n\n* new\n\n## v0.5.8\n\n* old\n"
    )


def test_insert_replaces_the_same_version():
    """
    Running the script twice must not add a second section for the same version.
    """

    first = changelog.insert(
        "## v0.6.0\n\n* stale\n\n## v0.5.8\n\n* old\n",
        "0.6.0",
        changelog.render("0.6.0", "* new"),
    )
    assert first == "## v0.6.0\n\n* new\n\n## v0.5.8\n\n* old\n"
    second = changelog.insert(first, "0.6.0", changelog.render("0.6.0", "* new"))
    assert second == first


def test_changelog_main_is_idempotent(tmp_path, monkeypatch):
    """
    The `--file` entry point writes a section once, even when run twice.
    """

    path = tmp_path / "CHANGELOG.md"
    path.write_text("## v0.5.8\n\n* old\n", encoding="utf-8")

    monkeypatch.setattr(sys, "stdin", io.StringIO(NOTES))
    assert changelog.main(["--version", "v0.6.0", "--file", str(path)]) == 0
    written = path.read_text(encoding="utf-8")
    assert written.startswith("## v0.6.0\n\n* feat: add a thing")

    monkeypatch.setattr(sys, "stdin", io.StringIO(NOTES))
    assert changelog.main(["--version", "0.6.0", "--file", str(path)]) == 0
    assert path.read_text(encoding="utf-8") == written


@pytest.mark.parametrize("version", ["0.6", "release", "v"])
def test_changelog_main_rejects_a_malformed_version(tmp_path, version):
    """
    The version becomes a heading, so it must look like `X.Y.Z`.
    """

    with pytest.raises(SystemExit):
        changelog.main(["--version", version, "--file", str(tmp_path / "CHANGELOG.md")])


def test_version_key_orders_numerically():
    """
    Components are compared as numbers, so 0.5.10 is newer than 0.5.9.
    """

    assert citation.version_key("0.5.10") > citation.version_key("v0.5.9")
    assert not citation.is_older("0.6", "0.6.0")
    assert not citation.is_older("0.6.0", "0.6")


def test_is_older_matches_against_the_newest_tag():
    """
    The comparison decides whether the release metadata blocks the upload.
    """

    assert citation.is_older("0.5.7", "0.5.8")
    assert not citation.is_older("0.5.8", "0.5.8")
    assert not citation.is_older("0.6.0", "0.5.8")


def test_read_and_write_fields():
    """
    Both release fields are read and rewritten, quotes included.
    """

    assert citation.read_fields(CFF) == {
        "version": "0.5.8",
        "date-released": "2026-12-07",
    }
    written = citation.with_release_fields(CFF, "0.6.0", "2026-12-15")
    assert 'version: "0.6.0"' in written
    assert 'date-released: "2026-12-15"' in written


def test_with_release_fields_needs_both_lines():
    """
    A CITATION.cff without one of the fields is an error, not a silent no-op.
    """

    with pytest.raises(SystemExit):
        citation.with_release_fields('version: "0.5.8"\n', "0.6.0", "2026-12-15")


@pytest.mark.parametrize(
    "argv",
    [
        [],
        ["--check", "--version", "0.6.0"],
        ["--date", "2026-12-15"],
        ["--expect", "v0.5.8"],
        ["--version", "0.6"],
        ["--version", "release"],
        ["--version", "0.6.0", "--date", "20261215"],
        ["--version", "0.6.0", "--date", "2026-02-30"],
    ],
)
def test_parse_args_rejects_bad_usage(argv):
    """
    Malformed versions and dates fail before anything is written.
    """

    with pytest.raises(SystemExit):
        citation.parse_args(argv)


def test_parse_args_strips_a_leading_v():
    """
    A tag-style version is normalized so that it matches CITATION.cff.
    """

    args = citation.parse_args(["--version", "v0.6.0", "--date", "2026-12-15"])
    assert args.version == "0.6.0"
    assert args.date == "2026-12-15"


@pytest.mark.parametrize(
    ("version", "status"),
    [
        pytest.param("0.5.7", 1, id="older"),
        pytest.param("0.5.8", 0, id="same"),
        pytest.param("0.6.0", 0, id="prepared"),
    ],
)
def test_check_compares_with_the_newest_tag(monkeypatch, version, status):
    """
    Only metadata that lags behind the newest tag blocks the upload.
    """

    monkeypatch.setattr(citation, "newest_tag", lambda: "v0.5.8")
    assert citation.check(CFF.replace('"0.5.8"', f'"{version}"')) == status


def test_check_expect_requires_the_released_tag(monkeypatch):
    """
    Publishing v0.5.8 while the file is prepared for 0.6.0 must be refused.
    """

    monkeypatch.setattr(citation, "newest_tag", lambda: "v0.5.8")
    assert citation.check(CFF, "v0.5.8") == 0
    assert citation.check(CFF, "0.5.8") == 0
    prepared = CFF.replace('"0.5.8"', '"0.6.0"')
    assert citation.check(prepared, "v0.5.8") == 1


def test_main_writes_the_release_fields(tmp_path, monkeypatch):
    """
    `--version` updates the two fields of the file the script points at.
    """

    path = tmp_path / "CITATION.cff"
    path.write_text(CFF, encoding="utf-8")
    monkeypatch.setattr(citation, "CITATION", path)

    assert citation.main(["--version", "0.6.0", "--date", "2026-12-15"]) == 0
    assert citation.read_fields(path.read_text(encoding="utf-8")) == {
        "version": "0.6.0",
        "date-released": "2026-12-15",
    }


def test_newest_tag_sees_unreachable_tags(tmp_path, monkeypatch):
    """
    `git describe` would hide a tag that the current commit cannot reach.
    """

    def git(*args):
        subprocess.run(["git", *args], cwd=tmp_path, check=True, capture_output=True)

    commit = (
        "-c",
        "user.name=test",
        "-c",
        "user.email=test@example.invalid",
        "-c",
        "commit.gpgsign=false",
        "-c",
        "tag.gpgsign=false",
        "commit",
        "-q",
        "--allow-empty",
        "-m",
    )

    git("init", "-q")
    git(*commit, "first")
    for tag in ("v0.5.8", "v0.5.9", "v0.5.10"):
        git("tag", tag)
    git(*commit, "second")
    git("tag", "v0.6.0")
    git("reset", "-q", "--hard", "HEAD~1")

    monkeypatch.setattr(citation, "CITATION", tmp_path / "CITATION.cff")
    assert citation.newest_tag() == "v0.6.0"

    git("tag", "-d", "v0.6.0")
    assert citation.newest_tag() == "v0.5.10"
