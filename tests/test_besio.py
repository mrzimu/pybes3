import struct
import warnings

import awkward as ak
import numpy as np
import pytest
import uproot
import uproot_custom

import pybes3 as p3


def test_uproot_branches(test_data_dir):
    f_full = uproot.open(test_data_dir / "test_full_mc_evt_1.rtraw")
    assert len(f_full["Event/TMcEvent"].branches) == 6

    f_only_mc_particles = uproot.open(test_data_dir / "test_only_mc_particles.rtraw")
    assert len(f_only_mc_particles["Event/TMcEvent"].branches) == 6


@pytest.mark.parametrize("backend", ["cpp", "python", "detree"])
def test_mc_full(test_data_dir, backend):
    f_rtraw = uproot.open(test_data_dir / "test_full_mc_evt_1.rtraw")
    truth_arr = ak.from_parquet(test_data_dir / "test_full_mc_evt_1.rtraw.parquet")
    with uproot_custom.use_backend(backend):
        arr = f_rtraw["Event"].arrays()
    assert len(arr) == 10
    assert ak.array_equal(arr, truth_arr, equal_nan=True)


def test_mc_only_particles(test_data_dir):
    f_rtraw = uproot.open(test_data_dir / "test_only_mc_particles.rtraw")
    truth_arr = ak.from_parquet(test_data_dir / "test_only_mc_particles.rtraw.parquet")
    arr = f_rtraw["Event"].arrays()
    assert len(arr) == 10
    assert ak.array_equal(arr, truth_arr, equal_nan=True)


def test_dst(test_data_dir):
    f_dst = uproot.open(test_data_dir / "test_full_mc_evt_1.dst")
    truth_arr = ak.from_parquet(test_data_dir / "test_full_mc_evt_1.dst.parquet")
    arr = f_dst["Event"].arrays()
    assert len(arr) == 10
    assert ak.array_equal(arr, truth_arr, equal_nan=True)


def test_rec(test_data_dir):
    f_rec = uproot.open(test_data_dir / "test_full_mc_evt_1.rec")
    truth_arr = ak.from_parquet(test_data_dir / "test_full_mc_evt_1.rec.parquet")
    arr = f_rec["Event"].arrays()
    assert len(arr) == 10
    assert ak.array_equal(arr, truth_arr, equal_nan=True)


def test_mrpc_rtraw(test_data_dir):
    f_rtraw = uproot.open(test_data_dir / "test_mrpc.rtraw")
    truth_arr = ak.from_parquet(test_data_dir / "test_mrpc.rtraw.parquet")
    arr = f_rtraw["Event"].arrays()
    assert len(arr) == 10
    assert ak.array_equal(arr, truth_arr, equal_nan=True)


def test_mrpc_dst(test_data_dir):
    f_dst = uproot.open(test_data_dir / "test_mrpc.dst")
    truth_arr = ak.from_parquet(test_data_dir / "test_mrpc.dst.parquet")
    arr = f_dst["Event"].arrays()
    assert len(arr) == 10
    assert ak.array_equal(arr, truth_arr, equal_nan=True)


def test_cgem_rtraw(test_data_dir):
    f_rtraw = uproot.open(test_data_dir / "test_cgem.rtraw")
    truth_arr = ak.from_parquet(test_data_dir / "test_cgem.rtraw.parquet")
    arr = f_rtraw["Event"].arrays()
    assert len(arr) == 10
    assert ak.array_equal(arr, truth_arr, equal_nan=True)


def test_cgem_dst(test_data_dir):
    f_dst = uproot.open(test_data_dir / "test_cgem.dst")
    truth_arr = ak.from_parquet(test_data_dir / "test_cgem.dst.parquet")
    arr = f_dst["Event"].arrays()
    assert len(arr) == 10
    assert ak.array_equal(arr, truth_arr, equal_nan=True)


