// compare.cpp - algorithm comparisons ("Compare / Task 2") for Astro's Algorithmic Quest
// This is a SEPARATE program (it has its own main), so it is not part of the game build.
// Compile and run it on its own, from the tools folder:
//     g++ -O2 -std=c++17 compare.cpp -o compare
//     ./compare
// For every level it compares the possible approaches (correctness and time).
// Levels 1-6 are the original lab comparisons; Level 7 (binary search) and
// Level 8 (topological sort) are new; the Hall of Fame sort comes last.
#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>
#include <string>
#include <queue>
#include <map>
#include <set>
#include <random>
#include <chrono>
#include <algorithm>
#include <functional>
#include <utility>
#include <cstdlib>
using namespace std;

const int INF = 1e9;
mt19937 rng(2026); // fixed seed, so every run uses the same random tests

int randomInt(int low, int high) {
    return uniform_int_distribution<int>(low, high)(rng);
}

// Runs a piece of code 'repeat' times and returns the average time in milliseconds.
// The run number r is passed in, so each run can use a different test input
// (this also stops the compiler from skipping repeated identical work).
template <typename Work>
double timeMs(int repeat, Work work) {
    auto start = chrono::steady_clock::now();
    for (int r = 0; r < repeat; r++) {
        work(r);
    }
    auto finish = chrono::steady_clock::now();
    return chrono::duration<double, milli>(finish - start).count() / repeat;
}

// ===================================================================
// LEVEL 1: cheapest route (negative fuel routes allowed)
// ===================================================================
struct Route {
    int from, to, fuel;
};

// Approach A: Greedy - always take the cheapest route out of the current place
int greedyRoute(int n, vector<Route> &routes) {
    int current = 0, total = 0;
    vector<bool> visited(n, false);
    visited[0] = true;
    while (current != n - 1) {
        int best = -1;
        for (int i = 0; i < (int)routes.size(); i++) {
            if (routes[i].from == current && !visited[routes[i].to]) {
                if (best == -1 || routes[i].fuel < routes[best].fuel) best = i;
            }
        }
        if (best == -1) return INF; // stuck
        total += routes[best].fuel;
        current = routes[best].to;
        visited[current] = true;
    }
    return total;
}

// Approach B: Dijkstra (array version) - each place is finished once
int dijkstraRoute(int n, vector<Route> &routes) {
    vector<int> dist(n, INF);
    vector<bool> done(n, false);
    dist[0] = 0;
    for (int step = 0; step < n; step++) {
        int u = -1;
        for (int v = 0; v < n; v++) {
            if (!done[v] && dist[v] != INF && (u == -1 || dist[v] < dist[u])) u = v;
        }
        if (u == -1) break;
        done[u] = true;
        for (int i = 0; i < (int)routes.size(); i++) {
            if (routes[i].from == u && !done[routes[i].to] && dist[u] + routes[i].fuel < dist[routes[i].to]) {
                dist[routes[i].to] = dist[u] + routes[i].fuel;
            }
        }
    }
    return dist[n - 1];
}

// Approach C: Bellman-Ford (the technique used in the game)
// returns false if a fuel loop (negative cycle) is reachable
bool bellmanFordRoute(int n, vector<Route> &routes, int &answer) {
    vector<int> dist(n, INF);
    dist[0] = 0;
    for (int pass = 1; pass <= n; pass++) { // same as the game: n passes, the last one checks for a loop
        for (int i = 0; i < (int)routes.size(); i++) {
            Route &r = routes[i];
            if (dist[r.from] != INF && dist[r.from] + r.fuel < dist[r.to]) {
                dist[r.to] = dist[r.from] + r.fuel;
                if (pass == n) return false;
            }
        }
    }
    answer = dist[n - 1];
    return true;
}

// Approach D: Floyd-Warshall (all pairs, O(V^3))
bool floydRoute(int n, vector<Route> &routes, int &answer) {
    vector<vector<int>> d(n, vector<int>(n, INF));
    for (int i = 0; i < n; i++) d[i][i] = 0;
    for (auto &r : routes) d[r.from][r.to] = min(d[r.from][r.to], r.fuel);
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++) {
            if (d[i][k] == INF) continue;
            for (int j = 0; j < n; j++) {
                if (d[k][j] != INF && d[i][k] + d[k][j] < d[i][j]) d[i][j] = d[i][k] + d[k][j];
            }
        }
    for (int v = 0; v < n; v++) {
        if (d[0][v] != INF && d[v][v] < 0) return false;
    }
    answer = d[0][n - 1];
    return true;
}

// Random map with negative routes but no fuel loop (w = base + p[to] - p[from])
vector<Route> randomMap(int n, int m) {
    vector<int> p(n);
    for (int i = 0; i < n; i++) p[i] = randomInt(0, 40);
    vector<Route> routes;
    for (int i = 0; i + 1 < n; i++) routes.push_back({i, i + 1, 0}); // keeps Station_Omega reachable
    while ((int)routes.size() < m) {
        int a = randomInt(0, n - 1), b = randomInt(0, n - 1);
        if (a != b) routes.push_back({a, b, 0});
    }
    for (auto &r : routes) r.fuel = max(-100, min(100, randomInt(0, 20) + p[r.to] - p[r.from]));
    // shuffle so the order of routes in the file is random
    for (int i = (int)routes.size() - 1; i > 0; i--) swap(routes[i], routes[randomInt(0, i)]);
    return routes;
}

