## v0.5.8

* feat(io): decode lumi, HLT, ZDD and MC particles from raw files by @mrzimu in https://github.com/mrzimu/pybes3/pull/121
* refactor(io)!: make the event header a filterable raw field by @mrzimu in https://github.com/mrzimu/pybes3/pull/122
* docs: rewrite the data reading benchmark and add its harness by @mrzimu in https://github.com/mrzimu/pybes3/pull/117
* docs: fix image and improve render resolution by @mrzimu in https://github.com/mrzimu/pybes3/pull/118
* docs: call the framework BOSS and drop the backticks by @mrzimu in https://github.com/mrzimu/pybes3/pull/119
* docs: align the DST reading snippet with the benchmark harness by @mrzimu in https://github.com/mrzimu/pybes3/pull/120

## v0.5.7

* feat: add supports for uproot-custom detree backend by @mrzimu in https://github.com/mrzimu/pybes3/pull/115
* fix: use int64 for offsets in Bes3TObjArrayReader and Bes3PyTObjArrayReader by @mrzimu in https://github.com/mrzimu/pybes3/pull/112
* refactor(io): add batched iteration over raw files by @mrzimu in https://github.com/mrzimu/pybes3/pull/116
* chore: update pre-commit hooks by @pre-commit-ci[bot] in https://github.com/mrzimu/pybes3/pull/111
* docs: add Chinese translations for user manual sections by @mrzimu in https://github.com/mrzimu/pybes3/pull/113
* docs: update docstrings to follow Google-style format and improve clarity by @mrzimu in https://github.com/mrzimu/pybes3/pull/114

## v0.5.6

* feat: add raw data utility algorithms and update documentation by @mrzimu in https://github.com/mrzimu/pybes3/pull/105
* feat: add MC particle status parsing methods by @mrzimu in https://github.com/mrzimu/pybes3/pull/109
* feat: add charge_fc and time_ns fields to CGEM digi parsing and tests by @mrzimu in https://github.com/mrzimu/pybes3/pull/107
* fix(docs): render custom admonition titles by @mrzimu in https://github.com/mrzimu/pybes3/pull/104
* docs: update data reading examples and add BOSS equivalence notes for MDC and TOF calculations by @mrzimu in https://github.com/mrzimu/pybes3/pull/106
* chore: add geometry export tools for MUC and TOF detectors by @mrzimu in https://github.com/mrzimu/pybes3/pull/108
* chore: reorganize tests for sub-detectors by @mrzimu in https://github.com/mrzimu/pybes3/pull/110

## v0.5.5

* fix: helix_awk throw exception when receiving an ak.Record as input by @mrzimu in https://github.com/mrzimu/pybes3/pull/99
* fix: standardize variable naming in CGEM cluster reader and factory by @mrzimu in https://github.com/mrzimu/pybes3/pull/103
* chore: update pre-commit hooks by @pre-commit-ci[bot] in https://github.com/mrzimu/pybes3/pull/98
* fix(docs): pin pymdown-extensions<12.2 to fix mkdocs build by @mrzimu with @Copilot in https://github.com/mrzimu/pybes3/pull/100
* docs: migrate documentation to Sphinx and update project name to Pybes3 by @mrzimu in https://github.com/mrzimu/pybes3/pull/101
* @mrzimu with @Copilot made their first contribution in https://github.com/mrzimu/pybes3/pull/100

## v0.5.4

* feat: add TOF, MUC and CGEM geometry methods by @mrzimu in https://github.com/mrzimu/pybes3/pull/97

## v0.5.3

* docs: remove absolute paths from data reading examples by @mrzimu in https://github.com/mrzimu/pybes3/pull/93
* chore: update pre-commit hooks by @pre-commit-ci[bot] in https://github.com/mrzimu/pybes3/pull/94
* chore: adopt to uproot-custom v2.5 by @mrzimu in https://github.com/mrzimu/pybes3/pull/95

## v0.5.2

