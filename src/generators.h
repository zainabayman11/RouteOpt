// RouteOpt — instance generators (four data families) and the metric check.
// Every instance is fully determined by (family, n, seed).  Random numbers come
// straight from std::mt19937, whose output is fixed by the C++ standard, so the
// same seed gives the same matrix on every compiler and OS.
#pragma once
#include <cmath>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include "tsp.h"

// Small random helper built only on raw mt19937 output (portable).
struct Rng {
    std::mt19937 gen;
    Rng(unsigned seed, int n, int family) {
        std::seed_seq seq{seed, (unsigned)n, (unsigned)family};
        gen.seed(seq);
    }
    double uniform() { return gen() / 4294967296.0; }        // in [0, 1)
    int below(int k) { return (int)(uniform() * k); }        // in [0, k)
    double normal() {                                        // Box-Muller
        double u1 = 1.0 - uniform(), u2 = uniform();
        return std::sqrt(-2.0 * std::log(u1)) * std::cos(6.283185307179586 * u2);
    }
};

// Distance = Euclidean distance rounded UP.  ceil keeps the triangle
// inequality: ceil(a) <= ceil(b + c) <= ceil(b) + ceil(c) whenever a <= b + c.
inline Matrix euclideanMatrix(const std::vector<double>& x, const std::vector<double>& y) {
    int n = x.size();
    Matrix d(n, std::vector<int>(n, 0));
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            d[i][j] = d[j][i] = (int)std::ceil(std::hypot(x[i] - x[j], y[i] - y[j]));
    return d;
}

// True if d(i,k) <= d(i,j) + d(j,k) for all i, j, k.  Time O(n^3).
inline bool isMetric(const Matrix& d) {
    int n = d.size();
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            for (int k = 0; k < n; k++)
                if ((long long)d[i][k] > (long long)d[i][j] + d[j][k]) return false;
    return true;
}

// Family 1 — Uniform: n random points in a 1000 x 1000 square.
inline Matrix uniformInstance(int n, Rng& r) {
    std::vector<double> x(n), y(n);
    for (int i = 0; i < n; i++) { x[i] = r.uniform() * 1000; y[i] = r.uniform() * 1000; }
    return euclideanMatrix(x, y);
}

// Family 2 — Clustered: k cluster centres in the square, points spread around
// them with a normal distribution (sigma = 30).  k = 2..5 depending on n.
inline Matrix clusteredInstance(int n, Rng& r) {
    int k = std::min(5, std::max(2, n / 3));
    std::vector<double> cx(k), cy(k);
    for (int c = 0; c < k; c++) { cx[c] = 100 + r.uniform() * 800; cy[c] = 100 + r.uniform() * 800; }
    std::vector<double> x(n), y(n);
    for (int i = 0; i < n; i++) {
        int c = i % k;
        x[i] = cx[c] + 30 * r.normal();
        y[i] = cy[c] + 30 * r.normal();
    }
    return euclideanMatrix(x, y);
}

// Family 3 — Grid: n distinct cells of a side x side grid (spacing 100),
// chosen at random, each point moved by a small jitter (+-5).  Many near-equal
// distances, which is hard for greedy choices.
inline Matrix gridInstance(int n, Rng& r) {
    int side = (int)std::ceil(std::sqrt((double)n));
    std::vector<int> cells(side * side);
    for (int c = 0; c < side * side; c++) cells[c] = c;
    for (int c = side * side - 1; c > 0; c--) std::swap(cells[c], cells[r.below(c + 1)]);  // shuffle
    std::vector<double> x(n), y(n);
    for (int i = 0; i < n; i++) {
        x[i] = (cells[i] % side) * 100 + (r.uniform() * 10 - 5);
        y[i] = (cells[i] / side) * 100 + (r.uniform() * 10 - 5);
    }
    return euclideanMatrix(x, y);
}

// Family 4 — Non-metric (engineered): start from a Uniform instance and
// multiply about 20% of the edges (at least one) by 3.  The result is kept
// only if it really breaks the triangle inequality; otherwise draw again.
// Needs n >= 3 (with 2 cities there is no triangle to break).
inline Matrix nonMetricInstance(int n, Rng& r) {
    if (n < 3) throw std::invalid_argument("non-metric instances need n >= 3");
    for (int attempt = 0; attempt < 1000; attempt++) {
        Matrix d = uniformInstance(n, r);
        int inflated = 0;
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                if (r.uniform() < 0.2) { d[i][j] = d[j][i] = 3 * d[i][j]; inflated++; }
        if (inflated == 0) { int i = r.below(n - 1), j = n - 1; d[i][j] = d[j][i] = 3 * d[i][j]; }
        if (!isMetric(d)) return d;
    }
    throw std::runtime_error("could not build a non-metric instance");
}

const std::vector<std::string> FAMILIES = {"uniform", "clustered", "grid", "nonmetric"};

// One entry point: instance = f(family, n, seed).  The result is validated.
inline Matrix generateInstance(const std::string& family, int n, unsigned seed) {
    if (n < 1) throw std::invalid_argument("n must be >= 1");
    int f = -1;
    for (int i = 0; i < (int)FAMILIES.size(); i++) if (FAMILIES[i] == family) f = i;
    if (f == -1) throw std::invalid_argument("unknown family: " + family);
    Rng r(seed, n, f);
    Matrix d = (f == 0) ? uniformInstance(n, r)
             : (f == 1) ? clusteredInstance(n, r)
             : (f == 2) ? gridInstance(n, r)
             :            nonMetricInstance(n, r);
    std::string err = validateMatrix(d);
    if (err != "") throw std::runtime_error("generated matrix invalid: " + err);
    return d;
}
