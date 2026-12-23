// RouteOpt benchmark runner.  Writes raw measurements as CSV files.
//
//   benchmark <output-dir> [--quick]
//
// Protocol (fixed in report/hypotheses.md before any run):
//   seeds 612..621, 5 repetitions, one untimed warm-up + validation per (algorithm, n, seed),
//   randomized run order (fixed shuffle seed), short calls batched until a
//   timed sample lasts >= 10 ms, 60 s timeout, validation outside timing.
//
// Files:
//   runtime.csv        time + accounted memory, Uniform family   (H2, H3)
//   quality.csv        cost vs OPT, 4 families, small n           (H1, H4, H5)
//   quality_large.csv  cost vs MST lower bound, large n           (extra)
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <tuple>
#include "tsp.h"
#include "generators.h"
using namespace std;

TourResult solve(const string& algorithm, const Matrix& d) {
    if (algorithm == "bruteforce") return bruteForce(d);
    if (algorithm == "heldkarp") return heldKarp(d);
    if (algorithm == "doubletree") return mstDoubleTree(d);
    return nearestNeighbor(d);
}

double seconds(chrono::steady_clock::time_point a, chrono::steady_clock::time_point b) {
    return chrono::duration<double>(b - a).count();
}

volatile long long sink = 0;   // keeps the compiler from skipping timed calls

int main(int argc, char** argv) {
    if (argc < 2) { cerr << "usage: benchmark <output-dir> [--quick]\n"; return 2; }
    string out = argv[1];
    bool quick = (argc > 2 && string(argv[2]) == "--quick");

    vector<unsigned> seeds;
    for (unsigned s = 612; s <= (quick ? 613u : 621u); s++) seeds.push_back(s);
    int reps = quick ? 2 : 5;
    const double MIN_SAMPLE = 0.010, TIMEOUT = 60.0;

    // ------------------------------------------------------------------ runtime
    map<string, vector<int>> sizes = {
        {"bruteforce", {4, 6, 8, 10, 11, 12}},
        {"heldkarp",   {4, 6, 8, 10, 12, 15, 18, 20, 22, 23}},
        {"doubletree", {4, 6, 8, 10, 100, 200, 400, 800, 1600, 2000}},
        {"nearest",    {4, 6, 8, 10, 100, 200, 400, 800, 1600, 2000}},
    };
    if (quick) { sizes["bruteforce"] = {4, 6, 8, 10}; sizes["heldkarp"] = {4, 6, 8, 10, 12, 15, 23}; }

    struct Job { string alg; int n; unsigned seed; int rep; };
    vector<Job> jobs;
    for (auto& [alg, ns] : sizes)
        for (int n : ns)
            for (unsigned s : seeds)
                for (int r = 1; r <= reps; r++) jobs.push_back({alg, n, s, r});

    // randomized order, reproducible: Fisher-Yates with a fixed seed
    mt19937 shuffler(2026);
    for (int i = (int)jobs.size() - 1; i > 0; i--)
        swap(jobs[i], jobs[(int)(shuffler() / 4294967296.0 * (i + 1))]);

    ofstream rt(out + "/runtime.csv");
    rt << "algorithm,family,n,seed,rep,calls,ns_per_call,cost,aux_bytes,status\n";

    set<pair<string, int>> timedOut;
    struct Checked { long long cost; long long aux; string status; };
    map<tuple<string, int, unsigned>, Checked> checked;
    int done = 0;
    for (const Job& j : jobs) {
        if (++done % 100 == 0) cerr << "runtime " << done << "/" << jobs.size() << "\n";
        string prefix = j.alg + ",uniform," + to_string(j.n) + "," + to_string(j.seed) + "," + to_string(j.rep) + ",";
        if (timedOut.count({j.alg, j.n})) { rt << prefix << ",,,,timeout\n"; continue; }

        Matrix d = generateInstance("uniform", j.n, j.seed);

        // first time this (algorithm, n, seed) appears: untimed warm-up + validation
        auto key = make_tuple(j.alg, j.n, j.seed);
        if (!checked.count(key)) {
            try {
                TourResult r = solve(j.alg, d);
                bool ok = isValidTour(r.tour, j.n) && calculateCost(r.tour, d) == r.cost;
                checked[key] = {r.cost, (long long)r.auxBytes, ok ? "ok" : "invalid"};
            } catch (const length_error&) {
                checked[key] = {0, 0, "unsupported"};   // e.g. Held-Karp above the 1 GiB cap
            }
        }
        Checked c = checked[key];
        if (c.status != "ok") { rt << prefix << ",,,," << c.status << "\n"; continue; }

        long long calls = 1;
        double elapsed;
        while (true) {
            auto t0 = chrono::steady_clock::now();
            for (long long c = 0; c < calls; c++) sink = sink + solve(j.alg, d).cost;
            elapsed = seconds(t0, chrono::steady_clock::now());
            if (elapsed >= MIN_SAMPLE || elapsed > TIMEOUT) break;
            calls *= 2;
        }
        if (elapsed > TIMEOUT) { timedOut.insert({j.alg, j.n}); rt << prefix << ",,,,timeout\n"; continue; }
        rt << prefix << calls << "," << (long long)(elapsed / calls * 1e9) << ","
           << c.cost << "," << c.aux << ",ok\n";
    }
    rt.close();

    // ------------------------------------------------------------------ quality (small n, OPT known)
    ofstream q(out + "/quality.csv");
    q << "family,n,seed,algorithm,cost,opt,mst_weight,is_metric,valid\n";
    for (const string& fam : FAMILIES) {
        for (int n : {4, 6, 8, 10, 12}) {
            cerr << "quality " << fam << " n=" << n << "\n";
            for (unsigned s : seeds) {
                Matrix d = generateInstance(fam, n, s);
                long long opt = heldKarp(d).cost;
                long long mst = primMST(d).weight;
                bool metric = isMetric(d);
                for (string alg : {"bruteforce", "heldkarp", "doubletree", "nearest"}) {
                    if (alg == "bruteforce" && n > 10) continue;   // keeps the run short; HK is checked against BF up to 10
                    TourResult r = solve(alg, d);
                    bool valid = isValidTour(r.tour, n) && calculateCost(r.tour, d) == r.cost;
                    q << fam << "," << n << "," << s << "," << alg << "," << r.cost << "," << opt << ","
                      << mst << "," << metric << "," << valid << "\n";
                }
            }
        }
    }
    q.close();

    // ------------------------------------------------------------------ quality (large n, MST lower bound)
    ofstream ql(out + "/quality_large.csv");
    ql << "family,n,seed,algorithm,cost,mst_weight,valid\n";
    for (string fam : {"uniform", "clustered", "grid"}) {
        for (int n : {100, 200, 400, 800, 1600, 2000}) {
            cerr << "quality_large " << fam << " n=" << n << "\n";
            for (unsigned s : seeds) {
                Matrix d = generateInstance(fam, n, s);
                long long mst = primMST(d).weight;
                for (string alg : {"doubletree", "nearest"}) {
                    TourResult r = solve(alg, d);
                    bool valid = isValidTour(r.tour, n) && calculateCost(r.tour, d) == r.cost;
                    ql << fam << "," << n << "," << s << "," << alg << "," << r.cost << "," << mst << "," << valid << "\n";
                }
            }
        }
    }
    cerr << "done, sink=" << sink << "\n";
    return 0;
}