* feat: add EMC energy calculation function `emc_adc_to_charge` with tests by @mrzimu in https://github.com/mrzimu/pybes3/pull/88
* refactor: move modules in `detector` to top-level by @mrzimu in https://github.com/mrzimu/pybes3/pull/89
* fix: update ruff configuration and resolve ruff warnings by @mrzimu in https://github.com/mrzimu/pybes3/pull/92
* feat: update project description and add AGENTS.md for project guidelines by @mrzimu in https://github.com/mrzimu/pybes3/pull/90
* chore: update pre-commit hooks by @pre-commit-ci[bot] in https://github.com/mrzimu/pybes3/pull/91

## v0.5.1

* fix: correct the capitalization of CgemCluster's fields by @mrzimu in https://github.com/mrzimu/pybes3/pull/84
* refactor: remove range checks in detectors ufuncs by @mrzimu in https://github.com/mrzimu/pybes3/pull/85
* refactor: rename "idx" back to "gid" by @mrzimu in https://github.com/mrzimu/pybes3/pull/87

## v0.5.0

* fix: add '-Wall -Werror' options and clear all warnings in C++ kernels by @mrzimu in https://github.com/mrzimu/pybes3/pull/83
* refactor: drop numba to improve importing performance by @mrzimu in https://github.com/mrzimu/pybes3/pull/81
* refactor: rename 'Global ID' to 'Indexing' by @mrzimu in https://github.com/mrzimu/pybes3/pull/82
* chore: add dependency on run-pytest for build-sdist job by @mrzimu in https://github.com/mrzimu/pybes3/pull/79
* chore: update pre-commit hooks by @pre-commit-ci[bot] in https://github.com/mrzimu/pybes3/pull/80

## v0.4.4

* feat: add TOF hit status functions by @mrzimu in https://github.com/mrzimu/pybes3/pull/77
* perf: explicitly specify return type of vectorized functions to save memory usage by @mrzimu in https://github.com/mrzimu/pybes3/pull/78
* chore: adopt to uproot-custom v2.4 by @mrzimu in https://github.com/mrzimu/pybes3/pull/74
* chore: update pre-commit hooks by @pre-commit-ci[bot] in https://github.com/mrzimu/pybes3/pull/75
* docs: restructure documentation and add new sections for detector types by @mrzimu in https://github.com/mrzimu/pybes3/pull/76

## v0.4.3

* fix: Update data types for various constants and variables to avoid unexpected overflow by @mrzimu in https://github.com/mrzimu/pybes3/pull/71
* fix: add `cache=True` back for cgem vectorized functions by @mrzimu in https://github.com/mrzimu/pybes3/pull/72
* refactor: Optimize geometry data loading and update related functions by @mrzimu in https://github.com/mrzimu/pybes3/pull/69
* chore: update pre-commit hooks by @pre-commit-ci[bot] in https://github.com/mrzimu/pybes3/pull/70
* docs: update detector documentation with new parsing functions and examples by @mrzimu in https://github.com/mrzimu/pybes3/pull/73

## v0.4.2

* feat: Support Python 3.14 and update CI actions by @mrzimu in https://github.com/mrzimu/pybes3/pull/68
* refactor: Refactor identifier naming and update typing system by @mrzimu in https://github.com/mrzimu/pybes3/pull/66
* refactor: Unify fields of raw/rtraw digi reading by @mrzimu in https://github.com/mrzimu/pybes3/pull/67

## v0.4.1

* feat: Implement BES3 raw data reading logics referring to BOSS by @mrzimu in https://github.com/mrzimu/pybes3/pull/65

## v0.4.0

* feat: Add TOF and CGEM gid methods by @mrzimu in https://github.com/mrzimu/pybes3/pull/63
* fix: Typename handling and mappings in bes3_branch2types by @mrzimu in https://github.com/mrzimu/pybes3/pull/54
* refactor: move `detectors.geometry` submodule into `detectors` module by @mrzimu in https://github.com/mrzimu/pybes3/pull/61
* docs: Correct typo in optional parameter comment for helix_obj by @mrzimu in https://github.com/mrzimu/pybes3/pull/51
* chore: auto-update pre-commit hooks and uv lock by @github-actions[bot] in https://github.com/mrzimu/pybes3/pull/52
* docs: Enhance documentation clarity and structure across multiple files by @mrzimu in https://github.com/mrzimu/pybes3/pull/53
* docs: Update `CHANGELOG.md` until `v0.3.15` by @mrzimu in https://github.com/mrzimu/pybes3/pull/55
* ci: Update github action versions by @mrzimu in https://github.com/mrzimu/pybes3/pull/56
* ci: Update CI action versions and optimize commands by @mrzimu in https://github.com/mrzimu/pybes3/pull/57
* chore: Adopt to uproot-custom v2.3 by @mrzimu in https://github.com/mrzimu/pybes3/pull/59
* chore: update pre-commit hooks by @pre-commit-ci[bot] in https://github.com/mrzimu/pybes3/pull/60
* refactor: move `helix` into root namespace and remove `tracks` submodule by @mrzimu in https://github.com/mrzimu/pybes3/pull/62
* docs: Update API documentation for GID parsing methods by @mrzimu in https://github.com/mrzimu/pybes3/pull/64

