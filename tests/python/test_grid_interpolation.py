"""Small grids with independent, nonconstant interpolation targets."""
import math
from pathlib import Path

import pdfxtmd as pdf
import pytest


def test_bilinear_pid_mapping(grid_sets):
    name, _ = grid_sets
    with (Path(name) / f"{name}.info").open("a") as info:
        info.write("Interpolator: CLHAPDFBilinearInterpolator\n")
    obj = pdf.GenericCPDFFactory().mkCPDF(name, 0)
    assert obj.pdf(pdf.PartonFlavor.d, 0.02, 16) == pytest.approx(4)
    assert obj.pdf(pdf.PartonFlavor.g, 0.02, 16) == pytest.approx(10)
    expected = [0.] * 13
    expected[6:9] = [10, 4, 6]
    assert obj.pdf_all(0.02, 16) == pytest.approx(expected)


@pytest.mark.parametrize("bilinear", [False, True])
def test_subgrid_threshold(grid_sets, bilinear):
    name, _ = grid_sets
    if bilinear:
        with (Path(name) / f"{name}.info").open("a") as info:
            info.write("Interpolator: CLHAPDFBilinearInterpolator\n")
    # Q=5 belongs to both blocks. The right-hand limit has different values
    # and columns, including a flavor absent from the first block.
    (Path(name) / f"{name}_0000.dat").write_text(
        "PdfType: central\nFormat: lhagrid1\n---\n"
        "0.001 0.01 0.05 0.1 0.5\n2 5\n1 21\n" + "4 10\n" * 10 +
        "---\n0.001 0.01 0.05 0.1 0.5\n5 50\n21 2 1\n" + "20 6 8\n" * 10 + "---\n"
    )
    obj = pdf.GenericCPDFFactory().mkCPDF(name, 0)
    for q2, gluon, up in [(24.99, 10, 0), (25, 20, 6), (26, 20, 6), (2500, 20, 6)]:
        assert obj.pdf(pdf.PartonFlavor.g, 0.025, q2) == pytest.approx(gluon)
        assert obj.pdf(pdf.PartonFlavor.u, 0.025, q2) == pytest.approx(up)


def test_tmd_gluon_alias(grid_sets):
    _, name = grid_sets
    obj = pdf.GenericTMDFactory().mkTMD(name, 0)
    assert obj.tmd(pdf.PartonFlavor.g, 0.02, 4, 16) == pytest.approx(2.5)
    assert obj.tmd_all(0.02, 4, 16)[6] == pytest.approx(2.5)


def _tmdlib_file(grid_sets):
    _, name = grid_sets
    info = Path(name) / f"{name}.info"
    info.write_text(info.read_text().replace("lhagrid_tmd1", "allflavorUpdf") +
                    "TMDScheme: PB TMD\n")
    return name, Path(name) / f"{name}_0000.dat"


def test_tmdlib_unequal_axes(grid_sets):
    name, path = _tmdlib_file(grid_sets)
    rows = ["header"] * 4
    for lk in [0.5, 1.5, 3.5]:
        for lx in [-6, -2]:
            for lp in [1, 2, 3, 3.5]:
                val = 20 + 2 * lx + 3 * lk + 4 * lp
                rows.append(" ".join(map(str, [lx, lk, lp] + [val + i for i in range(14)])))
    path.write_text("\n".join(rows) + "\n")
    obj = pdf.GenericTMDFactory().mkTMD(name, 0)
    for lx, lk, lp in [(-4, 2, 1.25), (-5, 3, 2.5), (-2, 1.5, 3)]:
        args = math.exp(lx), math.exp(lk), math.exp(2 * lp)
        expected = [(20 + 2 * lx + 3 * lk + 4 * lp + i) / args[1] for i in range(13)]
        assert obj.tmd(pdf.PartonFlavor.g, *args) == pytest.approx(expected[6])
        assert obj.tmd_all(*args) == pytest.approx(expected)


@pytest.mark.parametrize("kind", ["CPDF", "TMD"])
@pytest.mark.parametrize("bad_row", ["4 6 bad", "4 6", ""])
def test_invalid_table(grid_sets, kind, bad_row):
    name = grid_sets[kind == "TMD"]
    path = Path(name) / f"{name}_0000.dat"
    path.write_text(path.read_text().replace("4 6 10\n", bad_row + "\n", 1))
    factory = pdf.GenericCPDFFactory().mkCPDF if kind == "CPDF" else pdf.GenericTMDFactory().mkTMD
    with pytest.raises(ValueError, match="(Invalid|incomplete)"):
        factory(name, 0)


def test_tmdlib_singleton_unit_scales(grid_sets):
    name, path = _tmdlib_file(grid_sets)
    path.write_text("header\n" * 4 + "-2 0 0 " + " ".join(["3"] * 14) + "\n")
    obj = pdf.GenericTMDFactory().mkTMD(name, 0)
    assert obj.tmd_all(math.exp(-2), 1, 1) == pytest.approx([3] * 13)


def test_tmdlib_incomplete_row(grid_sets):
    name, path = _tmdlib_file(grid_sets)
    path.write_text("header\n" * 4 + "-2 1 1 " + " ".join(["3"] * 14) + "\n-2 2 1 3\n")
    with pytest.raises(ValueError, match="incomplete"):
        pdf.GenericTMDFactory().mkTMD(name, 0)


def test_tmd_nonconstant_and_clipping(grid_sets):
    _, name = grid_sets
    path = Path(name) / f"{name}_0000.dat"
    rows = ["PdfType: central", "Format: lhagrid_tmd1", "---", "0.01 0.1 0.5",
            "1 5", "2 4 8 16", "1 2 0"]
    for x in [0.01, 0.1, 0.5]:
        for kt in [1, 5]:
            for q in [2, 4, 8, 16]:
                value = 10 + math.log(x) + 2 * math.log(kt * kt) + 3 * math.log(q * q)
                rows.append(f"-1 {value} {2 * value}")
    path.write_text("\n".join(rows) + "\n")
    obj = pdf.GenericTMDFactory().mkTMD(name, 0)
    for x, kt2, mu2 in [(0.01, 1, 4), (0.03, 3, 10), (0.5, 25, 256)]:
        expected = (10 + math.log(x) + 2 * math.log(kt2) + 3 * math.log(mu2)) / kt2
        values = obj.tmd_all(x, kt2, mu2)
        assert values[6:9] == pytest.approx([2 * expected, 0, expected])
        assert obj.tmd(pdf.PartonFlavor.g, x, kt2, mu2) == pytest.approx(2 * expected)
        assert obj.tmd(pdf.PartonFlavor.b, x, kt2, mu2) == 0