@pytest.mark.parametrize("backend", ["cpp", "python", "detree"])
def test_cgem_rec(test_data_dir, backend):
    f_dst = uproot.open(test_data_dir / "test_cgem.rec")
    truth_arr = ak.from_parquet(test_data_dir / "test_cgem.rec.parquet")
    with uproot_custom.use_backend(backend):
        arr = f_dst["Event"].arrays()
    assert len(arr) == 10
    assert ak.array_equal(arr, truth_arr, equal_nan=True)


def test_uproot_concatenate(test_data_dir):
    arr_concat1 = uproot.concatenate(
        {
            test_data_dir / "test_full_mc_evt_1.rtraw": "Event",
            test_data_dir / "test_full_mc_evt_2.rtraw": "Event",
        }
    )
    assert len(arr_concat1) == 20

    arr_concat2 = uproot.concatenate(
        {
            test_data_dir / "test_full_mc_evt_1.rtraw": "Event/TMcEvent/m_mcParticleCol",
            test_data_dir / "test_full_mc_evt_2.rtraw": "Event/TMcEvent/m_mcParticleCol",
        }
    )
    assert len(arr_concat2) == 20


def test_symetric_matrix_expansion(test_data_dir):
    def test_symetric_matrix(arr):
        arr = ak.flatten(arr)
        n_dim = int(arr.typestr.split("*")[-2].strip())

        # Check if the matrix is square
        assert n_dim == int(arr.typestr.split("*")[-3].strip())

        for i in range(n_dim):
            for j in range(i, n_dim):
                assert ak.all(arr[:, i, j] == arr[:, j, i])

    f_dst = uproot.open(test_data_dir / "test_full_mc_evt_1.dst")
    arr_dst = f_dst["Event/TDstEvent"].arrays()

    f_rec = uproot.open(test_data_dir / "test_full_mc_evt_1.rec")
    arr_rec = f_rec["Event/TRecEvent"].arrays()

    for tmp_arr in [
        arr_dst.m_mdcTrackCol.m_err,
        arr_dst.m_emcTrackCol.m_err,
        arr_dst.m_extTrackCol.myEmcErrorMatrix,
        arr_dst.m_extTrackCol.myMucErrorMatrix,
        arr_dst.m_extTrackCol.myTof1ErrorMatrix,
        arr_dst.m_extTrackCol.myTof2ErrorMatrix,
        arr_rec.m_recMdcTrackCol.m_err,
        arr_rec.m_recEmcShowerCol.m_err,
        arr_rec.m_recMdcKalTrackCol.m_terror,
    ]:
        test_symetric_matrix(tmp_arr)


def test_bes3_tobjarray_factory_dask(test_data_dir):
    dask_arr = uproot.dask({test_data_dir / "test_full_mc_evt_1.rtraw": "Event/m_mdcDigiCol"})

    dask_arr.compute()


def test_symetric_matrix_expansion_dask(test_data_dir):
    dask_arr = uproot.dask(
        {test_data_dir / "test_full_mc_evt_1.dst": "Event/TDstEvent/m_mdcTrackCol"}
    )

    dask_arr.compute()


def test_digi_expand_TRawData(test_data_dir):
    f_rec = uproot.open(test_data_dir / "test_full_mc_evt_1.rec")
    arr_digi = f_rec["Event/TDigiEvent"].arrays()
    for field in arr_digi.fields:
        if field == "m_fromMc":
            continue

        assert "TRawData" not in arr_digi[field].fields


def test_raw_content(test_data_dir, subtests):
    f_ref = uproot.open(test_data_dir / "ref_raw_data.root")

    # MDC is compared against ref_raw_fields.root in test_raw_fields_match_boss: the
    # ref_raw_data.root reference predates the current Config4Revise.json run ranges
    # used by the ID fixes.
    test_fields = ["cgem", "tof", "emc", "muc", "trigGTD"]

    ref_arr_dict = {}
    for field in test_fields:
        cur_ref_arr = f_ref[field].arrays()
        cur_ref_arr = ak.zip({k: cur_ref_arr[k] for k in cur_ref_arr.fields if k != "index"})
        cur_ref_arr = ak.zip({k: cur_ref_arr[k] for k in cur_ref_arr.fields})
        ref_arr_dict[field] = cur_ref_arr

    f_raw = p3.open_raw(test_data_dir / "test_raw_data.raw")
    raw_arr = f_raw.arrays()

    assert len(raw_arr) == f_raw.entries

    for field in test_fields:
        with subtests.test(field=field):
            assert ak.array_equal(raw_arr[field], ref_arr_dict[field], equal_nan=True)


