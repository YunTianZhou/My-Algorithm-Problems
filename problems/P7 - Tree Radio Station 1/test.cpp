#include <bits/stdc++.h>
using namespace std;

struct Case {
    int n;
    char plan;
    vector<int> A, B;
};

// Enumerate station subsets using independently computed all-pairs distances.
int brute(const Case& c) {
    int n = c.n;
    vector<vector<int>> d(n, vector<int>(n, n));
    for (int i = 0; i < n; ++i) d[i][i] = 0;
    for (int i = 0; i + 1 < n; ++i) {
        int a = c.A[i] - 1, b = c.B[i] - 1;
        d[a][b] = d[b][a] = 1;
    }
    for (int k = 0; k < n; ++k)
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                d[i][j] = min(d[i][j], d[i][k] + d[k][j]);
    int best = n + 1;
    vector<int> covered(1 << n);
    for (int R = 1; R <= n; ++R) {
        vector<int> ball(n);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                if (d[i][j] < R) ball[i] |= 1 << j;
        for (int mask = 1; mask < (1 << n); ++mask) {
            covered[mask] = covered[mask & (mask - 1)] | ball[__builtin_ctz(mask)];
            if (covered[mask] == (1 << n) - 1) {
                int k = __builtin_popcount(mask);
                best = min(best, c.plan == 'A' ? k + R : (k + 1) * R);
            }
        }
    }
    return best;
}

enum Shape { Path, Star, Broom, Binary, Random };

Case generate(int n, char plan, Shape shape, mt19937& rng) {
    vector<int> label(n);
    iota(label.begin(), label.end(), 1);
    shuffle(label.begin(), label.end(), rng);
    vector<pair<int, int>> edges;
    for (int i = 1; i < n; ++i) {
        int p = i - 1;
        if (shape == Star) p = 0;
        if (shape == Broom) p = min(p, n / 2);
        if (shape == Binary) p = (i - 1) / 2;
        if (shape == Random) p = rng() % i;
        edges.push_back(minmax(label[p], label[i]));
    }
    shuffle(edges.begin(), edges.end(), rng);
    Case c{n, plan, {}, {}};
    for (auto [a, b] : edges) {
        c.A.push_back(a);
        c.B.push_back(b);
    }
    return c;
}

// Two radius-(t+1) hubs cost 3(t+1). A single station needs radius 2(t+1).
// For R <= t, the 12 arm tips require distinct stations. If R > (t+1)/3
// this already costs more. Otherwise each arm has t-R+1 cities at depth
// >= R, and a station can reach at most 2R-1 of these, all on one arm.
// Hence KR >= 6(t-R+1) >= 4(t+1).
Case two_hubs(int t) {
    Case c{14 * t + 2, 'B', {}, {}};
    int last = 1;
    auto extend = [&](int u, int length) {
        while (length--) {
            c.A.push_back(u);
            c.B.push_back(++last);
            u = last;
        }
        return u;
    };
    int second = extend(1, 2 * t + 1);
    for (int hub : {1, second})
        for (int arm = 0; arm < 6; ++arm)
            extend(hub, t);
    return c;
}

bool judge_case(judge::Runner& runner, const Case& c, int known = -1) {
    int expected = reference::Oracle().solve(c.n, c.plan, c.A, c.B);
    if ((known >= 0 && known != expected) || (c.n <= 12 && brute(c) != expected))
        throw logic_error("P7 oracle disagrees with independent answer");
    return runner.test("N=" + to_string(c.n) + " plan " + c.plan,
                       make_tuple(c.n, c.plan, c.A, c.B), expected);
}

void run_tests(judge::Runner& runner, const judge::Options& options) {
    runner.set_time_limit(chrono::milliseconds(3000));
    mt19937 rng(options.seed);
    vector<pair<Case, int>> samples{
        {{1, 'A', {}, {}}, 2},
        {{9, 'A', {1,2,3,4,5,6,7,8}, {2,3,4,5,6,7,8,9}}, 5},
        {{8, 'A', {1,1,1,4,5,6,6}, {2,3,4,5,6,7,8}}, 4},
        {{8, 'B', {1,1,1,4,5,6,6}, {2,3,4,5,6,7,8}}, 6}
    };
    for (int sub = 1; sub <= 4; ++sub) {
        int sampleCount = sub == 1 ? 2 : sub == 3 ? 3 : 4;
        runner.section("Subtask " + to_string(sub), sampleCount + options.cases + 2 + (sub == 2 || sub == 4));
        bool ok = true;
        for (int i = 0; ok && i < sampleCount; ++i)
            ok = judge_case(runner, samples[i].first, samples[i].second);
        for (int i = 0; ok && i < options.cases; ++i) {
            Shape shape = sub == 1 ? Path : Shape(rng() % 5);
            int n = 1 + rng() % 12;
            ok = judge_case(runner, generate(n, sub == 3 || i % 2 ? 'A' : 'B', shape, rng));
        }
        int n = sub == 2 ? 3000 : 200000;
        if (ok) ok = judge_case(runner, generate(n, 'A', sub == 1 ? Path : Broom, rng));
        if (ok) ok = judge_case(runner, generate(n, sub == 3 ? 'A' : 'B',
                                            sub == 1 ? Path : Star, rng));
        if (ok && (sub == 2 || sub == 4)) {
            int t = sub == 2 ? 200 : 14000;
            judge_case(runner, two_hubs(t), 3 * (t + 1));
        }
    }
}
