// Build against either checkout with -Iinclude and src/Common/AllFlavorsShape.cpp.
// Optional argument: write all computed results as native doubles for comparison.
#include "PDFxTMDLib/Implementation/Interpolator/Collinear/SPDF/CLHAPDFBicubicInterpolator.h"
#include "PDFxTMDLib/Implementation/Interpolator/TMD/SPDF/TTrilinearInterpolator.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <random>

using namespace PDFxTMD;
namespace
{
template <typename Shape> struct Reader : IReader<Reader<Shape>>
{
    Shape data;
    Shape getData() const { return data; }
};

std::vector<double> axis(size_t n, double lo, double hi)
{
    std::vector<double> values(n);
    for (size_t i = 0; i < n; ++i)
        values[i] = std::exp(lo + (hi - lo) * i / (n - 1));
    return values;
}

struct Query
{
    double x, kt2, mu2;
};

template <class F>
void measure(const char *label, const std::vector<Query> &points, F evaluate, std::ofstream &dump)
{
    using Clock = std::chrono::steady_clock;
    using Result = decltype(evaluate(points.front()));
    std::vector<Result> results(points.size());
    auto run = [&] {
        for (size_t i = 0; i < points.size(); ++i)
            results[i] = evaluate(points[i]);
    };
    run();
    if (dump.is_open())
        dump.write(reinterpret_cast<const char *>(results.data()), results.size() * sizeof(Result));
    const auto start = Clock::now();
    run();
    const auto ns = std::chrono::duration<double, std::nano>(Clock::now() - start).count();
    double sum = 0;
    for (const auto &row : results)
        for (double value : row)
            sum += value;
    std::cout << label << " " << ns / points.size() << " ns/query " << std::setprecision(17)
              << sum << std::setprecision(8) << '\n';
}
} // namespace

int main(int argc, char **argv)
{
    std::ofstream dump;
    if (argc > 1)
    {
        dump.exceptions(std::ios::failbit | std::ios::badbit);
        dump.open(argv[1], std::ios::binary);
    }
    std::mt19937_64 rng(42);
    std::uniform_real_distribution<double> uniform(0, 1);
    std::vector<Query> points(200000);
    for (auto &p : points)
        p = {std::exp(-10 * uniform(rng)), std::exp(6 * uniform(rng)), std::exp(12 * uniform(rng))};

    Reader<DefaultAllFlavorTMDShape> t;
    Reader<DefaultAllFlavorShape> c;
#ifdef BENCHMARK_EXTERNAL_GRIDS
    // Link the native library and run from the directory containing both sets.
    TDefaultLHAPDF_TMDReader tmdReader;
    tmdReader.read("PB-LO-HERAI+II-2020-set2", 0);
    t.data = tmdReader.getData();
    CDefaultLHAPDFFileReader pdfReader;
    pdfReader.read("CT18NLO", 0);
    c.data = pdfReader.getData();
    for (auto &point : points)
        point.mu2 *= 2; // Stay inside both grids.
#else
    t.data.x_vec = axis(48, -10, 0);
    t.data.kt2_vec = axis(24, 0, 6);
    t.data.mu2_vec = axis(20, 0, 12);
    t.data.finalizeXKt2P2();
    for (auto pid : standardPartonFlavors)
    {
        auto &grid = t.data.grids[pid];
        grid.resize(48 * 24 * 20);
        for (double &v : grid)
            v = uniform(rng);
    }
    c.data.x_vec = axis(128, -10, 0);
    c.data.mu2_vec = axis(48, 0, 12);
    for (auto pid : standardPartonFlavors)
        c.data._pids.push_back(pid == PartonFlavor::gNS ? 21 : static_cast<int>(pid));
    c.data.initPidLookup();
    c.data.finalizeXP2();
    c.data.grids_flat.resize(128 * 48 * DEFAULT_TOTAL_PDFS);
    for (double &v : c.data.grids_flat)
        v = uniform(rng);
#endif
    TTrilinearInterpolator<decltype(t)> tmd;
    tmd.initialize(&t);

    CLHAPDFBicubicInterpolator<decltype(c)> pdf;
    pdf.initialize(&c);

    using Values = std::array<double, DEFAULT_TOTAL_PDFS>;
    measure("tmd_one", points, [&](Query p) {
        return std::array<double, 1>{tmd.interpolate(PartonFlavor::u, p.x, p.kt2, p.mu2)};
    }, dump);
    measure("tmd_all", points, [&](Query p) {
        Values values;
        tmd.interpolate(p.x, p.kt2, p.mu2, values);
        return values;
    }, dump);
    measure("pdf_one", points, [&](Query p) {
        return std::array<double, 1>{pdf.interpolate(PartonFlavor::u, p.x, p.mu2)};
    }, dump);
    measure("pdf_all", points, [&](Query p) {
        Values values;
        pdf.interpolate(p.x, p.mu2, values);
        return values;
    }, dump);
}
