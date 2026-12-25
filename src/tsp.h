// RouteOpt — shared TSP code used by all algorithms, tests and benchmarks.
// A tour is stored WITHOUT repeating the start city: {0, 1, 3, 2} means 0 -> 1 -> 3 -> 2 -> 0.
// Functions are `inline` so this header can be included from several .cpp files.
#pragma once
#include <algorithm>
#include <climits>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Matrix = std::vector<std::vector<int>>;

// What every algorithm returns: the tour it found and that tour's cost.
struct TourResult {
    std::vector<int> tour;
    long long cost;            // 64-bit so long tours cannot overflow
    std::size_t auxBytes = 0;  // peak auxiliary memory the algorithm owned (for H3);
                               // the input matrix is not copied and not counted
};

// ---------------------------------------------------------------------------
// Input validation.  Returns "" if the matrix is a valid symmetric TSP input,
// otherwise a message saying what is wrong.  Time O(n^2).
// Rules: non-empty, square, zero diagonal, nonnegative, symmetric,
// distinct locations (distance > 0 between different locations).
inline std::string validateMatrix(const Matrix& dist) {

    int n = dist.size();
    if (n == 0) return "empty matrix";

    for (int i = 0; i < n; i++) {
        if ((int)dist[i].size() != n) return "row " + std::to_string(i) + " has wrong length (not square)";
    }

    for (int i = 0; i < n; i++) {
        if (dist[i][i] != 0) return "diagonal d(" + std::to_string(i) + "," + std::to_string(i) + ") is not 0";
        for (int j = 0; j < n; j++) {
            if (dist[i][j] < 0) return "negative distance d(" + std::to_string(i) + "," + std::to_string(j) + ")";
            if (dist[i][j] != dist[j][i]) return "not symmetric at d(" + std::to_string(i) + "," + std::to_string(j) + ")";
            if (i != j && dist[i][j] == 0) return "locations " + std::to_string(i) + " and " + std::to_string(j) + " are not distinct (distance 0)";
        }
    }
    return "";
}

// A tour is valid if it has n cities, starts at the depot 0,
// and visits every city exactly once.  Time O(n).
inline bool isValidTour(const std::vector<int>& tour, int n) {
    if (n <= 0 || (int)tour.size() != n || tour[0] != 0) return false;
    std::vector<bool> seen(n, false);
    for (int city : tour) {
        if (city < 0 || city >= n || seen[city]) return false;
        seen[city] = true;
    }
    return true;
}

// Total cost of a closed tour: sum of dist[tour[i]][tour[i+1]], plus the edge
// from the last city back to the first ((i + 1) % n wraps around).
// Time O(n).
inline long long calculateCost(const std::vector<int>& tour,
                               const Matrix& dist) {

    long long totalCost = 0;
    int n = tour.size();

    for (int i = 0; i < n; i++) {

        int from = tour[i];

        int to = tour[(i + 1) % n];

        totalCost += dist[from][to];
    }

    return totalCost;
}

// ---------------------------------------------------------------------------
// Algorithm 1: Brute-force enumeration (exact).
// Fix city 0 as the start and try all (n-1)! orders of the other cities.
// Time O(n!) = (n-1)! permutations x O(n) cost each.  Extra space O(n).
// Expects a valid matrix (see validateMatrix).
inline TourResult bruteForce(const Matrix& dist) {

    if (dist.empty()) {
        throw std::invalid_argument("Empty matrix");
    }

    int n = dist.size();

    std::vector<int> cities;

    // Fix city 0 as the starting city
    for (int i = 1; i < n; i++) {
        cities.push_back(i);
    }

    long long bestCost = LLONG_MAX;
    std::vector<int> bestTour;
    std::size_t peakCurrent = 0;   // memory accounting only (H3)

    // Generate all possible permutations
    do {

        std::vector<int> currentTour;
        currentTour.reserve(n);   // one allocation of exactly n cities

        currentTour.push_back(0);

        for (int city : cities) {
            currentTour.push_back(city);
        }

        peakCurrent = std::max(peakCurrent, currentTour.capacity());

        long long currentCost =
            calculateCost(currentTour, dist);

        if (currentCost < bestCost) {

            bestCost = currentCost;
            bestTour = currentTour;
        }

    } while (std::next_permutation(
                 cities.begin(), cities.end()));

    std::size_t aux = (cities.capacity() + peakCurrent + bestTour.capacity()) * sizeof(int);

    return {bestTour, bestCost, aux};
}