def test_RawBinaryParser(test_data_dir):
    f_test = test_data_dir / "test_raw_data.raw"
    raw_reader = p3.open_raw(f_test)

    arr = raw_reader.arrays()
    assert len(arr) == 10

    arr = raw_reader.arrays(entry_start=4)
    assert len(arr) == 6

    arr = raw_reader.arrays(entry_stop=4)
    assert len(arr) == 4

    arr = raw_reader.arrays(entry_start=5, entry_stop=10)
    assert len(arr) == 5

    arr = raw_reader.arrays(entry_start=9)
    assert len(arr) == 1

    arr = raw_reader.arrays(entry_start=0, entry_stop=0)
    assert len(arr) == 0

    arr = raw_reader.arrays(entry_start=10)
    assert len(arr) == 0

    arr = raw_reader.arrays(entry_start=10, entry_stop=5)
    assert len(arr) == 0

    raw_reader.close()


def test_RawBinaryParser_context(test_data_dir):
    f_test = test_data_dir / "test_raw_data.raw"

    with p3.open_raw(f_test) as f:
        arr = f.arrays()
        assert len(arr) == 10


def test_concatenate_raw(test_data_dir):
    f_test = test_data_dir / "test_raw_data.raw"
    files = [f_test, f_test, f_test]

    arr = p3.concatenate_raw(files)
    assert len(arr) == 30

    arr = p3.concatenate_raw(files, entry_start=5, entry_stop=23)
    assert len(arr) == 18

    arr = p3.concatenate_raw(files, entry_start=25)
    assert len(arr) == 5

    arr = p3.concatenate_raw(files, entry_stop=7)
    assert len(arr) == 7

    arr = p3.concatenate_raw(files, entry_start=10, entry_stop=21)
    assert len(arr) == 11

    arr = p3.concatenate_raw(files, entry_start=0, entry_stop=0)
    assert len(arr) == 0

    arr = p3.concatenate_raw(files, entry_start=15, entry_stop=15)
    assert len(arr) == 0

    arr = p3.concatenate_raw(files, entry_start=35)
    assert len(arr) == 0


