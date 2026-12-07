# BOSS test algorithms

Small Gaudi algorithms and executables used to produce the reference files under `tests/data/` and to cross-check pybes3 against BOSS on the same input.

## Raw-field reference (`ref_raw_fields.root`)

`NumAndGeom/src/ExportRawFieldsAlg.cc` exports the raw-event fields that `ExportTestRawDataAlg.cc` does not cover: ETS T1/T2, the HV `flag1`, the four event-filter words, `LumiDigiCol`, `HltRawCol`, `ZddEvent` and `McParticleCol`. `tests/test_besio.py::test_raw_fields_match_boss` compares the result with `pybes3.open_raw(...).arrays()`.

The job has to run against the optimized BOSS build: the debug build trips an assertion in BOSS's `HltID::convert` while `HltRawCol` is converted, because the converter passes the sub-detector counts in the wrong order. The optimized build writes the same values that the raw file contains.

Build, install and run from `dev/boss-algs/NumAndGeom`:

```bash
source <boss-group>/setup.sh
make -C ../BuildArea/<platform> TestPybes3
make -C ../BuildArea/<platform> install
source ../InstallArea/<platform>/setup/set_runtime.sh
boss.exe opts/ExportRawFields.txt
```

`<platform>` is the BOSS platform string, for example `x86_64-el9-gcc13-opt`. The job reads `tests/data/test_raw_data.raw` and rewrites `tests/data/ref_raw_fields.root` (`OPT='NEW'`, so remove the old file first).

## Other references

| Reference file | Producer |
| :--- | :--- |
| `ref_raw_data.root` | `ExportTestRawDataAlg` via `opts/ExportTestRawData.txt` |
| `ref_raw_data_util.root` | `ExportRawDataUtilAlg` via `opts/ExportRawDataUtil.txt` |
| `ref_tof_hit_status.root` | `ExportTofHitStatusAlg` via `opts/ExportTofHitStatus.txt` |
| `ref_particle_status.root` | `ExportParticleStatusAlg` via `opts/ExportParticleStatus.txt` |
| `ref_cgem_geom.root` | `ExportCgemGeomAlg` via `opts/ExportCgemGeom.txt` |
| `ref-gid.root` | `ExportGid` (standalone executable) |