void compareLevel1() {
    cout << "\n=== LEVEL 1: cheapest route ===\n";
    vector<Route> sample = {{0,1,4},{0,2,2},{1,3,3},{1,4,7},{2,4,1},{2,5,5},{3,2,-6},{3,5,-2},{4,6,3},{5,6,4}};
    int bf = 0, fw = 0;
    bellmanFordRoute(7, sample, bf);
    floydRoute(7, sample, fw);
    cout << "Sample map (correct answer = 5)\n";
    cout << "  Greedy (cheapest next route): " << greedyRoute(7, sample) << "\n";
    cout << "  Dijkstra                    : " << dijkstraRoute(7, sample) << "\n";
    cout << "  Bellman-Ford                : " << bf << "\n";
    cout << "  Floyd-Warshall              : " << fw << "\n";

    // Fuel loop test from the task: add route 2 -> 1 with fuel 2
    vector<Route> loop = sample;
    loop.push_back({2, 1, 2});
    int dummy = 0;
    bool bfOk = bellmanFordRoute(7, loop, dummy);
    bool fwOk = floydRoute(7, loop, dummy);
    cout << "Fuel loop map: Bellman-Ford says " << (bfOk ? "no loop" : "BROKEN MAP")
         << ", Floyd-Warshall says " << (fwOk ? "no loop" : "BROKEN MAP")
         << ", Dijkstra gives " << dijkstraRoute(7, loop) << " (cannot see the loop)\n";

    // 1000 random maps with negative routes
    int greedyOk = 0, dijkstraOk = 0, floydOk = 0, maps = 1000;
    for (int t = 0; t < maps; t++) {
        int n = randomInt(5, 30), m = randomInt(n, 6 * n);
        vector<Route> r = randomMap(n, m);
        int best = 0, f = 0;
        bellmanFordRoute(n, r, best);
        floydRoute(n, r, f);
        if (greedyRoute(n, r) == best) greedyOk++;
        if (dijkstraRoute(n, r) == best) dijkstraOk++;
        if (f == best) floydOk++;
    }
    cout << "1000 random maps with asteroid (negative) routes - correct answers:\n";
    cout << "  Greedy " << greedyOk / 10.0 << "%, Dijkstra " << dijkstraOk / 10.0
         << "%, Floyd-Warshall " << floydOk / 10.0 << "%, Bellman-Ford 100% (reference)\n";

    // Speed at the maximum size: 100 places and 1000 routes (20 different maps)
    vector<vector<Route>> big;
    for (int i = 0; i < 20; i++) big.push_back(randomMap(100, 1000));
    int a = 0;
    double tBF = timeMs(200, [&](int r) { bellmanFordRoute(100, big[r % 20], a); });
    double tFW = timeMs(40, [&](int r) { floydRoute(100, big[r % 20], a); });
    double tDJ = timeMs(200, [&](int r) { dijkstraRoute(100, big[r % 20]); });
    cout << fixed << setprecision(3);
    cout << "Time at maximum size (100 places, 1000 routes), ms per run:\n";
    cout << "  Bellman-Ford " << tBF << ", Floyd-Warshall " << tFW << ", Dijkstra " << tDJ << "\n";
    cout.unsetf(ios::fixed);
    cout.precision(6);
}

// ===================================================================
// LEVEL 2: matching letters (longest common subsequence)
// ===================================================================
// Slow way: try every choice of letters from the door code (2^n choices)
int bruteForceLCS(const string &secret, const string &player) {
    int n = secret.size(), best = 0;
    for (long long mask = 0; mask < (1LL << n); mask++) {
        // is the chosen subsequence also inside the player's code?
        int j = 0, count = 0;
        bool ok = true;
        for (int i = 0; i < n && ok; i++) {
            if (mask >> i & 1) {
                while (j < (int)player.size() && player[j] != secret[i]) j++;
                if (j == (int)player.size()) ok = false;
                else { j++; count++; }
            }
        }
        if (ok && count > best) best = count;
    }
    return best;
}

// Fast way: dynamic programming table (the technique used in the game)
int dpLCS(const string &a, const string &b) {
    int n = a.size(), m = b.size();
    vector<vector<int>> dp(n + 1, vector<int>(m + 1, 0));
    for (int i = 1; i <= n; i++)
        for (int j = 1; j <= m; j++)
            dp[i][j] = (a[i - 1] == b[j - 1]) ? dp[i - 1][j - 1] + 1 : max(dp[i - 1][j], dp[i][j - 1]);
    return dp[n][m];
}

string randomCode(int length) {
    string s;
    for (int i = 0; i < length; i++) s += char('A' + randomInt(0, 25));
    return s;
}

