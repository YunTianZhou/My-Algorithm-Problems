#include <bits/stdc++.h>
using namespace std;

struct Case {
    int n;
    vector<int> a, b, r;
    vector<long long> p;
};

enum Shape { Path, Star, Broom, Binary, Random };

Case tree(int n, Shape shape, vector<int> r, vector<long long> p, mt19937& rng) {
    vector<int> label(n);
    iota(label.begin(), label.end(), 1);
    shuffle(label.begin(), label.end(), rng);
    vector<pair<int, int>> edges;
    for (int v = 1; v < n; ++v) {
        int u = v - 1;
        if (shape == Star) u = 0;
        if (shape == Broom) u = min(u, n / 2);
        if (shape == Binary) u = (v - 1) / 2;
        if (shape == Random) u = uniform_int_distribution<int>(0, v - 1)(rng);
        edges.push_back(minmax(label[u], label[v]));
    }
    shuffle(edges.begin(), edges.end(), rng);
    Case c{n, {}, {}, move(r), move(p)};
    for (auto [a, b] : edges) {
        c.a.push_back(a);
        c.b.push_back(b);
    }
    return c;
}

// Independently enumerate the covered subsets, using BFS for each station.
long long exhaustive(const Case& c) {
    vector<vector<int>> adj(c.n);
    for (int i = 0; i < c.n - 1; ++i) {
        int a = c.a[i] - 1, b = c.b[i] - 1;
        adj[a].push_back(b);
        adj[b].push_back(a);
    }
    int full = (1 << c.n) - 1;
    vector<long long> dp(full + 1, LLONG_MAX);
    dp[0] = 0;
    for (int center = 0; center < c.n; ++center) {
        vector<int> dist(c.n, -1), queue{center};
        dist[center] = 0;
        for (size_t j = 0; j < queue.size(); ++j) {
            for (int v : adj[queue[j]]) {
                if (dist[v] >= 0) continue;
                dist[v] = 1 + dist[queue[j]];
                queue.push_back(v);
            }
        }
        for (size_t i = 0; i < c.r.size(); ++i) {
            int ball = 0;
            for (int v = 0; v < c.n; ++v)
                if (dist[v] < c.r[i]) ball |= 1 << v;
            for (int mask = full; mask >= 0; --mask)
                if (dp[mask] != LLONG_MAX)
                    dp[mask | ball] = min(dp[mask | ball], dp[mask] + c.p[i]);
        }
    }
    return dp.back();
}

bool check(judge::Runner& runner, const string& name, const Case& c, long long known = -1) {
    int m = int(c.r.size());
    if (m < 1 || m > 100 || int(c.p.size()) != m)
        throw logic_error("Invalid station type count on " + name);
    for (int i = 0; i < m; ++i) {
        if (c.r[i] < 1 || c.r[i] > c.n || c.p[i] < 1 || c.p[i] > 1000000000LL ||
            (i > 0 && (c.r[i] <= c.r[i - 1] || c.p[i] <= c.p[i - 1])))
            throw logic_error("Invalid station radius or price on " + name);
    }
    if (c.n <= 12) {
        long long exact = exhaustive(c);
        if (known >= 0 && exact != known) throw logic_error("Incorrect fixed answer on " + name);
        known = exact;
    }
    if (known < 0) throw logic_error("Missing independent expected answer on " + name);
    if (reference::Oracle().solve(c.n, m, c.a, c.b, c.r, c.p) != known)
        throw logic_error("P8 reference answer disagrees on " + name);
    return runner.test(name, make_tuple(c.n, m, c.a, c.b, c.r, c.p), known);
}

// A radius-100001 station covers at most 200001 spine cities. Cost 5
// buys at most two of them and one singleton, leaving a gap. Three suffice.
Case spine_with_leaf() {
    Case c{500000, {}, {}, {1, 100001}, {1, 2}};
    for (int v = 1; v < c.n - 1; ++v) {
        c.a.push_back(v);
        c.b.push_back(v + 1);
    }
    c.a.push_back(250000);
    c.b.push_back(c.n);
    return c;
}

// Every station costs at least the number of spine cities it can cover.
// Two blocks of length 160001 and one of length 100001 attain equality.
// The extra trees attach near block centers, within their covering radius.
Case mixed_large_radii(mt19937& rng) {
    constexpr int spine = 420003;
    Case c{500000, {}, {}, {}, {}};
    for (int i = 1; i <= 100; ++i) {
        int reach = 1000 * i;
        c.r.push_back(reach + 1);
        c.p.push_back(2 * reach + 1 + (i != 50 && i != 80));
    }
    for (int v = 1; v < spine; ++v) {
        c.a.push_back(v);
        c.b.push_back(v + 1);
    }
    const int centers[] = {80001, 240002, 370003};
    for (int first = spine + 1; first <= c.n; first += 8) {
        int anchor = centers[rng() % 3] + uniform_int_distribution<int>(-40000, 40000)(rng);
        for (int v = first; v < first + 8 && v <= c.n; ++v) {
            int parent = v == first ? anchor : uniform_int_distribution<int>(first, v - 1)(rng);
            c.a.push_back(parent);
            c.b.push_back(v);
        }
    }
    return c;
}