def test_raw_iterate_matches_arrays(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        full = reader.arrays()

        for step in (1, 3, 7, 5000):
            parts = list(reader.iterate(step_size=step))
            assert sum(len(p) for p in parts) == len(full)
            assert ak.array_equal(ak.concatenate(parts), full)

        filtered = list(reader.iterate(step_size=4, filter_name=["cgem", "mdc"]))
        assert filtered[0].fields == ["cgem", "mdc"]


def test_raw_iterate_report(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        report = [(start, stop) for start, stop, _ in reader.iterate(step_size=4, report=True)]
        assert report == [(0, 4), (4, 8), (8, 10)]

        report = [
            (start, stop)
            for start, stop, _ in reader.iterate(
                step_size=2,
                entry_start=3,
                entry_stop=8,
                report=True,
            )
        ]
        assert report == [(3, 5), (5, 7), (7, 8)]


def test_raw_iterate_ranges(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        full = reader.arrays()

        tail = list(reader.iterate(entry_start=4, step_size=3))
        assert ak.array_equal(ak.concatenate(tail), full[4:])

        head = list(reader.iterate(entry_stop=5, step_size=2))
        assert ak.array_equal(ak.concatenate(head), full[:5])

        assert list(reader.iterate(entry_start=10)) == []
        assert list(reader.iterate(entry_start=10, entry_stop=5)) == []
        assert len(reader.arrays(entry_stop=-1)) == len(full)

        with pytest.raises(ValueError):
            reader.iterate(step_size=0)
        with pytest.raises(ValueError):
            reader.arrays(entry_start=-1)


def test_raw_entry_byte_offsets(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        offsets = reader.entry_byte_offsets
        assert len(offsets) == reader.entries + 1
        assert offsets[-1] == reader._data_end
        assert list(offsets[:-1]) == sorted(offsets[:-1])


def test_raw_entry_index_is_lazy(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        assert reader.index_status == "missing"

        # starting at entry 0 needs no scan
        reader.arrays(entry_start=0, entry_stop=1)
        assert reader.index_status == "missing"

        # a partial read scans only up to the requested entry
        reader.arrays(entry_start=4, entry_stop=5)
        assert reader.index_status == "partial"

        reader.entry_byte_offsets
        assert reader.index_status == "complete"


def test_raw_closed_reader(test_data_dir):
    reader = p3.open_raw(test_data_dir / "test_raw_data.raw")
    assert not reader.closed

    reader.close()
    assert reader.closed

    with pytest.raises(ValueError):
        reader.arrays()
    with pytest.raises(ValueError):
        reader.entry_byte_offsets
    with pytest.raises(ValueError):
        reader.read_block(1)


def test_raw_read_block(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        whole = reader.read_block(-1)
        assert whole.dtype == np.uint32
        assert whole.size * 4 == reader._data_end - reader._data_start

        first = reader.read_block(1)
        assert 0 < first.size < whole.size
        assert np.array_equal(first, whole[: first.size])

        assert reader.read_block(0).size == 0


def test_raw_rejects_bad_entry_count(test_data_dir, tmp_path):
    data = bytearray((test_data_dir / "test_raw_data.raw").read_bytes())
    struct.pack_into("<I", data, len(data) - 40 + 16, 0xFFFFFFFF)

    path = tmp_path / "bad_entries.raw"
    path.write_bytes(data)

    with pytest.raises(RuntimeError, match="Invalid number of entries"):
        p3.open_raw(path)


def test_raw_recovers_after_failed_read(test_data_dir, tmp_path):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        offsets = reader.entry_byte_offsets

    data = bytearray((test_data_dir / "test_raw_data.raw").read_bytes())
    struct.pack_into("<I", data, int(offsets[4]) + 4, 0x00FFFFFF)  # size of event 4

    path = tmp_path / "corrupt_event.raw"
    path.write_bytes(data)

    with p3.open_raw(path) as reader:
        expected = reader.arrays(entry_start=2, entry_stop=4)

        with pytest.raises(RuntimeError):
            reader.arrays(entry_start=2, entry_stop=5)

        # the failed read must not leave a stale cursor behind
        assert ak.array_equal(reader.arrays(entry_start=2, entry_stop=4), expected)


def test_concatenate_raw_workers(test_data_dir):
    files = [str(test_data_dir / "test_raw_data.raw")] * 3
    serial = p3.concatenate_raw(files)
    parallel = p3.concatenate_raw(files, workers=3)
    assert ak.array_equal(serial, parallel)

    sliced = p3.concatenate_raw(files, entry_start=5, entry_stop=23)
    assert ak.array_equal(sliced, serial[5:23])

    crossing = p3.concatenate_raw(files, entry_start=8, entry_stop=12)
    assert ak.array_equal(crossing, serial[8:12])

    assert len(p3.concatenate_raw(files, entry_start=30)) == 0

    with pytest.raises(ValueError):
        p3.concatenate_raw(files, workers=0)


def test_iterate_raw_boundaries(test_data_dir):
    files = [str(test_data_dir / "test_raw_data.raw")] * 3
    full = p3.concatenate_raw(files)

    parts = list(p3.iterate_raw(files, step_size=4))
    assert [len(p) for p in parts] == [4, 4, 2, 4, 4, 2, 4, 4, 2]
    assert ak.array_equal(ak.concatenate(parts), full)

    report = [
        (start, stop)
        for start, stop, _ in p3.iterate_raw(
            files,
            step_size=6,
            entry_start=7,
            entry_stop=24,
            report=True,
        )
    ]
    assert report[0][0] == 7
    assert report[-1][1] == 24
    for start, stop in report:
        assert start // 10 == (stop - 1) // 10


def test_raw_event_header(test_data_dir, raw_event):
    ref = uproot.open(test_data_dir / "ref_raw_data.root")["evt_header"].arrays(library="np")
    hdr = raw_event.header

    assert np.array_equal(np.asarray(hdr.evt_no), ref["evt_no"])
    assert np.array_equal(np.asarray(hdr.run_no), ref["run_no"])
    assert np.array_equal(np.asarray(hdr.evt_time), ref["time"])
    assert np.array_equal(np.asarray(hdr.flag1), ref["flag1"])

    # the reference ntuple stores the ETS values as 32-bit integers
    assert np.array_equal(
        np.asarray(hdr.ets_t1, dtype=np.uint64) & 0xFFFFFFFF,
        ref["etsT1"].astype(np.uint64),
    )
    assert np.array_equal(
        np.asarray(hdr.ets_t2, dtype=np.uint64) & 0xFFFFFFFF,
        ref["etsT2"].astype(np.uint64),
    )


def test_raw_event_filter_words(raw_event):
    hdr = raw_event.header

    assert hdr.ef_event_type.tolist() == hdr.evt_tag1.tolist()
    assert hdr.ef_version.tolist() == hdr.evt_tag3.tolist()
    assert ak.all(hdr.ef_algorithm == (hdr.evt_tag2 & 0xFF))
    assert ak.all(hdr.ef_criteria == (hdr.evt_tag2 >> 8))
    assert ak.all(hdr.ef_energy >= 0)


def test_raw_hlt(raw_event):
    hlt = raw_event.hlt

    assert hlt.fields == ["m_nMdc", "m_nTof", "m_nEmc", "m_nMuc", "m_words"]
    assert ak.all(ak.num(hlt.m_words) > 0)

    numsub = hlt.m_words[:, 0]
    assert ak.all(hlt.m_nMdc == (numsub & 0xFF))
    assert ak.all(hlt.m_nTof == ((numsub >> 8) & 0xFF))
    assert ak.all(hlt.m_nEmc == ((numsub >> 16) & 0xFF))
    assert ak.all(hlt.m_nMuc == ((numsub >> 24) & 0xFF))


def test_raw_new_fields_empty(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        arr = reader.arrays(filter_name=["lumi", "zdd", "mc"])

        assert arr.fields == ["lumi", "zdd", "mc"]
        assert ak.all(ak.num(arr.zdd) == 0)
        assert ak.all(ak.num(arr.mc) == 0)
        assert len(ak.num(arr.lumi)) == len(arr)


def test_raw_field_filter_keeps_tof_and_lumi_separate(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        assert reader.arrays(filter_name=["tof"]).fields == ["tof"]
        assert reader.arrays(filter_name=["lumi"]).fields == ["lumi"]


def test_raw_header_is_filterable(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        full = reader.arrays()

        assert full.fields[0] == "header"
        assert reader.arrays(filter_name="*").fields == full.fields

        only_header = reader.arrays(filter_name=["header"])
        assert only_header.fields == ["header"]
        assert ak.array_equal(only_header.header.evt_no, full.header.evt_no)
        assert ak.array_equal(only_header.header.ets_t1, full.header.ets_t1)


def test_raw_field_filter_matches_unfiltered(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        full = reader.arrays()

        # reading without the header must not change the detector payload, which relies
        # on the run number used by the MDC fixes and on the ETS state
        for field in ("mdc", "tof", "cgem"):
            assert ak.array_equal(reader.arrays(filter_name=[field])[field], full[field])


def test_raw_filter_must_match_a_field(test_data_dir):
    path = str(test_data_dir / "test_raw_data.raw")

    with p3.open_raw(path) as reader:
        with pytest.raises(ValueError, match="does not match any available field"):
            reader.arrays(filter_name="mcd")

        with pytest.raises(ValueError, match="does not match any available field"):
            reader.iterate(filter_name=[])

    with pytest.raises(ValueError, match="does not match any available field"):
        p3.concatenate_raw(path, filter_name="mcd")

    with pytest.raises(ValueError, match="does not match any available field"):
        p3.iterate_raw(path, filter_name="mcd")


def test_raw_evt_header_is_a_deprecated_alias(test_data_dir):
    with p3.open_raw(test_data_dir / "test_raw_data.raw") as reader:
        # `None` and `"*"` already select `header`, so they must not deprecate it
        with warnings.catch_warnings():
            warnings.simplefilter("error", DeprecationWarning)
            full = reader.arrays()
            assert reader.arrays(filter_name="*").fields == full.fields

        with pytest.warns(DeprecationWarning, match="`evt_header` is deprecated"):
            only_header = reader.arrays(filter_name=["evt_header"])

        assert only_header.fields == ["header"]
        assert ak.array_equal(only_header.header.evt_no, full.header.evt_no)

        with pytest.warns(DeprecationWarning, match="Use `header` instead"):
            single = reader.arrays(filter_name="evt_header")

        assert single.fields == ["header"]

        with pytest.warns(DeprecationWarning, match="Use `header` instead"):
            globbed = reader.arrays(filter_name="evt_*")

        assert globbed.fields == ["header"]

        with pytest.warns(DeprecationWarning, match="Use `header` instead"):
            mixed = reader.arrays(filter_name=["evt_header", "cgem"])

        assert mixed.fields == ["header", "cgem"]


def _make_raw_event(payload_id, payload_words, detev_type=0, run_no=91668, evt_no=1):
    """
    Build a minimal one-event raw buffer for the synthetic field tests.
    """
    source_id = payload_id << 16
    rod_n_status = 1
    data_length = rod_n_status + len(payload_words)

    rob_total = 8 + 9 + data_length + 3
    ros_total = 11 + rob_total
    sub_total = 8 + ros_total
    event_total = 18 + sub_total

    words = [
        # FullEventFragment
        0xAA1234AA,
        event_total,
        18,
        0x03000000,
        0,
        1,
        0,
        10,  # n specific
        0,
        evt_no,
        run_no,
        1,
        0,
        0,
        0,
        0,
        0,
        0,
        # SubDetectorFragment
        0xBB1234BB,
        sub_total,
        8,
        0x03000000,
        source_id,
        1,
        0,
        0,
        # ROS
        0xCC1234CC,
        ros_total,
        11,
        0x03000000,
        source_id,
        1,
        0,
        3,
        run_no,
        1,
        0,
        # ROB
        0xDD1234DD,
        rob_total,
        8,
        0x03000000,
        source_id,
        1,
        0,
        0,
        # ROD
        0xEE1234EE,
        9,
        0x03000000,
        source_id,
        run_no,
        1,
        0,
        0,
        detev_type,
        # one ROD status word followed by the payload
        0,
    ]
    words += list(payload_words)
    words += [rod_n_status, len(payload_words), 0]
    return np.asarray(words, dtype=np.uint32)


@pytest.fixture(scope="session")
def raw_info_tables(test_data_dir):
    from pybes3.io import raw_io

    raw_io.RawBinaryReader(test_data_dir / "test_raw_data.raw").close()
    return raw_io._info_tables


def _read_synthetic(raw_info_tables, words, fields):
    from pybes3.io import raw_io
    from pybes3.kernels import _io

    raw = _io.read_bes_raw(words, ["header", *fields], raw_info_tables)
    return raw_io._raw_dict_to_ak(raw)


def test_raw_ets_synthetic(raw_info_tables):
    payload = [0, 0xFFFFFFFF] + [0] * 8
    payload += [0xCF00023B, 0x00123456, 0xD1000001, 0x00000002]

    arr = _read_synthetic(
        raw_info_tables,
        _make_raw_event(0xA5, payload, detev_type=0x2),
        ["trigGTD"],
    )

    assert arr.header.ets_t1[0] == 179 * 2_000_000 + 0x123456
    assert arr.header.ets_t2[0] == 2_000_000 + 2
    assert ak.num(arr.trigGTD)[0] == 0


def test_raw_ets_no_t2_synthetic(raw_info_tables):
    payload = [0, 0xFFFFFFFF] + [0] * 8
    payload += [0xCF00023B, 0x00123456, 0xF0F0F0F0, 0xF0F0F0F0]

    arr = _read_synthetic(raw_info_tables, _make_raw_event(0xA5, payload, 0x2), [])

    assert arr.header.ets_t1[0] == 179 * 2_000_000 + 0x123456
    assert arr.header.ets_t2[0] == 0


def test_raw_zdd_synthetic(raw_info_tables):
    payload = [
        0xA0000000 | 7,  # board marker and size in words
        0x00000001,  # board id 0, channel mask 0x01
        0x0000002A,  # counter
        0x0000002B,  # time tag
        0x00000003,  # channel size in words, including this word
        0x80000001,  # one stored fragment of one word
        0x11223344,  # sample bytes
    ]

    arr = _read_synthetic(raw_info_tables, _make_raw_event(0xA6, payload), ["zdd"])

    channel = arr.zdd[0][0]
    assert channel.m_boardId == 0
    assert channel.m_chId == 0
    assert channel.m_counter == 0x2A
    assert channel.m_timeTag == 0x2B
    assert channel.m_scanCode == -1
    assert len(channel.m_fragments) == 1

    fragment = channel.m_fragments[0]
    assert fragment.m_startIndex == 0
    assert fragment.m_length == 4
    assert ak.to_list(fragment.m_sample) == [0x44, 0x33, 0x22, 0x11]


def test_raw_mc_synthetic(raw_info_tables):
    payload = [(1 << 16) | 2]
    payload += [(3 << 16) | (0 << 8) | 1, 211, 1]
    payload += list(struct.unpack("<8I", struct.pack("<4d", 1.0, 2.0, 3.0, 4.0)))
    payload += list(struct.unpack("<8I", struct.pack("<4d", 10.0, 20.0, 30.0, 40.0)))
    payload += list(struct.unpack("<8I", struct.pack("<4d", 11.0, 21.0, 31.0, 41.0)))

    arr = _read_synthetic(
        raw_info_tables,
        _make_raw_event(0xF1, payload),
        ["mc"],
    )

    particle = arr.mc[0][0]
    assert particle.m_trackIndex == 3
    assert particle.m_vertexIndex0 == 0
    assert particle.m_vertexIndex1 == 1
    assert particle.m_particleProperty == 211
    assert particle.m_statusFlags == 1
    assert [particle.m_px, particle.m_py, particle.m_pz, particle.m_energy] == [
        1.0,
        2.0,
        3.0,
        4.0,
    ]
    assert [particle.m_vx, particle.m_vy, particle.m_vz, particle.m_vt] == [
        10.0,
        20.0,
        30.0,
        40.0,
    ]
    assert [particle.m_fvx, particle.m_fvy, particle.m_fvz, particle.m_fvt] == [
        11.0,
        21.0,
        31.0,
        41.0,
    ]


def test_raw_fields_match_boss(test_data_dir, raw_event):
    """
    Compare the new raw fields against the BOSS reference written by ExportRawFieldsAlg.
    """
    ref = uproot.open(test_data_dir / "ref_raw_fields.root")

    ref_hdr = ref["evt_header"].arrays(library="np")
    evt = raw_event.header

    assert np.array_equal(np.asarray(evt.evt_no), ref_hdr["evt_no"])
    assert np.array_equal(np.asarray(evt.run_no), ref_hdr["run_no"])
    assert np.array_equal(np.asarray(evt.evt_time), ref_hdr["time"])
    assert np.array_equal(np.asarray(evt.flag1), ref_hdr["flag1"])

    assert np.array_equal(
        np.asarray(evt.ets_t1, dtype=np.uint64),
        ref_hdr["etsT1"].astype(np.uint64),
    )
    assert np.array_equal(
        np.asarray(evt.ets_t2, dtype=np.uint64),
        ref_hdr["etsT2"].astype(np.uint64),
    )

    # ef_word1 is the event type, ef_word2 packs algorithm and criteria,
    # ef_word3 is the version and ef_word4 is the float32 total energy.
    assert np.array_equal(np.asarray(evt.ef_event_type), ref_hdr["ef_word1"])
    assert np.array_equal(np.asarray(evt.ef_algorithm), ref_hdr["ef_algorithm"])
    assert np.array_equal(np.asarray(evt.ef_criteria), ref_hdr["ef_criteria"])
    assert np.array_equal(np.asarray(evt.evt_tag2), ref_hdr["ef_word2"])
    assert np.array_equal(np.asarray(evt.ef_version), ref_hdr["ef_word3"])
    ref_energy = np.frombuffer(
        ref_hdr["ef_word4"].astype(np.uint32).tobytes(), dtype=np.float32
    )
    assert np.array_equal(np.asarray(evt.ef_energy, dtype=np.float32), ref_energy)

    ref_hlt = ref["hlt"].arrays()
    assert ak.array_equal(raw_event.hlt.m_words, ref_hlt["m_words"])

    ref_mdc = ref["mdc"].arrays()
    assert ak.array_equal(raw_event.mdc.m_intId, ref_mdc["m_intId"])
    assert ak.array_equal(raw_event.mdc.m_chargeChannel, ref_mdc["m_chargeChannel"])
    assert ak.array_equal(raw_event.mdc.m_timeChannel, ref_mdc["m_timeChannel"])
    assert ak.array_equal(raw_event.mdc.m_overflow, ref_mdc["m_overflow"])

    # The jagged comparisons use `ak.all(a == b)` rather than `ak.array_equal`,
    # which reports nested empty lists as unequal.
    ref_lumi = ref["lumi"].arrays()
    assert np.array_equal(
        np.asarray(ak.num(raw_event.lumi), dtype=np.int64),
        np.asarray(ref_lumi["index"], dtype=np.int64),
    )
    for column in ["m_intId", "m_timeChannel", "m_chargeChannel", "m_overflow"]:
        assert ak.all(getattr(raw_event.lumi, column) == ref_lumi[column]), column

    ref_zdd = ref["zdd"].arrays()
    assert np.array_equal(
        np.asarray(ak.num(raw_event.zdd), dtype=np.int64),
        np.asarray(ref_zdd["index"], dtype=np.int64),
    )
    for column in ["m_boardId", "m_counter", "m_timeTag", "m_chId", "m_scanCode"]:
        assert ak.all(getattr(raw_event.zdd, column) == ref_zdd[column]), column
    assert ak.all(
        ak.num(raw_event.zdd.m_fragments.m_startIndex, axis=-1) == ref_zdd["m_nFragment"]
    )
    assert ak.all(ak.sum(raw_event.zdd.m_fragments.m_length, axis=-1) == ref_zdd["m_nSample"])

    ref_mc = ref["mc"].arrays()
    assert np.array_equal(
        np.asarray(ak.num(raw_event.mc), dtype=np.int64),
        np.asarray(ref_mc["index"], dtype=np.int64),
    )
    for column in [
        "m_trackIndex",
        "m_vertexIndex0",
        "m_vertexIndex1",
        "m_particleProperty",
        "m_statusFlags",
        "m_px",
        "m_py",
        "m_pz",
        "m_energy",
        "m_vx",
        "m_vy",
        "m_vz",
        "m_vt",
        "m_fvx",
        "m_fvy",
        "m_fvz",
        "m_fvt",
    ]:
        assert ak.all(getattr(raw_event.mc, column) == ref_mc[column]), column


if __name__ == "__main__":
    import pytest

    pytest.main([__file__, "-v", "-s"])
