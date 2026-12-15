"""Loading shares metadata within one set, while new loads see file edits."""
import ctypes
import os
from pathlib import Path
import struct
import sys

import pdfxtmd as pdf
import pytest


@pytest.mark.skipif(sys.platform != "linux", reason="requires inotify")
@pytest.mark.parametrize("kind", ["CPDF", "TMD"])
def test_one_metadata_open_per_load(grid_sets, kind, tmp_path, monkeypatch):
    # Watch close events too so Linux cannot coalesce consecutive opens.
    monkeypatch.setenv("HOME", str(tmp_path))
    config = tmp_path / ".PDFxTMDLib" / "config.yaml"
    config.parent.mkdir()
    config.write_text("paths: []\n")
    if kind == "CPDF":
        name, direct, factory, group = (grid_sets[0], pdf.CollinearPDF,
                                        pdf.GenericCPDFFactory().mkCPDF, pdf.CPDFSet)
        def evaluate(member):
            return member.pdf(pdf.PartonFlavor.g, 0.01, 100.)
    else:
        name, direct, factory, group = (grid_sets[1], pdf.TMDPDF,
                                        pdf.GenericTMDFactory().mkTMD, pdf.TMDSet)
        def evaluate(member):
            return member.tmd(pdf.PartonFlavor.g, 0.01, 4., 100.)

    in_open, in_close_nowrite = 0x20, 0x10
    libc = ctypes.CDLL(None, use_errno=True)
    fd = libc.inotify_init1(os.O_NONBLOCK | os.O_CLOEXEC)
    if fd < 0:
        pytest.skip(f"inotify unavailable, errno {ctypes.get_errno()}")
    try:
        watches = [libc.inotify_add_watch(fd, os.fsencode(path), in_open | in_close_nowrite)
                   for path in (Path(name) / f"{name}.info", config)]
        assert min(watches) >= 0

        def opens():
            ids = []
            while True:
                try:
                    data = os.read(fd, 65536)
                except BlockingIOError:
                    return [ids.count(wd) for wd in watches]
                # Individual file watches have no variable-length filename.
                for wd, mask, _, length in struct.iter_unpack("iIII", data):
                    assert length == 0
                    if mask & in_open:
                        ids.append(wd)

        for create in (direct, factory):
            member = create(name, 0)
            assert opens() == [1, 1]
            expected = evaluate(member)
            assert opens() == [0, 0]
        members = group(name)
        assert len(members) == 3
        assert opens() == [1, 1]
        for _ in range(10):
            assert evaluate(members[0]) == pytest.approx(expected)
            members.getStdPDFInfo()
            members.getPDFErrorInfo()
            members.alphasQ2(100.)
        assert opens() == [0, 0]
    finally:
        os.close(fd)


def test_new_set_observes_metadata_changes(grid_sets):
    name, _ = grid_sets
    path = Path(name) / f"{name}.info"
    original = path.read_text()
    first = pdf.CPDFSet(name)
    path.write_text(original.replace("Python binding test grid", "Updated description")
                    .replace("0.25, 0.2,", "0.25, 0.22,"))
    second = pdf.CPDFSet(name)
    assert first.getStdPDFInfo().SetDesc == "Python binding test grid"
    assert second.getStdPDFInfo().SetDesc == "Updated description"
    assert first.alphasQ2(100.) == pytest.approx(0.2)
    assert second.alphasQ2(100.) == pytest.approx(0.22)
    path.unlink()
    with pytest.raises(RuntimeError, match="not found"):
        pdf.CPDFSet(name)
