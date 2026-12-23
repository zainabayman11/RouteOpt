// RouteOpt command-line tool.  Output is machine-readable (JSON or plain matrix).
//
//   routeopt generate <family> <n> <seed>          print a matrix: first n, then n rows
//   routeopt solve <algorithm> <matrix-file>       solve a matrix file ("-" = stdin)
//   routeopt run <algorithm> <family> <n> <seed>   generate + solve in one step
//
//   algorithm: bruteforce | heldkarp | doubletree | nearest
//   family:    uniform | clustered | grid | nonmetric
#include <chrono>
#include <fstream>
#include <iostream>
#include <sys/resource.h>
#include "tsp.h"
#include "generators.h"
using namespace std;

const vector<string> ALGORITHMS = {"bruteforce", "heldkarp", "doubletree", "nearest"};

TourResult solve(const string& algorithm, const Matrix& d) {
    if (algorithm == "bruteforce") {
        if (d.size() > 12) throw length_error("brute force is limited to n <= 12");
        return bruteForce(d);
    }
    if (algorithm == "heldkarp") return heldKarp(d);
    if (algorithm == "doubletree") return mstDoubleTree(d);
    if (algorithm == "nearest") return nearestNeighbor(d);
    throw invalid_argument("unknown algorithm: " + algorithm);
}

// Peak memory of this whole process (maxrss is bytes on macOS, kilobytes on Linux).
long long peakRssBytes() {
    rusage u;
    getrusage(RUSAGE_SELF, &u);
#ifdef __APPLE__
    return u.ru_maxrss;
#else
    return u.ru_maxrss * 1024LL;
#endif
}

Matrix readMatrix(istream& in) {
    int n;
    if (!(in >> n) || n < 0) throw runtime_error("could not read n");
    Matrix d(n, vector<int>(n));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (!(in >> d[i][j])) throw runtime_error("matrix has fewer than n*n numbers");
    return d;
}

void printResult(const string& algorithm, const Matrix& d) {
    auto start = chrono::steady_clock::now();
    TourResult r = solve(algorithm, d);
    double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - start).count();
    int n = d.size();
    bool valid = isValidTour(r.tour, n) && calculateCost(r.tour, d) == r.cost;

    cout << "{\"algorithm\": \"" << algorithm << "\", \"n\": " << n
         << ", \"cost\": " << r.cost << ", \"valid\": " << (valid ? "true" : "false")
         << ", \"time_ms\": " << ms << ", \"aux_bytes\": " << r.auxBytes
         << ", \"peak_rss_bytes\": " << peakRssBytes() << ", \"tour\": [";
    for (int i = 0; i < n; i++) cout << (i ? ", " : "") << r.tour[i];
    cout << "]}\n";
}

int usage() {
    cerr << "usage:\n"
            "  routeopt generate <family> <n> <seed>\n"
            "  routeopt solve <algorithm> <matrix-file|->\n"
            "  routeopt run <algorithm> <family> <n> <seed>\n"
            "algorithms: bruteforce heldkarp doubletree nearest\n"
            "families:   uniform clustered grid nonmetric\n";
    return 2;
}

int main(int argc, char** argv) {
    vector<string> a(argv + 1, argv + argc);
    try {
        if (a.size() == 4 && a[0] == "generate") {
            Matrix d = generateInstance(a[1], stoi(a[2]), stoul(a[3]));
            cout << d.size() << "\n";
            for (auto& row : d) {
                for (size_t j = 0; j < row.size(); j++) cout << (j ? " " : "") << row[j];
                cout << "\n";
            }
        } else if (a.size() == 3 && a[0] == "solve") {
            Matrix d;
            if (a[2] == "-") d = readMatrix(cin);
            else {
                ifstream f(a[2]);
                if (!f) throw runtime_error("cannot open " + a[2]);
                d = readMatrix(f);
            }
            string err = validateMatrix(d);
            if (err != "") throw invalid_argument("invalid matrix: " + err);
            printResult(a[1], d);
        } else if (a.size() == 5 && a[0] == "run") {
            printResult(a[1], generateInstance(a[2], stoi(a[3]), stoul(a[4])));
        } else {
            return usage();
        }
    } catch (const exception& e) {
        cout << "{\"error\": \"" << e.what() << "\"}\n";
        return 1;
    }
    return 0;
}