// ---------------------------------------------------------------------------
// Algorithm 2: Held–Karp subset dynamic programming (exact).
// State dp[mask][j] = cheapest path that starts at the depot 0, visits exactly
// the cities in `mask` (bit j-1 stands for city j; the depot is not in the mask),
// and ends at city j.  parent[mask][j] = the city visited just before j.
// Recurrence: dp[mask][j] = min over i in mask\{j} of dp[mask\{j}][i] + dist[i][j].
// Time O(n^2 * 2^n).  Space O(n * 2^n) for the two tables.
// Expects a valid matrix (see validateMatrix); throws on empty or unsupported sizes.
inline TourResult heldKarp(const Matrix& dist) {

    if (dist.empty()) {
        throw std::invalid_argument("Empty matrix");
    }

    if (dist.size() > 23) {
        throw std::length_error("Unsupported size");
    }

    int n = static_cast<int>(dist.size());

    if (n == 1) {
        return {{0}, 0, sizeof(int)};
    }

    std::size_t states = 1ULL << (n - 1);

    std::size_t entries = states * n;

    // Refuse before allocating if the two tables would exceed 1 GiB
    const std::size_t memoryLimit = 1ULL << 30;

    if (entries > memoryLimit / (sizeof(long long) + sizeof(int))) {
        throw std::length_error("Held-Karp memory limit exceeded");
    }

    const long long INF = LLONG_MAX;

    std::vector<long long> dp(entries, INF);
    std::vector<int> parent(entries, -1);

    // Flat table: row = mask, column = last city
    auto index = [n](std::size_t mask, int j) {
        return mask * n + j;
    };

    // Base cases: go straight from the depot to city j
    for (int j = 1; j < n; j++) {

        std::size_t bit = 1ULL << (j - 1);

        dp[index(bit, j)] = dist[0][j];

        parent[index(bit, j)] = 0;
    }

    // Dynamic programming transitions (smaller masks are always finished first)
    for (std::size_t mask = 1; mask < states; mask++) {

        for (int j = 1; j < n; j++) {

            std::size_t bit = 1ULL << (j - 1);

            if (!(mask & bit)) {
                continue;
            }

            std::size_t prevMask = mask ^ bit;

            if (prevMask == 0) {
                continue;
            }

            for (int i = 1; i < n; i++) {

                std::size_t prevBit = 1ULL << (i - 1);

                if (!(prevMask & prevBit)) {
                    continue;
                }

                long long previousCost =
                    dp[index(prevMask, i)];

                if (previousCost == INF) {
                    continue;
                }

                long long candidate =
                    previousCost + dist[i][j];

                if (candidate < dp[index(mask, j)]) {

                    dp[index(mask, j)] = candidate;

                    parent[index(mask, j)] = i;
                }
            }
        }
    }

    // Close the tour: try every last city and add the edge back to the depot
    std::size_t fullMask = states - 1;

    long long bestCost = INF;
    int lastCity = -1;

    for (int j = 1; j < n; j++) {

        long long partialCost =
            dp[index(fullMask, j)];

        if (partialCost == INF) {
            continue;
        }

        long long cost = partialCost + dist[j][0];

        if (cost < bestCost) {
            bestCost = cost;
            lastCity = j;
        }
    }

    if (lastCity == -1) {
        throw std::runtime_error("No valid tour");
    }

    // Tour reconstruction: follow parent links backwards, then reverse
    std::vector<int> tour;

    std::size_t mask = fullMask;
    int current = lastCity;

    while (current != 0) {

        tour.push_back(current);

        int previous = parent[index(mask, current)];

        mask ^= 1ULL << (current - 1);

        current = previous;
    }

    tour.push_back(0);

    std::reverse(tour.begin(), tour.end());

    std::size_t aux = dp.capacity() * sizeof(long long)
                    + parent.capacity() * sizeof(int)
                    + tour.capacity() * sizeof(int);

    return {tour, bestCost, aux};
}

// ---------------------------------------------------------------------------
// Minimum spanning tree with Prim's algorithm (dense version, no heap).
// Grows the tree from the depot 0; each round adds the outside city whose
// cheapest connecting edge (key) is smallest, then updates the keys.
// Time O(n^2).  Space O(n).  The tree weight is a lower bound on OPT
// (deleting one edge of the optimal tour leaves a spanning tree).
struct MST {
    std::vector<int> parent;   // parent[v] = v's neighbour towards the depot; parent[0] = -1
    long long weight;          // total weight of the tree
    std::size_t auxBytes;      // memory accounting only (H3)
};