void compareLevel2() {
    cout << "\n=== LEVEL 2: brute force vs dynamic programming ===\n";
    cout << "Sample: ASTRONAUT vs ROCKET -> brute " << bruteForceLCS("ASTRONAUT", "ROCKET")
         << ", DP " << dpLCS("ASTRONAUT", "ROCKET") << "; ASTRONAUT vs MARSNAUT -> brute "
         << bruteForceLCS("ASTRONAUT", "MARSNAUT") << ", DP " << dpLCS("ASTRONAUT", "MARSNAUT") << "\n";
    cout << "length,choices,brute_ms,dp_ms,same_score\n";
    ofstream csv("level2_times.csv");
    csv << "length,brute_ms,dp_ms\n";
    int lengths[5] = {10, 15, 20, 22, 24};
    for (int k = 0; k < 5; k++) {
        int n = lengths[k];
        vector<string> secret, player;
        for (int i = 0; i < 10; i++) {
            secret.push_back(randomCode(n));
            player.push_back(randomCode(n));
        }
        bool same = true;
        int repeatBrute = (n <= 15) ? 100 : (n <= 20 ? 5 : 1);
        double tBrute = timeMs(repeatBrute, [&](int r) {
            if (bruteForceLCS(secret[r % 10], player[r % 10]) != dpLCS(secret[r % 10], player[r % 10])) same = false;
        });
        double tDP = timeMs(10000, [&](int r) { dpLCS(secret[r % 10], player[r % 10]); });
        cout << n << "," << (1LL << n) << "," << fixed << setprecision(4) << tBrute << "," << tDP
             << "," << (same ? "yes" : "NO") << "\n";
        cout.unsetf(ios::fixed);
        cout.precision(6);
        csv << n << "," << tBrute << "," << tDP << "\n";
    }
    vector<string> s100, p100;
    for (int i = 0; i < 10; i++) {
        s100.push_back(randomCode(100));
        p100.push_back(randomCode(100));
    }
    double t100 = timeMs(2000, [&](int r) { dpLCS(s100[r % 10], p100[r % 10]); });
    cout << "DP with the maximum 100-letter codes: " << t100 << " ms (brute force would need 2^100 choices)\n";
}

// ===================================================================
// LEVEL 3: fewest steps in the maze
// ===================================================================
int rowMove[4] = {-1, 1, 0, 0};   // Up, Down, Left, Right (same order as the game)
int colMove[4] = {0, 0, -1, 1};
int dfsRow[4] = {-1, 1, 0, 0};    // direction order used by DFS (can be changed)
int dfsCol[4] = {0, 0, -1, 1};

int bfsSteps(vector<string> &maze, int sr, int sc, int er, int ec) {
    int R = maze.size(), C = maze[0].size();
    vector<vector<int>> dist(R, vector<int>(C, -1));
    queue<pair<int, int>> q;
    q.push({sr, sc});
    dist[sr][sc] = 0;
    while (!q.empty()) {
        int r = q.front().first, c = q.front().second;
        q.pop();
        if (r == er && c == ec) return dist[r][c];
        for (int d = 0; d < 4; d++) {
            int nr = r + rowMove[d], nc = c + colMove[d];
            if (nr >= 0 && nr < R && nc >= 0 && nc < C && maze[nr][nc] != '#' && dist[nr][nc] == -1) {
                dist[nr][nc] = dist[r][c] + 1;
                q.push({nr, nc});
            }
        }
    }
    return -1;
}

// DFS: goes as deep as possible first and returns the length of the FIRST path it finds
bool dfsVisit(vector<string> &maze, vector<vector<bool>> &seen, int r, int c, int er, int ec, int depth, int &found) {
    if (r == er && c == ec) {
        found = depth;
        return true;
    }
    seen[r][c] = true;
    for (int d = 0; d < 4; d++) {
        int nr = r + dfsRow[d], nc = c + dfsCol[d];
        if (nr >= 0 && nr < (int)maze.size() && nc >= 0 && nc < (int)maze[0].size() &&
            maze[nr][nc] != '#' && !seen[nr][nc]) {
            if (dfsVisit(maze, seen, nr, nc, er, ec, depth + 1, found)) return true;
        }
    }
    return false;
}

int dfsSteps(vector<string> &maze, int sr, int sc, int er, int ec) {
    vector<vector<bool>> seen(maze.size(), vector<bool>(maze[0].size(), false));
    int found = -1;
    dfsVisit(maze, seen, sr, sc, er, ec, 0, found);
    return found;
}

vector<string> randomMaze(int R, int C, int wallPercent) {
    vector<string> m(R, string(C, '.'));
    for (int i = 0; i < R; i++)
        for (int j = 0; j < C; j++)
            if (randomInt(1, 100) <= wallPercent) m[i][j] = '#';
    m[0][0] = 'A';
    m[R - 1][C - 1] = 'C';
    return m;
}

void compareLevel3() {
    cout << "\n=== LEVEL 3: DFS vs BFS ===\n";
    vector<string> sample = {"A..#.....", ".#.#.###.", ".#...#...", ".####.#.#", "......#..", "#.###.##.", "...#....C"};
    cout << "Sample maze: BFS = " << bfsSteps(sample, 0, 0, 6, 8) << " steps, DFS (Up,Down,Left,Right) = "
         << dfsSteps(sample, 0, 0, 6, 8) << " steps";
    int r2[4] = {0, 1, 0, -1}, c2[4] = {1, 0, -1, 0}; // DFS order Right, Down, Left, Up
    for (int d = 0; d < 4; d++) { dfsRow[d] = r2[d]; dfsCol[d] = c2[d]; }
    cout << ", DFS (Right,Down,Left,Up) = " << dfsSteps(sample, 0, 0, 6, 8) << " steps (correct = 14)\n";
    int r1[4] = {-1, 1, 0, 0}, c1[4] = {0, 0, -1, 1};
    for (int d = 0; d < 4; d++) { dfsRow[d] = r1[d]; dfsCol[d] = c1[d]; }

    int mazes = 0, dfsShortest = 0;
    long long bfsTotal = 0, dfsTotal = 0;
    while (mazes < 1000) {
        vector<string> m = randomMaze(20, 20, 30);
        int b = bfsSteps(m, 0, 0, 19, 19);
        if (b == -1) continue; // only mazes where the crew can be reached
        int d = dfsSteps(m, 0, 0, 19, 19);
        mazes++;
        bfsTotal += b;
        dfsTotal += d;
        if (d == b) dfsShortest++;
    }
    cout << "1000 random 20x20 mazes (30% walls): DFS found the fewest steps in " << dfsShortest / 10.0
         << "% of mazes; average steps BFS " << bfsTotal / 1000.0 << ", DFS " << dfsTotal / 1000.0 << "\n";

    vector<vector<string>> big;
    long long bSteps = 0, dSteps = 0;
    while (big.size() < 20) {
        vector<string> m = randomMaze(50, 50, 25);
        if (bfsSteps(m, 0, 0, 49, 49) != -1) {
            big.push_back(m);
            bSteps += bfsSteps(m, 0, 0, 49, 49);
            dSteps += dfsSteps(m, 0, 0, 49, 49);
        }
    }
    double tB = timeMs(400, [&](int r) { bfsSteps(big[r % 20], 0, 0, 49, 49); });
    double tD = timeMs(400, [&](int r) { dfsSteps(big[r % 20], 0, 0, 49, 49); });
    cout << "20 mazes of 50x50: BFS average " << bSteps / 20.0 << " steps in " << tB << " ms, DFS average "
         << dSteps / 20.0 << " steps in " << tD << " ms\n";
}