// The three long tips are pairwise 240000 edges apart. Even the largest
// station reaches at most one. Placing the cheapest type at depth 60000
// on each arm covers the hub, its tip, and its entire side branch.
Case forked_arms() {
    Case c{500000, {}, {}, {}, {}};
    for (int i = 0; i < 100; ++i) {
        c.r.push_back(60001 + 500 * i);
        c.p.push_back(1000 + i);
    }
    int nextCity = 2;
    auto extend = [&](int start, int length) {
        int v = start;
        for (int j = 0; j < length; ++j) {
            c.a.push_back(v);
            c.b.push_back(nextCity);
            v = nextCity++;
        }
        return v;
    };
    for (int arm = 0; arm < 3; ++arm) {
        int fork = extend(1, 60000);
        extend(fork, 60000);
        extend(fork, 46666 + (arm == 0));
    }
    return c;
}

void run_tests(judge::Runner& runner, const judge::Options& options) {
    runner.set_time_limit(chrono::milliseconds(4000));
    mt19937 rng(options.seed);
    for (int sub = 1; sub <= 4; ++sub) {
        runner.section("Subtask " + to_string(sub), options.cases + 2 + (sub == 3) + 4 * (sub == 4));
        bool ok;
        if (sub == 1)
            ok = check(runner, "sample 1, singleton", {1, {}, {}, {1}, {4}}, 4);
        else if (sub == 2)
            ok = check(runner, "sample 2, repeated type", {7, {1,2,3,4,5,6}, {2,3,4,5,6,7}, {2}, {5}}, 15);
        else if (sub == 3)
            ok = check(runner, "sample 3, star", {5, {1,1,1,1}, {2,3,4,5}, {1,2}, {3,8}}, 8);
        else
            ok = check(runner, "sample 4, mixed types", {6, {1,1,1,1,5}, {2,3,4,5,6}, {1,2,3}, {3,7,12}}, 10);

        // Arms of lengths 2, 2, 3. The radius-3 hub and one tip cost 4.
        if (ok && sub == 3)
            ok = check(runner, "two balanced branches under a loose height bound",
                       {8, {1,2,1,4,1,6,7}, {2,3,4,5,6,7,8}, {1,3}, {1,3}}, 4);

        for (int i = 0; ok && i < options.cases; ++i) {
            int n = 1 + rng() % 12;
            int m = sub == 2 ? 1 : 1 + rng() % min(n, 5);
            Shape shape = sub == 1 ? Path : Shape(rng() % 5);
            vector<int> r(n);
            iota(r.begin(), r.end(), 1);
            shuffle(r.begin(), r.end(), rng);
            r.resize(m);
            sort(r.begin(), r.end());
            vector<long long> p(m);
            long long price = 1 + rng() % 9;
            for (int j = 0; j < m; ++j) {
                p[j] = price;
                price += 1 + rng() % 11;
            }
            ok = check(runner, "random " + to_string(i + 1), tree(n, shape, r, p, rng));
        }
        if (!ok) continue;
        if (sub == 1)
            check(runner, "long path, 64-bit answer", tree(500000, Path, {1,3}, {500000000,1000000000}, rng), 100000000000000LL);
        if (sub == 2)
            check(runner, "large star, self coverage only", tree(500000, Star, {1}, {7000}, rng), 3500000000LL);
        if (sub == 3) {
            // One leaf completes a 5001-city diameter path. A path cover
            // centered on the spine also covers every sibling of that leaf.
            vector<int> path(5002);
            for (int n = 1; n <= 5001; ++n)
                path[n] = min({4 + path[max(0, n - 3)], 41 + path[max(0, n - 33)],
                               202 + path[max(0, n - 165)]});
            check(runner, "9999-city broom", tree(9999, Broom, {2,17,83}, {4,41,202}, rng), path.back());
        }
        if (sub == 4) {
            if (!check(runner, "500000 cities, local reach 100000", spine_with_leaf(), 6))
                continue;
            if (!check(runner, "500000 cities, 100 widely spaced local radii",
                       mixed_large_radii(rng), 420003))
                continue;
            if (!check(runner, "three forked arms, large local radii on long branches",
                       forked_arms(), 3000))
                continue;
            vector<int> r(100);
            vector<long long> p(100);
            iota(r.begin(), r.end(), 1);
            iota(p.begin(), p.end(), 5);
            r.back() = 500000;
            if (!check(runner, "country-wide radius", tree(500000, Broom, r, p, rng), 104))
                continue;

            // Each spine city has one private leaf. A radius-R station covers
            // at most max(1, 2R-3) private leaves. Every type costs at least
            // twice this capacity, and type 4 covers blocks of five exactly.
            r.back() = 100;
            for (int i = 0; i < 100; ++i) p[i] = 4LL * i + 3;
            p[3] = 10;
            p[2] = 8;
            Case comb{500000, {}, {}, r, p};
            for (int v = 1; v <= 250000; ++v) {
                comb.a.push_back(v);
                comb.b.push_back(v + 250000);
                if (v == 250000) break;
                comb.a.push_back(v);
                comb.b.push_back(v + 1);
            }
            check(runner, "500000-city comb, 100 local types", comb, 500000);
        }
    }
}