inline MST primMST(const Matrix& dist) {

    if (dist.empty()) {
        throw std::invalid_argument("Empty matrix");
    }

    int n = dist.size();

    // Start the tree with the depot alone: every other city is linked to it
    // directly, so key[v] = dist[0][v].  (No "infinity" sentinel is needed,
    // so any int distance, even INT_MAX, is handled correctly.)
    std::vector<int> key(n);              // cheapest edge linking v to the tree
    std::vector<int> parent(n, 0);
    std::vector<char> inTree(n, 0);

    inTree[0] = 1;
    parent[0] = -1;
    for (int v = 1; v < n; v++) {
        key[v] = dist[0][v];
    }

    long long weight = 0;

    for (int step = 1; step < n; step++) {

        // pick the closest city that is not in the tree yet
        int u = -1;
        for (int v = 1; v < n; v++) {
            if (!inTree[v] && (u == -1 || key[v] < key[u])) {
                u = v;
            }
        }

        inTree[u] = 1;
        weight += key[u];

        // u may now be the cheapest way to reach the remaining cities
        for (int v = 1; v < n; v++) {
            if (!inTree[v] && dist[u][v] < key[v]) {
                key[v] = dist[u][v];
                parent[v] = u;
            }
        }
    }

    std::size_t aux = key.capacity() * sizeof(int)
                    + parent.capacity() * sizeof(int)
                    + inTree.capacity() * sizeof(char);

    return {std::move(parent), weight, aux};
}

// ---------------------------------------------------------------------------
// Algorithm 3: MST double-tree (2-approximation on metric inputs).
// 1) Build an MST rooted at the depot.  2) Walk the tree in DFS preorder:
// this is the walk around the doubled tree with already-visited cities
// skipped (shortcuts).  Under the triangle inequality a shortcut is never
// longer than the path it replaces, so cost <= 2 * MST <= 2 * OPT.
// Time O(n^2) (Prim) + O(n) (DFS).  Space O(n).
inline TourResult mstDoubleTree(const Matrix& dist) {

    MST tree = primMST(dist);

    int n = dist.size();

    // children lists of the rooted tree
    std::vector<std::vector<int>> children(n);
    for (int v = 1; v < n; v++) {
        children[tree.parent[v]].push_back(v);
    }

    // DFS preorder with an explicit stack (no recursion depth limit)
    std::vector<int> tour;
    tour.reserve(n);

    std::vector<int> stack = {0};

    while (!stack.empty()) {

        int u = stack.back();
        stack.pop_back();

        tour.push_back(u);

        // push children in reverse so the smallest index is visited first
        for (int k = (int)children[u].size() - 1; k >= 0; k--) {
            stack.push_back(children[u][k]);
        }
    }

    // Peak memory = the larger of the two phases: Prim's buffers (freed when
    // primMST returns, except parent) and the DFS phase (parent, children,
    // stack and tour live at the same time).
    std::size_t dfsPhase = tree.parent.capacity() * sizeof(int)
                         + children.capacity() * sizeof(std::vector<int>)
                         + stack.capacity() * sizeof(int) + tour.capacity() * sizeof(int);
    for (const auto& c : children) {
        dfsPhase += c.capacity() * sizeof(int);
    }
    std::size_t aux = std::max(tree.auxBytes, dfsPhase);

    return {tour, calculateCost(tour, dist), aux};
}

// ---------------------------------------------------------------------------
// Algorithm 4: Nearest neighbour (greedy heuristic, no guarantee).
// Start at the depot; repeatedly move to the closest unvisited city
// (ties -> smallest index); finally return to the depot.
// Time O(n^2): n steps, each scans n cities.  Space O(n).
inline TourResult nearestNeighbor(const Matrix& dist) {

    if (dist.empty()) {
        throw std::invalid_argument("Empty matrix");
    }

    int n = dist.size();

    std::vector<char> visited(n, 0);
    std::vector<int> tour;
    tour.reserve(n);

    int current = 0;
    visited[0] = 1;
    tour.push_back(0);

    for (int step = 1; step < n; step++) {

        int next = -1;
        for (int v = 0; v < n; v++) {
            if (!visited[v] && (next == -1 || dist[current][v] < dist[current][next])) {
                next = v;
            }
        }

        visited[next] = 1;
        tour.push_back(next);
        current = next;
    }

    std::size_t aux = visited.capacity() * sizeof(char) + tour.capacity() * sizeof(int);

    return {tour, calculateCost(tour, dist), aux};
}