## v0.3.15

* feat: Implement REID to TEID conversion for raw binary data by @mrzimu in https://github.com/mrzimu/pybes3/pull/46
* fix: Mkdocs2 warning breaks the test by @mrzimu in https://github.com/mrzimu/pybes3/pull/45
* ci: Remove pre-commit action by @mrzimu in https://github.com/mrzimu/pybes3/pull/42
* chore: auto-update pre-commit hooks and uv lock by @github-actions[bot] in https://github.com/mrzimu/pybes3/pull/43
* chore: auto-update pre-commit hooks and uv lock by @github-actions[bot] in https://github.com/mrzimu/pybes3/pull/44
* chore: Improve project with AI's review by @mrzimu in https://github.com/mrzimu/pybes3/pull/47
* chore: Remove unused git hooks by @mrzimu in https://github.com/mrzimu/pybes3/pull/48
* chore: Add changelog config by @mrzimu in https://github.com/mrzimu/pybes3/pull/49
* chore: Adopt to uproot-custom 2.2 by @mrzimu in https://github.com/mrzimu/pybes3/pull/50

## v0.3.14

* docs: Remove documentation of `wrap_uproot` method by @mrzimu in https://github.com/mrzimu/pybes3/pull/32
* chore: Fix readthedocs config by @mrzimu in https://github.com/mrzimu/pybes3/pull/33
* chore: add pre-commit, remove old helix functions by @mrzimu in https://github.com/mrzimu/pybes3/pull/34
* chore: Fix pre-commit actions by @mrzimu in https://github.com/mrzimu/pybes3/pull/35
* chore: Fix auto-update actions by @mrzimu in https://github.com/mrzimu/pybes3/pull/36
* chore: auto-update pre-commit hooks and uv lock by @github-actions[bot] in https://github.com/mrzimu/pybes3/pull/37
* chore: Use github-cli to auto-merge PR by @mrzimu in https://github.com/mrzimu/pybes3/pull/38
* chore: Fix ci pre-commit by @mrzimu in https://github.com/mrzimu/pybes3/pull/39
* fix: Adopt to uproot-custom 2.1.1 by @mrzimu in https://github.com/mrzimu/pybes3/pull/40
* feat: Implement `make_ak_form` for IO factories by @mrzimu in https://github.com/mrzimu/pybes3/pull/41

## v0.3.13

* Add docs to help users avoid conflicts to `BOSS8` env by @mrzimu in https://github.com/mrzimu/pybes3/pull/25
* chore: add action `nightly-build` by @mrzimu in https://github.com/mrzimu/pybes3/pull/27
* chore: fix the nightly-build time by @mrzimu in https://github.com/mrzimu/pybes3/pull/28
* chore: turn nightly build to weekly build by @mrzimu in https://github.com/mrzimu/pybes3/pull/29
* chore: Adopt to uproot-custom v2.1.0 and uproot v5.6.8 by @mrzimu in https://github.com/mrzimu/pybes3/pull/26
* chore: Use uv to mange development environment by @mrzimu in https://github.com/mrzimu/pybes3/pull/31

## v0.3.12

* Adapt uproot custom 2.0 by @mrzimu in https://github.com/mrzimu/pybes3/pull/22
* Improve statement in `README.md` and docs pages by @mrzimu in https://github.com/mrzimu/pybes3/pull/23
* Constraint: `numba<0.62` by @mrzimu in https://github.com/mrzimu/pybes3/pull/24

## v0.3.11

* Support `TRecCgemCluster` reading without any streamer information.

## v0.3.10