// ===================================================================
// LEVEL 4: cargo (fractional knapsack) - three greedy rules
// ===================================================================
struct Item {
    string name;
    double weight, value;
};

// rule 0 = most valuable first, 1 = lightest first, 2 = best value per kg (ours)
bool comesFirst(const Item &a, const Item &b, int rule) {
    if (rule == 0) return a.value > b.value;
    if (rule == 1) return a.weight < b.weight;
    return a.value * b.weight > b.value * a.weight;
}

double fillCargo(vector<Item> items, double capacity, int rule) {
    // simple stable insertion sort by the chosen rule (lists are small)
    for (int i = 1; i < (int)items.size(); i++) {
        Item key = items[i];
        int j = i - 1;
        while (j >= 0 && comesFirst(key, items[j], rule)) {
            items[j + 1] = items[j];
            j--;
        }
        items[j + 1] = key;
    }
    double left = capacity, total = 0;
    for (auto &it : items) {
        if (left <= 0) break;
        if (it.weight <= left) {
            total += it.value;
            left -= it.weight;
        } else {
            total += it.value * left / it.weight;
            left = 0;
        }
    }
    return total;
}

void compareLevel4() {
    cout << "\n=== LEVEL 4: three ways to fill the cargo bay ===\n";
    vector<Item> sample = {{"Moon_Dust", 5, 60}, {"Liquid_Fuel", 8, 80}, {"Star_Powder", 4, 56}, {"Space_Sand", 6, 30}, {"Ice_Crystal", 3, 27}};
    cout << "Sample (capacity 15): most valuable first = " << fillCargo(sample, 15, 0)
         << ", lightest first = " << fillCargo(sample, 15, 1)
         << ", best value per kg = " << fillCargo(sample, 15, 2) << " coins\n";

    double sum[3] = {0, 0, 0};
    int wins[3] = {0, 0, 0};
    for (int t = 0; t < 1000; t++) {
        vector<Item> items;
        int n = randomInt(3, 15);
        for (int i = 0; i < n; i++) items.push_back({"M", (double)randomInt(1, 20), (double)randomInt(1, 100)});
        double cap = randomInt(10, 60);
        double got[3];
        for (int r = 0; r < 3; r++) {
            got[r] = fillCargo(items, cap, r);
            sum[r] += got[r];
        }
        double best = max(got[0], max(got[1], got[2]));
        for (int r = 0; r < 3; r++)
            if (got[r] >= best - 1e-9) wins[r]++;
    }
    cout << "1000 random cargo lists: average coins / best answer found\n";
    cout << fixed << setprecision(1);
    cout << "  most valuable first " << sum[0] / 1000 << " / " << wins[0] / 10.0 << "%\n";
    cout << "  lightest first      " << sum[1] / 1000 << " / " << wins[1] / 10.0 << "%\n";
    cout << "  best value per kg   " << sum[2] / 1000 << " / " << wins[2] / 10.0 << "%\n";
    cout.unsetf(ios::fixed);
    cout.precision(6);
}

// ===================================================================
// LEVEL 5: message bits - fixed length vs Shannon-Fano vs Huffman
// ===================================================================
int huffmanBits(const string &msg) {
    map<char, int> freq;
    for (char ch : msg) freq[ch]++;
    if (freq.size() == 1) return msg.size();
    priority_queue<int, vector<int>, greater<int>> pq;
    for (auto &f : freq) pq.push(f.second);
    int total = 0;
    while (pq.size() > 1) {
        int a = pq.top(); pq.pop();
        int b = pq.top(); pq.pop();
        total += a + b; // every merge adds one bit to all characters below it
        pq.push(a + b);
    }
    return total;
}

// Shannon-Fano: sort by count, split into two halves with sums as equal as possible
void shannonFano(vector<int> &counts, int lo, int hi, int depth, int &total) {
    if (lo == hi) {
        total += counts[lo] * max(depth, 1);
        return;
    }
    int all = 0;
    for (int i = lo; i <= hi; i++) all += counts[i];
    int run = 0, split = lo, bestDiff = INF;
    for (int i = lo; i < hi; i++) {
        run += counts[i];
        int diff = abs(all - 2 * run);
        if (diff < bestDiff) { bestDiff = diff; split = i; }
    }
    shannonFano(counts, lo, split, depth + 1, total);
    shannonFano(counts, split + 1, hi, depth + 1, total);
}

