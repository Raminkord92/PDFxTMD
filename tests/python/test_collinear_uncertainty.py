"""Regression cases for replica statistics, parameter errors and edge behavior."""
import math
from pathlib import Path

import numpy as np
import pdfxtmd as pdf
import pytest


def make_set(name, error, count, percentile=False):
    folder = Path(name)
    info = folder / f"{name}.info"
    info.write_text(info.read_text().replace("symmhessian", error)
                    .replace("NumMembers: 3", f"NumMembers: {count}"))
    for i in range(3, count):
        (folder / f"{name}_{i:04d}.dat").write_bytes((folder / f"{name}_0000.dat").read_bytes())
    return pdf.CPDFSet(name, alternativeReplicaUncertainty=percentile)


@pytest.mark.parametrize("replicas", [[7], [8, 2], [4, 9, 3], [2, 9, 1, 4], [4, 5, 6, 8, 3]])
def test_replica_quantiles(grid_sets, replicas):
    group = make_set(grid_sets[0], "replicas", 1 + len(replicas), True)
    for cl in (0, 20, 50, 68.27, 90, 95, 100):
        result = group.Uncertainty([999] + replicas, cl)
        lower, median, upper = np.quantile(replicas, [(1 - cl / 100) / 2, 0.5,
                                                     (1 + cl / 100) / 2])
        if cl == 100:
            assert result.scale == 1
        assert result.central == pytest.approx(median)
        assert result.errplus == pytest.approx(upper - median)
        assert result.errminus == pytest.approx(median - lower)
    for invalid in [100.01, math.nan]:
        with pytest.raises(RuntimeError):
            group.Uncertainty([999] + replicas, invalid)


@pytest.mark.parametrize("alternative", [False, True])
def test_replica_center_and_correlation(grid_sets, alternative):
    group = make_set(grid_sets[0], "replicas+as", 6, alternative)
    # Both the nominal and the final two variations are excluded from statistics.
    a = [10, 2, 4, 9, 1, 13]
    b = [-2, 1, 5, 3, 999, -999]
    result = group.Uncertainty(a)
    assert result.central == pytest.approx(4 if alternative else 5)
    assert group.Correlation(a, b) == pytest.approx(np.corrcoef(a[1:4], b[1:4])[0, 1])
    assert group.Correlation(a, a) == pytest.approx(1)
    assert math.isnan(group.Correlation(a, [0, 1, 1, 1, 2, 3]))
    with pytest.raises(RuntimeError):
        group.Uncertainty(a, 100)  # Gaussian scaling for parameter errors is unbounded.
    if not alternative:
        assert result.errsymm_pdf == pytest.approx(np.std(a[1:4], ddof=1))
    else:
        half = group.Uncertainty(a, 50)
        assert (half.errminus_pdf, half.errplus_pdf) == pytest.approx((1, 2.5))
        assert half.errplus_par == pytest.approx(9 * half.scale)
        assert half.errminus_par == pytest.approx(3 * half.scale)
        assert half.scale == pytest.approx(0.67448975)


def test_combined_parameter_errors(grid_sets):
    group = make_set(grid_sets[0], "symmhessian+as+#mass*$fit", 7)
    values = [10, 13, 6, 8, 11, 14, 7]
    for cl in (-1, 90):
        r = group.Uncertainty(values, cl)
        assert r.errsymm_pdf == pytest.approx(5 * r.scale)
        assert r.errparts[1:] == [(1, 2), (4, 3)]
        assert r.errplus_par == pytest.approx(math.sqrt(17) * r.scale)
        assert r.errminus_par == pytest.approx(math.sqrt(13) * r.scale)
        assert r.errplus == pytest.approx(math.sqrt(42) * r.scale)
        assert r.errminus == pytest.approx(math.sqrt(38) * r.scale)
        assert r.errsymm == pytest.approx((r.errplus + r.errminus) / 2)


def test_invalid_parameter_count(grid_sets):
    with pytest.raises(RuntimeError, match="Parameter variations"):
        make_set(grid_sets[0], "replicas+as+mass", 3)


def test_hessian_errors_keep_pdf_component(grid_sets):
    group = make_set(grid_sets[0], "hessian", 3, True)
    native = group.Uncertainty([10, 13, 11])
    assert native.errsymm_pdf == pytest.approx(1)
    assert native.errsymm == pytest.approx(1.5)
    assert group.Uncertainty([10, 13, 11], 90).errplus > native.errplus


def test_nearest_clamps_only_outside_coordinates(grid_sets):
    name = grid_sets[0]
    with (Path(name) / f"{name}.info").open("a") as out:
        out.write("Extrapolator: CNearestPointExtrapolator\n")
    path = Path(name) / f"{name}_0000.dat"
    lines = path.read_text().splitlines()[:6]
    lines += [f"{i} {i+1} {i+2}" for i in range(25)]
    path.write_text("\n".join(lines + ["---"]) + "\n")
    obj = pdf.GenericCPDFFactory().mkCPDF(name, 0)
    for x, q2 in [(1e-6, 62), (0.8, 62), (0.03, 1), (0.03, 9000), (0.8, 9000)]:
        expected = obj.pdf_all(min(max(x, 0.001), 0.5), min(max(q2, 4), 2500))
        assert obj.pdf_all(x, q2) == pytest.approx(expected)
        assert obj.pdf(pdf.PartonFlavor.g, x, q2) == pytest.approx(expected[6])


def test_alpha_low_scale_and_short_subgrids(grid_sets):
    name = grid_sets[0]
    info = Path(name) / f"{name}.info"
    info.write_text(info.read_text().replace("[2, 5, 10, 20, 50]", "[2, 4, 4, 8, 8]"))
    group = pdf.CPDFSet(name)
    assert group.alphasQ2(1) == pytest.approx(0.3 * 0.3 / 0.25)
    assert group.alphasQ2(8) == pytest.approx(0.275)
    assert group.alphasQ2(16) == pytest.approx(0.2)
    assert group.alphasQ2(32) == pytest.approx(0.185)
    assert group.alphasQ2(64) == pytest.approx(0.13)