* Use `ak.zip` in `preprocess_digi_subbranch` to improve `awkward` array structure.

## v0.3.9

* Fix `besio` to adapt to changes in `uproot`: `https://github.com/scikit-hep/uproot5/pull/1448`.

## v0.3.8

* Adapt to `uproot-custom` v1.2.

## v0.3.7

* Adapt to `uproot-custom` v1.1.2.

## v0.3.6

* Upgrade `cibuildwheel` to v3.1.3.
* Use `uproot-custom` as besio C++ reading backend.

## v0.3.5

* Optimize `besio` performance:
  - Directly construct numpy array from `std::vector`, instread of copying data from `std::vector` to numpy array.
  - Move symmetric error matrix recovery to C++ (Add `Bes3SymMatrixArrayReader`).
  - Optimize reading logic basing on `uproot-custom` project.

## v0.3.4

* Fix: When reading 0 entry, `besio` will break because `ak.unflatten` doesn't support empty input.

## v0.3.3

* Fix: Call `ak.zip` when creating `Helix` array.
* Modify: Make `nb.vectorize` AOT to JIT.

## v0.3.2

* Optimize `besio`: Better reconstruct `ak.Array` from raw data.
* Add `_utils.py` to store utility methods.

## v0.3.1

* Optimize `besio`:
  * Fix some reading bugs.
  * Better reconstruct `ak.Array` from raw data.

## v0.3.0

* Add `pybes3.tracks.helix`, support:
  - Helix parameter conversion to/from physical variables.
  - Helix comparison.
  - Pivot transformation.
* Deprecate old helix operations, move it to `pybes3.tracks.old_helix`.

## v0.2.1.2

* Modify `pybes3.tracks`: Replace `np.acos` with `np.arccos`, `np.atan2` with `np.arctan2` to improve compatibility with `numpy`
* Fix mistake in `superlayer` field of `mdc_geom.npz` in `pybes3.detectors.geometry` again

## v0.2.1.1

* Fix mistake in `superlayer` field of `mdc_geom.npz` in `pybes3.detectors.geometry`
* Extend position filed of `mdc_geom.npz` from `np.float32` to `np.float64`

## v0.2.1

* Add EMC geometry methods to `pybes3.detectors.geometry`
* Add MDC `superlayer` and `stereo` fields to `pybes3.detectors.geometry`
* Modify: Expose `pybes3.detectors` methods to `pybes3` namespace

## v0.2.0.1

* Fix `phi` calculation in `pybes3.tracks.parse_helix`
* Improve `theta` calculation in `pybes3.tracks.parse_helix`

## v0.2.0

* Add `pybes3.detectors.global_id` with MDC global index methods
* Add `pybes3.detectors.geometry` with MDC wire position methods
* Add `r_trk` field in `pybes3.tracks.parse_helix`
* Move `pybes3.detectors.identify` to `pybes3.detectors.digi_id`, rename `parse_xxx_id` to `parse_xxx_digi_id`
* Fix `theta` calculation in `pybes3.tracks.parse_helix`

## v0.1.3

* Add `pybes3.tracks` with function `parse_helix` to transform 5 helix parameters to physical variables

## v0.1.2.4

* Modify `pybes3.detectors.identify`: Replace `nb.bool` with `nb.boolean` to improve compatibility with `numba`

## v0.1.2.2 - v0.1.2.3

* Add github workflows `python-publish`
* Remove version checking in `__init__.py`
* Improve `pyproject.toml`
* Improve `README.md`

## v0.1.2.1

* Modify: `pybes3.detectors.identify` merge scintillator and MRPC information into same fields: `part`, `layerOrModule`, `phiOrStrip`, `end`.

## v0.1.2

* Add: `pybes3.detectors.identify` module to parse detector ids read from `TDigiEvent`.
* Add: Use `MkDocs` to generate documentation.

## v0.1.1

* Add: Check version of `pybes3` and warn if it is not the latest version
* Add: Automatically recover zipped symetric error matrix to full matrix
* Fix: `pybes3.besio.uproot_wrappers.tobject_np2ak` now correctly convert `TObject` to `ak.Array`

## 0.1.0.2

* Fix: repeatedly import `pybes3` wrap `TBranchElement.branches` multiple times