int shannonFanoBits(const string &msg) {
    map<char, int> freq;
    for (char ch : msg) freq[ch]++;
    vector<int> counts;
    for (auto &f : freq) counts.push_back(f.second);
    // insertion sort, biggest count first
    for (int i = 1; i < (int)counts.size(); i++) {
        int key = counts[i], j = i - 1;
        while (j >= 0 && counts[j] < key) { counts[j + 1] = counts[j]; j--; }
        counts[j + 1] = key;
    }
    int total = 0;
    shannonFano(counts, 0, counts.size() - 1, 0, total);
    return total;
}

int fixedBits(const string &msg) {
    set<char> unique(msg.begin(), msg.end());
    int bits = 1;
    while ((1 << bits) < (int)unique.size()) bits++;
    return bits * msg.size();
}

void compareLevel5() {
    cout << "\n=== LEVEL 5: bits needed for a message ===\n";
    cout << "message,chars,different,ascii8,fixed,shannon_fano,huffman\n";
    string messages[3] = {"CREW IS SAFE COMING HOME", "MISSION CONTROL THIS IS ASTRO ALL CREW ARE SAFE", "SOS SOS SOS SOS"};
    for (int k = 0; k < 3; k++) {
        string &m = messages[k];
        set<char> unique(m.begin(), m.end());
        cout << "\"" << m << "\"," << m.size() << "," << unique.size() << "," << 8 * m.size() << ","
             << fixedBits(m) << "," << shannonFanoBits(m) << "," << huffmanBits(m) << "\n";
    }
    int sfWorse = 0;
    for (int t = 0; t < 1000; t++) {
        string m;
        int len = randomInt(20, 300), letters = randomInt(2, 26);
        for (int i = 0; i < len; i++) m += char('A' + min(randomInt(0, letters - 1), randomInt(0, letters - 1)));
        if (shannonFanoBits(m) > huffmanBits(m)) sfWorse++;
        if (huffmanBits(m) > fixedBits(m)) cout << "Huffman longer than fixed?!\n";
    }
    cout << "1000 random messages: Huffman was never longer than fixed length; Shannon-Fano used more bits than Huffman in "
         << sfWorse / 10.0 << "% of them\n";
}

// ===================================================================
// LEVEL 6: cheapest network - Kruskal vs Prim
// ===================================================================
struct Link {
    int u, v, cost;
};
vector<Link> tempLinks;

void mergeLinks(vector<Link> &a, int lo, int mid, int hi) {
    int i = lo, j = mid + 1, k = 0;
    tempLinks.resize(hi - lo + 1);
    while (i <= mid && j <= hi) tempLinks[k++] = (a[i].cost <= a[j].cost) ? a[i++] : a[j++];
    while (i <= mid) tempLinks[k++] = a[i++];
    while (j <= hi) tempLinks[k++] = a[j++];
    for (int t = 0; t < k; t++) a[lo + t] = tempLinks[t];
}

void mergeSortLinks(vector<Link> &a, int lo, int hi) {
    if (lo >= hi) return;
    int mid = lo + (hi - lo) / 2;
    mergeSortLinks(a, lo, mid);
    mergeSortLinks(a, mid + 1, hi);
    mergeLinks(a, lo, mid, hi);
}

int findSet(vector<int> &parent, int x) {
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

long long kruskal(int n, vector<Link> links) {
    mergeSortLinks(links, 0, (int)links.size() - 1);
    vector<int> parent(n), rnk(n, 0);
    for (int i = 0; i < n; i++) parent[i] = i;
    long long total = 0;
    int used = 0;
    for (auto &l : links) {
        int a = findSet(parent, l.u), b = findSet(parent, l.v);
        if (a == b) continue;
        if (rnk[a] < rnk[b]) swap(a, b);
        parent[b] = a;
        if (rnk[a] == rnk[b]) rnk[a]++;
        total += l.cost;
        if (++used == n - 1) break;
    }
    return total;
}

long long prim(int n, vector<Link> &links) {
    vector<vector<pair<int, int>>> adj(n);
    for (auto &l : links) {
        adj[l.u].push_back({l.v, l.cost});
        adj[l.v].push_back({l.u, l.cost});
    }
    vector<int> key(n, INF);
    vector<bool> inTree(n, false);
    key[0] = 0;
    long long total = 0;
    for (int step = 0; step < n; step++) {
        int u = -1;
        for (int v = 0; v < n; v++)
            if (!inTree[v] && (u == -1 || key[v] < key[u])) u = v;
        inTree[u] = true;
        total += key[u];
        for (auto &e : adj[u])
            if (!inTree[e.first] && e.second < key[e.first]) key[e.first] = e.second;
    }
    return total;
}

vector<Link> randomNetwork(int n, int m) {
    vector<Link> links;
    for (int i = 1; i < n; i++) links.push_back({i, randomInt(0, i - 1), randomInt(1, 1000)}); // connected
    while ((int)links.size() < m) {
        int a = randomInt(0, n - 1), b = randomInt(0, n - 1);
        if (a != b) links.push_back({a, b, randomInt(1, 1000)});
    }
    return links;
}

void compareLevel6() {
    cout << "\n=== LEVEL 6: Kruskal vs Prim ===\n";
    vector<Link> sample = {{0,1,7},{0,2,9},{0,5,14},{1,2,10},{1,3,15},{2,3,11},{2,5,2},{3,4,6},{4,5,8},{1,5,12}};
    cout << "Sample network: Kruskal = " << kruskal(6, sample) << ", Prim = " << prim(6, sample) << " (correct = 32)\n";
    cout << "stations,links,kruskal_ms,prim_ms,same_cost\n";
    ofstream csv("level6_times.csv");
    csv << "stations,links,kruskal_ms,prim_ms\n";
    int sizes[4][2] = {{100, 1000}, {1000, 10000}, {2000, 100000}, {5000, 50000}};
    for (int k = 0; k < 4; k++) {
        int n = sizes[k][0], m = sizes[k][1];
        vector<Link> net = randomNetwork(n, m);
        long long a = 0, b = 0;
        int repeat = (m <= 1000) ? 500 : 20;
        double tK = timeMs(repeat, [&](int) { a = kruskal(n, net); });
        double tP = timeMs(repeat, [&](int) { b = prim(n, net); });
        cout << n << "," << m << "," << fixed << setprecision(3) << tK << "," << tP << "," << (a == b ? "yes" : "NO") << "\n";
        cout.unsetf(ios::fixed);
        cout.precision(6);
        csv << n << "," << m << "," << tK << "," << tP << "\n";
    }
}

// ===================================================================
// LEVEL 7 (NEW): finding the firewall port - binary vs linear search
// ===================================================================
// Binary search: guess the middle of what is still possible (the game's technique)
int binaryGuesses(int low, int high, int secret) {
    int guesses = 0;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        guesses++;
        if (mid == secret) return guesses;
        if (mid < secret) low = mid + 1;
        else high = mid - 1;
    }
    return guesses;
}

// A "careless hacker": always guesses one third of the way into the range
int thirdGuesses(int low, int high, int secret) {
    int guesses = 0;
    while (low <= high) {
        int guess = low + (high - low) / 3;
        guesses++;
        if (guess == secret) return guesses;
        if (guess < secret) low = guess + 1;
        else high = guess - 1;
    }
    return guesses;
}

// Linear search: 1, 2, 3, ... until the port is found
int linearGuesses(int low, int high, int secret) {
    (void)high;
    return secret - low + 1;
}

// Searching a sorted list of numbers (used for the time test)
int binarySearchList(const vector<int> &list, int target) {
    int low = 0, high = (int)list.size() - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (list[mid] == target) return mid;
        if (list[mid] < target) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

int linearSearchList(const vector<int> &list, int target) {
    for (int i = 0; i < (int)list.size(); i++)
        if (list[i] == target) return i;
    return -1;
}

void compareLevel7() {
    cout << "\n=== LEVEL 7 (new): binary search vs linear search ===\n";
    cout << "range,binary_avg,binary_max,game_limit,one_third_avg,one_third_max,linear_avg,linear_max\n";
    ofstream csv("level7_guesses.csv");
    csv << "range,binary_avg,binary_max,one_third_avg,one_third_max,linear_avg,linear_max\n";
    int ranges[3] = {100, 1000, 1000000};
    for (int k = 0; k < 3; k++) {
        int n = ranges[k];
        long long sumB = 0, sumT = 0, sumL = 0;
        int maxB = 0, maxT = 0, maxL = 0;
        for (int t = 0; t < 10000; t++) {
            int secret = randomInt(1, n);
            int b = binaryGuesses(1, n, secret), th = thirdGuesses(1, n, secret), l = linearGuesses(1, n, secret);
            sumB += b; sumT += th; sumL += l;
            maxB = max(maxB, b); maxT = max(maxT, th); maxL = max(maxL, l);
        }
        int perfect = 0;
        for (long long size = n; size > 0; size /= 2) perfect++;   // floor(log2 n) + 1, as in the game
        cout << n << "," << sumB / 10000.0 << "," << maxB << "," << perfect << "+2," << sumT / 10000.0 << ","
             << maxT << "," << sumL / 10000.0 << "," << maxL << "\n";
        csv << n << "," << sumB / 10000.0 << "," << maxB << "," << sumT / 10000.0 << "," << maxT << ","
            << sumL / 10000.0 << "," << maxL << "\n";
    }

    // Time on a sorted list of 1,000,000 numbers
    vector<int> list(1000000);
    for (int i = 0; i < 1000000; i++) list[i] = 2 * i + 1;          // sorted, odd numbers
    vector<int> targets(1000);
    for (int i = 0; i < 1000; i++) targets[i] = 2 * randomInt(0, 999999) + 1;
    int found = 0;
    double tB = timeMs(100000, [&](int r) { found += binarySearchList(list, targets[r % 1000]) >= 0; });
    double tL = timeMs(200, [&](int r) { found += linearSearchList(list, targets[r % 1000]) >= 0; });
    cout << fixed << setprecision(5);
    cout << "Search in a sorted list of 1,000,000 numbers, ms per search: binary " << tB << ", linear " << tL
         << " (binary is about " << (int)(tL / tB) << "x faster)\n";
    cout.unsetf(ios::fixed);
    cout.precision(6);
    if (found == 0) cout << "";   // keeps the compiler from skipping the searches
}

// ===================================================================
// LEVEL 8 (NEW): launch order - Kahn vs DFS vs brute force
// ===================================================================
typedef vector<pair<int, int> > RuleList;   // (a, b) = a must come BEFORE b

// Kahn's algorithm (the technique used in the game). Shorter result = loop found.
vector<int> kahnSort(int n, const RuleList &rules) {
    vector<int> waitingFor(n, 0);
    vector<vector<int> > unlocks(n);
    for (auto &r : rules) { unlocks[r.first].push_back(r.second); waitingFor[r.second]++; }
    queue<int> ready;
    for (int i = 0; i < n; i++) if (waitingFor[i] == 0) ready.push(i);
    vector<int> order;
    while (!ready.empty()) {
        int t = ready.front(); ready.pop();
        order.push_back(t);
        for (int next : unlocks[t]) if (--waitingFor[next] == 0) ready.push(next);
    }
    return order;
}

// DFS topological sort: finish order reversed. A grey node seen again = loop.
bool dfsVisitTopo(int u, vector<vector<int> > &adj, vector<int> &state, vector<int> &order) {
    state[u] = 1;                                   // grey: on the current path
    for (int v : adj[u]) {
        if (state[v] == 1) return false;            // back edge = loop
        if (state[v] == 0 && !dfsVisitTopo(v, adj, state, order)) return false;
    }
    state[u] = 2;                                   // black: finished
    order.push_back(u);
    return true;
}

bool dfsSort(int n, const RuleList &rules, vector<int> &order) {
    vector<vector<int> > adj(n);
    for (auto &r : rules) adj[r.first].push_back(r.second);
    vector<int> state(n, 0);
    order.clear();
    for (int i = 0; i < n; i++)
        if (state[i] == 0 && !dfsVisitTopo(i, adj, state, order)) return false;
    reverse(order.begin(), order.end());
    return true;
}

bool validOrder(int n, const RuleList &rules, const vector<int> &order) {
    if ((int)order.size() != n) return false;
    vector<int> position(n, -1);
    for (int i = 0; i < n; i++) position[order[i]] = i;
    for (auto &r : rules) if (position[r.first] > position[r.second]) return false;
    return true;
}

// Brute force: try every order (n!) and count the valid ones
long long countValidOrders(int n, const RuleList &rules, long long &tried) {
    vector<int> order(n);
    for (int i = 0; i < n; i++) order[i] = i;
    long long valid = 0;
    tried = 0;
    do {
        tried++;
        if (validOrder(n, rules, order)) valid++;
    } while (next_permutation(order.begin(), order.end()));
    return valid;
}

// Random plan without loops: a rule always goes from a smaller to a larger hidden rank
RuleList randomPlan(int n, int m) {
    vector<int> rankOf(n);
    for (int i = 0; i < n; i++) rankOf[i] = i;
    for (int i = n - 1; i > 0; i--) swap(rankOf[i], rankOf[randomInt(0, i)]);
    RuleList rules;
    while ((int)rules.size() < m) {
        int a = randomInt(0, n - 1), b = randomInt(0, n - 1);
        if (rankOf[a] < rankOf[b]) rules.push_back(make_pair(a, b));
    }
    return rules;
}

void compareLevel8() {
    cout << "\n=== LEVEL 8 (new): Kahn vs DFS vs brute force ===\n";
    // The game's default launch plan (7 tasks, 9 rules)
    // 0 Engines 1 Navigation 2 Liftoff 3 Power_Core 4 Shields 5 Fuel_Pumps 6 Life_Support
    RuleList launch = {{3, 6}, {3, 5}, {3, 1}, {3, 4}, {5, 0}, {1, 0}, {0, 2}, {4, 2}, {6, 2}};
    vector<int> dfsOrder;
    bool dfsOk = dfsSort(7, launch, dfsOrder);
    long long tried = 0;
    long long valid = countValidOrders(7, launch, tried);
    cout << "Launch plan (7 tasks): Kahn valid = " << (validOrder(7, launch, kahnSort(7, launch)) ? "yes" : "NO")
         << ", DFS valid = " << (dfsOk && validOrder(7, launch, dfsOrder) ? "yes" : "NO")
         << ", brute force: " << valid << " of " << tried << " orders are valid ("
         << fixed << setprecision(1) << 100.0 * valid / tried << "% - random typing rarely works)\n";
    cout.unsetf(ios::fixed);
    cout.precision(6);

    // The loop plan from test_new_levels.txt
    RuleList loopPlan = {{0, 1}, {1, 2}, {2, 0}, {2, 3}};
    long long loopTried = 0;
    long long loopValid = countValidOrders(4, loopPlan, loopTried);
    cout << "Loop plan (4 tasks): Kahn ordered " << kahnSort(4, loopPlan).size() << " of 4 tasks (= loop), DFS "
         << (dfsSort(4, loopPlan, dfsOrder) ? "missed it" : "found a back edge (= loop)")
         << ", brute force found " << loopValid << " valid orders in " << loopTried << " tries\n";

    // 1000 random plans
    int kahnGood = 0, dfsGood = 0;
    for (int t = 0; t < 1000; t++) {
        int n = randomInt(3, 50), m = randomInt(0, 3 * n);
        RuleList r = randomPlan(n, m);
        if (validOrder(n, r, kahnSort(n, r))) kahnGood++;
        if (dfsSort(n, r, dfsOrder) && validOrder(n, r, dfsOrder)) dfsGood++;
    }
    cout << "1000 random plans: Kahn valid " << kahnGood / 10.0 << "%, DFS valid " << dfsGood / 10.0 << "%\n";

    // Brute force grows like n!
    cout << "tasks,orders_to_try,brute_force_ms,kahn_ms\n";
    ofstream csv("level8_times.csv");
    csv << "tasks,orders,brute_ms,kahn_ms\n";
    int sizes[3] = {6, 8, 10};
    for (int k = 0; k < 3; k++) {
        int n = sizes[k];
        RuleList r = randomPlan(n, 2 * n);
        long long orders = 0;
        double tBrute = timeMs(1, [&](int) { countValidOrders(n, r, orders); });
        double tKahn = timeMs(10000, [&](int) { kahnSort(n, r); });
        cout << n << "," << orders << "," << fixed << setprecision(4) << tBrute << "," << tKahn << "\n";
        cout.unsetf(ios::fixed);
        cout.precision(6);
        csv << n << "," << orders << "," << tBrute << "," << tKahn << "\n";
    }

    // Big plans: 1000 tasks and 10,000 rules
    vector<RuleList> big;
    for (int i = 0; i < 20; i++) big.push_back(randomPlan(1000, 10000));
    double tK = timeMs(200, [&](int r) { kahnSort(1000, big[r % 20]); });
    double tD = timeMs(200, [&](int r) { dfsSort(1000, big[r % 20], dfsOrder); });
    cout << fixed << setprecision(3);
    cout << "1000 tasks, 10,000 rules, ms per run: Kahn " << tK << ", DFS " << tD << " (both O(V + E))\n";
    cout.unsetf(ios::fixed);
    cout.precision(6);
}

// ===================================================================
// FINAL STAGE: Hall of Fame sort (high to low, first-joined first on ties)
// ===================================================================
struct Player {
    int score, joined;
};
vector<Player> tempPlayers;

void mergePlayers(vector<Player> &a, int lo, int mid, int hi) {
    int i = lo, j = mid + 1, k = 0;
    tempPlayers.resize(hi - lo + 1);
    while (i <= mid && j <= hi) tempPlayers[k++] = (a[i].score >= a[j].score) ? a[i++] : a[j++];
    while (i <= mid) tempPlayers[k++] = a[i++];
    while (j <= hi) tempPlayers[k++] = a[j++];
    for (int t = 0; t < k; t++) a[lo + t] = tempPlayers[t];
}

void mergeSortPlayers(vector<Player> &a, int lo, int hi) {
    if (lo >= hi) return;
    int mid = lo + (hi - lo) / 2;
    mergeSortPlayers(a, lo, mid);
    mergeSortPlayers(a, mid + 1, hi);
    mergePlayers(a, lo, mid, hi);
}

void insertionSortPlayers(vector<Player> &a) {
    for (int i = 1; i < (int)a.size(); i++) {
        Player key = a[i];
        int j = i - 1;
        while (j >= 0 && a[j].score < key.score) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
}

// Quick sort with the last element as pivot (Lomuto partition)
void quickSortPlayers(vector<Player> &a, int lo, int hi) {
    while (lo < hi) {
        int pivot = a[hi].score, i = lo - 1;
        for (int j = lo; j < hi; j++)
            if (a[j].score > pivot) swap(a[++i], a[j]);
        swap(a[i + 1], a[hi]);
        int p = i + 1;
        // recurse on the smaller side so very deep recursion cannot crash the test
        if (p - lo < hi - p) { quickSortPlayers(a, lo, p - 1); lo = p + 1; }
        else { quickSortPlayers(a, p + 1, hi); hi = p - 1; }
    }
}

int tieOrderMistakes(vector<Player> &a) {
    int bad = 0;
    for (int i = 1; i < (int)a.size(); i++)
        if (a[i].score == a[i - 1].score && a[i].joined < a[i - 1].joined) bad++;
    return bad;
}

void compareHallOfFame() {
    cout << "\n=== HALL OF FAME: merge sort vs insertion sort vs quick sort ===\n";
    cout << "players,input,merge_ms,insertion_ms,quick_ms\n";
    ofstream csv("hall_times.csv");
    csv << "players,input,merge_ms,insertion_ms,quick_ms\n";
    int counts[2] = {1000, 10000};
    string kindNames[3] = {"random", "already_sorted", "reverse_sorted"};
    for (int c = 0; c < 2; c++) {
        for (int kind = 0; kind < 3; kind++) {
            int n = counts[c];
            vector<Player> base(n);
            for (int i = 0; i < n; i++) base[i] = {randomInt(0, 999999), i};
            if (kind >= 1) mergeSortPlayers(base, 0, n - 1);           // high to low (already sorted)
            if (kind == 2) {                                           // low to high (reverse order)
                for (int i = 0, j = n - 1; i < j; i++, j--) swap(base[i], base[j]);
            }
            int repeat = (n == 1000) ? 50 : 5;
            vector<Player> work;
            double tM = timeMs(repeat, [&](int) { work = base; mergeSortPlayers(work, 0, n - 1); });
            double tI = timeMs(repeat, [&](int) { work = base; insertionSortPlayers(work); });
            double tQ = timeMs(repeat, [&](int) { work = base; quickSortPlayers(work, 0, n - 1); });
            cout << n << "," << kindNames[kind] << "," << fixed << setprecision(3) << tM << "," << tI << "," << tQ << "\n";
            cout.unsetf(ios::fixed);
            cout.precision(6);
            csv << n << "," << kindNames[kind] << "," << tM << "," << tI << "," << tQ << "\n";
        }
    }

    // Tie rule check: 10,000 players with scores 0..999 (many equal scores)
    vector<Player> ties(10000);
    for (int i = 0; i < 10000; i++) ties[i] = {randomInt(0, 999), i};
    vector<Player> m = ties, ins = ties, q = ties;
    mergeSortPlayers(m, 0, 9999);
    insertionSortPlayers(ins);
    quickSortPlayers(q, 0, 9999);
    cout << "Tie rule (first-joined stays first), 10,000 players with many equal scores - wrong pairs:\n";
    cout << "  merge sort " << tieOrderMistakes(m) << ", insertion sort " << tieOrderMistakes(ins)
         << ", quick sort " << tieOrderMistakes(q) << "\n";
}

int main() {
    cout << "ASTRO'S ALGORITHMIC QUEST - algorithm comparisons (times depend on the computer)\n";
    compareLevel1();
    compareLevel2();
    compareLevel3();
    compareLevel4();
    compareLevel5();
    compareLevel6();
    compareLevel7();
    compareLevel8();
    compareHallOfFame();
    return 0;
}
