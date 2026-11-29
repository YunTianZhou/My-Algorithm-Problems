# P0008 Tree Radio Station 2

Measure distance in edges throughout. A station of type $i$ reaches $r_i=R_i-1$ edges, and its diameter bound is $D_i=2r_i$.

## Subtask 1

A station covers at most $D_i+1$ consecutive cities. A station covering the right endpoint can be shifted to cover the longest possible suffix. With $f(0)=0$, the minimum cost for a path of $x$ cities is therefore

$$
f(x)=\min_i\bigl(P_i+f(\max(0,x-D_i-1))\bigr).
$$

City labels do not affect the answer.

**Time complexity** $O(NM)$, with one transition per prefix length and station type.

**Space complexity** $O(N)$ for the prefix costs.

```cpp
#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    long long solve(int n, int m, vector<int> A, vector<int> B,
                    vector<int> R, vector<long long> P) {
        vector<long long> dp(n + 1, LLONG_MAX);
        dp[0] = 0;
        for (int x = 1; x <= n; ++x) {
            for (int i = 0; i < m; ++i) {
                int covered = min<long long>(x, 2LL * R[i] - 1);
                long long rest = dp[x - covered];
                if (rest <= LLONG_MAX - P[i])
                    dp[x] = min(dp[x], rest + P[i]);
            }
        }
        return dp[n];
    }
};
```

## Subtask 2

Choose a deepest outstanding city $x$. Place a station at its $r$-th ancestor $a$, or at the root if it has fewer ancestors. Every outstanding city below $a$ is within reach of $a$, since its depth is at most the depth of $x$. Any station covering $x$ lies below or at $a$. Its path to a city outside that subtree passes through $a$. Moving it to $a$ therefore preserves coverage of every outstanding city it served. Repeating gives a minimum station count.

A postorder traversal implements the greedy choice. At each vertex retain the greatest depth of a city still needing coverage and the shortest distance to an installed station in the subtree. Combine the children and include the vertex itself at depth zero. Clear the outstanding demand if the nearest station can reach the deepest demand through this vertex. If the outstanding depth equals $r$, place a station here. At the root, place one last station if needed. Multiply the count by the price.

**Time complexity** $O(N)$, since each edge is processed a constant number of times.

**Space complexity** $O(N)$ for the tree and per-city information.

```cpp
#include <bits/stdc++.h>
using namespace std;

class Solution {
public:
    long long solve(int n, int m, vector<int> A, vector<int> B,
                    vector<int> R, vector<long long> P) {
        const int radius = min(R[0], n) - 1;
        vector<vector<int>> graph(n);
        for (int i = 0; i < n - 1; ++i) {
            int u = A[i] - 1, v = B[i] - 1;
            graph[u].push_back(v);
            graph[v].push_back(u);
        }
        vector<int> parent(n, -1), order{0};
        for (int i = 0; i < n; ++i) {
            int u = order[i];
            for (int v : graph[u]) {
                if (v == parent[u]) continue;
                parent[v] = u;
                order.push_back(v);
            }
        }

        vector<int> nearest(n, n + 1), deepest(n, 0);
        int stations = 0;
        for (int i = n - 1; i >= 0; --i) {
            int u = order[i];
            if (nearest[u] + deepest[u] <= radius) deepest[u] = -1;
            if (deepest[u] == radius || (u == 0 && deepest[u] >= 0)) {
                ++stations;
                nearest[u] = 0;
                deepest[u] = -1;
            }
            if (u == 0) break;
            int v = parent[u];
            nearest[v] = min(nearest[v], nearest[u] + 1);
            if (deepest[u] >= 0)
                deepest[v] = max(deepest[v], deepest[u] + 1);
        }
        return stations * P[0];
    }
};
```

## Subtask 3

Root the tree and merge one child at a time. For a partially merged subtree at $v$, let $F(k)$ be the minimum cost when external coverage reaches $k$ edges beyond $v$. Use $k=-1$ for no external coverage. Let $G(k)$ be the minimum cost to cover the subtree internally while supplying at least $k\ge 0$ edges of reach at $v$.

For a single vertex, $F(-1)=P_1$, $F(k)=0$ for $k\ge0$, and $G(k)$ is the cheapest price with $r_i\ge k$. Write $F_c,G_c$ for a child's tables. The strongest internal station at $v$ is either on the previously merged side or on the child's side. Crossing the edge costs one unit of reach. Consequently,

$$
G'(k)=\min_{j\ge k}\min\{G(j)+F_c(j-1),\ G_c(j+1)+F(j)\}.
$$

An impossible reach costs infinity. Compute the outer minimum by scanning downward. At external reach $k\ge0$, use the external signal on both sides or use a stronger internal station, giving $F'(k)=\min(F(k)+F_c(k-1),G'(k))$. With no outside help, $F'(-1)=\min(F(-1)+F_c(-1),G'(0))$. Read $F(-1)$ at the root. The code handles any type that covers the whole tree from a diameter midpoint as a single purchase. Let $K$ be the largest edge reach among the remaining types. If none remain, the algorithm returns after computing the diameter.

**Time complexity** $O(N(K+1)+M)$, or $O(N^2+M)$ in the worst case. Each of the $N-1$ merges scans all $K+1$ consecutive reach values. Even with only two station types, $K$ can grow linearly with $N$.

**Space complexity** $O(N(K+1))$ auxiliary space in the worst case.

The recurrence is exact for unrestricted trees, but the large local radii in the full tests make its reach scan too expensive. A 499,999-city spine with one extra leaf and radii 1 and 100,001 keeps $K=100{,}000$, requiring about 50 billion iterations.

```cpp
#include <bits/stdc++.h>
using namespace std;

class Solution {
    using Cost = long long;
    static constexpr Cost inf = LLONG_MAX;
    static Cost add(Cost a, Cost b) {
        return a > inf - b ? inf : a + b;
    }

    // outside[k+1] allows an external signal reaching k edges beyond the root
    // (-1 means none). inside[k] requires an internal station reaching that far.
    struct Profile {
        vector<Cost> outside, inside;
    };

public:
    Cost solve(int n, int m, vector<int> A, vector<int> B,
               vector<int> R, vector<Cost> P) {
        vector<vector<int>> adj(n);
        for (int i = 0; i < n - 1; ++i) {
            int a = A[i] - 1, b = B[i] - 1;
            adj[a].push_back(b);
            adj[b].push_back(a);
        }
        vector<int> parent(n, -1), order{0};
        for (size_t i = 0; i < order.size(); ++i) {
            int u = order[i];
            for (int v : adj[u]) {
                if (v == parent[u]) continue;
                parent[v] = u;
                order.push_back(v);
            }
        }

        vector<int> height(n);
        int diameter = 0;
        for (int i = n - 1; i > 0; --i) {
            int v = order[i], u = parent[v], arm = height[v] + 1;
            diameter = max(diameter, arm + height[u]);
            height[u] = max(height[u], arm);
        }
        // At the midpoint of a diameter, one such station covers the country.
        int universal = lower_bound(R.begin(), R.end(), 1 + (diameter + 1) / 2) - R.begin();
        Cost whole = universal == m ? inf : P[universal];
        if (universal == 0) return whole;
        m = universal;
        int limit = min(n, R[m - 1]) - 1;
        Profile singleton{vector<Cost>(limit + 2, 0), vector<Cost>(limit + 1)};
        singleton.outside[0] = P.front();
        for (int k = 0, i = 0; k <= limit; ++k) {
            while (i + 1 < m && R[i] <= k) ++i;
            singleton.inside[k] = P[i];
        }

        // Materialize a parent's partial profile only after its first child.
        vector<Profile> dp(n);
        for (int i = n - 1; i > 0; --i) {
            int v = order[i];
            const Profile& child = dp[v].inside.empty() ? singleton : dp[v];
            Profile& up = dp[parent[v]];
            if (up.inside.empty()) up = singleton;
            Cost stronger = inf;
            for (int k = limit; k >= 0; --k) {
                Cost fromParent = add(up.inside[k], child.outside[k]);
                Cost fromChild = k == limit ? inf
                    : add(child.inside[k + 1], up.outside[k + 1]);
                stronger = min({stronger, fromParent, fromChild});
                up.inside[k] = stronger;
                up.outside[k + 1] = min(stronger,
                    add(up.outside[k + 1], child.outside[k]));
            }
            up.outside[0] = min(stronger, add(up.outside[0], child.outside[0]));
            dp[v] = {};
        }
        return min(whole, dp[0].outside[0]);
    }
};
```

## Subtask 4

Assign each city $v$ to the installed station $s$ maximizing $r_s-\operatorname{dist}(s,v)$, breaking ties by a fixed station order. A covering station has nonnegative score. At each step toward the winner its score increases by one, while every other score increases by at most one. The entire path to the winner therefore has the same assignment. Each nonempty assigned region is connected and has diameter at most $D_s$.

Conversely, a connected component of diameter $d$ has a city at the midpoint of a longest path with eccentricity $\lceil d/2\rceil$. Whenever $d\le D_i$, one station of type $i$ covers it. The original optimum thus equals the cheapest partition into connected components, each paid for by a type that can cover its diameter.

### Open component

At a vertex $v$, fix a station type and write $D$ for its diameter bound. Keep the component containing $v$ open so it can extend through the parent edge. Let $A(h)$ be the minimum cost of all other components, subject to the open component having diameter at most $D$ and height at most $h$ from $v$. For a singleton, $A(h)=0$. Store heights only up to the smaller of $D$ and the subtree height. Beyond the stored range the value is constant.

After merging all children, close the component at $v$ for

$$
C_v=\min_i\{P_i+A_i(D_i)\}.
$$

When attaching a child $u$, cutting the edge costs $C_u$. Keeping the edge consumes one unit of height. The child's contribution at the parent is $B(0)=C_u$ and $B(h)=\min(C_u,A_u(h-1))$ for $h\ge1$.

### Merging two sides

Let $H$ be the merged profile and set $H(-1)=\infty$. For $0\le h\le D$, put $t=\min(h,D-h)$. Then

$$
H(h)=\min\{H(h-1),\ A(h)+B(t),\ A(t)+B(h)\}.
$$

If a merged component has height exactly $h$, one side attains $h$. The other side has height at most $h$ and at most $D-h$, because the path between their deepest vertices passes through $v$. Either side can attain $h$. If both heights are smaller, $H(h-1)$ already covers the choice. Every term combines feasible components, which proves the recurrence. For example, when $D=h=4$, two arms of height two fit together. The first term preserves that option.

### Amortized implementation

Process a tallest child first and reuse its profile. Let $s$ be the stored height of a shorter child after shifting it to the parent. Whenever $s\le h\le D-s$, the shorter side may take its full height, even if the taller side uses all $h$ edges. On this interval the exact answer is $A(h)+B(s)$. The remaining heights lie in two end ranges of at most $s$ entries each. Evaluate the recurrence there, including the prefix minimum, and apply the common middle increment through a single offset.

Store equal consecutive entries as runs in a deque. Shifting a profile by one edge prepends the cut cost, clips the initial runs to that cost, and drops the last entry if the diameter cap is reached. Each removed run was previously inserted. A merge creates or touches $O(s+1)$ runs plus those amortized removals.

Following a tallest child from each vertex partitions the tree into disjoint paths. Every other child starts one such path, whose vertex count is its subtree height plus one. The sum of shorter branch lengths charged by all merges is therefore $O(N)$ per type. Closing every vertex takes another $O(NM)$ operations.

The submission uses iterative traversals, merges siblings as soon as they finish, handles leaf children as a group, and reads pendant-path costs from the path recurrence. It also considers the cheapest type that can cover the entire tree as one separate candidate. Any cover using such a type costs at least that candidate.

For trees with short side branches, the implementation also uses an exact spine optimization. Follow tallest children from the root. If the deepest side branch at every spine coordinate $x$ has height $w_x$ at most the smallest station reach, any station can move to its attachment on the spine. This keeps its entire attachment group covered and shortens its paths to all other groups. A spine station covers the group at $x$ exactly when its interval contains $[x-w_x,x+w_x]$.

Discard contained demand intervals. The remaining left and right endpoints both increase with $x$. For each rightmost demand $j$ and type $i$, the longest feasible suffix starts at the first demand with left endpoint at least $\mathrm{right}_j-D_i$. A station can cover that suffix because its extreme endpoints are at most $D_i$ apart. Its center can be clamped to the spine since each group height fits its radius. Add $P_i$ to the optimum for the preceding prefix. The first feasible index advances monotonically for each type, so all suffix transitions together take $O(NM)$ time.

**Time complexity** $O(NM)$ amortized.

**Space complexity** $O(NM)$ in the worst case.

```cpp
#include <bits/stdc++.h>
using namespace std;

class Solution {
    // Equal consecutive height bounds share a run. The offset adds the
    // saturated cost of a shorter branch to the whole remaining middle.
    template<class Cost> struct Profile {
        struct Run { Cost value; int count; };
        vector<Run> ring;
        int head = 0, runs = 0, length = 0;
        Cost offset = 0;

        Run& at(int i) { return ring[(head + i) & (ring.size() - 1)]; }
        void reserve_run() {
            if (size_t(runs) < ring.size()) return;
            vector<Run> bigger(max(4, 2 * runs));
            for (int i = 0; i < runs; ++i) bigger[i] = at(i);
            ring.swap(bigger);
            head = 0;
        }
        Cost front() { return offset + at(0).value; }
        Cost back() { return offset + at(runs - 1).value; }
        void push(bool first, Cost value, int count = 1) {
            if (!count) return;
            length += count;
            if (runs && at(first ? 0 : runs - 1).value == value - offset) {
                at(first ? 0 : runs - 1).count += count;
                return;
            }
            reserve_run();
            if (first) head = (head - 1) & (ring.size() - 1);
            at(first ? 0 : runs) = {value - offset, count};
            ++runs;
        }
        Cost pop(bool first, int count = 1) {
            Run& run = at(first ? 0 : runs - 1);
            Cost result = offset + run.value;
            length -= count;
            run.count -= count;
            if (!run.count) {
                --runs;
                if (first) head = (head + 1) & (ring.size() - 1);
            }
            return result;
        }
        // Shift the profile up one edge. Cutting that edge costs closed.
        void lift(Cost closed, int diameter) {
            if (length == diameter + 1) pop(false);
            int prefix = 1;
            while (runs && front() >= closed) {
                int count = at(0).count;
                prefix += count;
                pop(true, count);
            }
            push(true, closed, prefix);
        }
    };

    template<class Cost> struct Scratch {
        vector<Cost> low, high, shortRow;

        template<class ShortRow>
        void merge(Profile<Cost>& a, int s, int d, ShortRow shortValue) {
            int h = a.length - 1;
            // [s,d-s] has no cross-branch diameter restriction. If this
            // interval is empty, the two explicit end ranges meet at s.
            int highStart = max(s, d - s + 1);
            int highCount = max(0, h - highStart + 1);
            low.resize(s);
            high.resize(highCount);
            for (int k = 0; k < s; ++k) low[k] = a.pop(true);
            for (int j = highCount - 1; j >= 0; --j) high[j] = a.pop(false);
            a.offset += shortValue(s);
            Cost previous = a.length ? a.back() : 0;
            // Compute the high end before overwriting the old low values.
            // When the middle is empty, finish the prefix minimum below.
            for (int j = 0; j < highCount; ++j) {
                int t = d - (highStart + j);
                high[j] = min(high[j] + shortValue(t), low[t] + shortValue(s));
            }
            for (int k = s - 1; k >= 0; --k) {
                int t = min(k, d - k);
                low[k] = min(low[k] + shortValue(t), low[t] + shortValue(k));
            }
            for (int k = 1; k < s; ++k) low[k] = min(low[k], low[k - 1]);
            if (!a.length && s) previous = low.back();
            for (int k = s - 1; k >= 0; --k) a.push(true, low[k]);
            for (Cost value : high) {
                previous = min(previous, value);
                a.push(false, previous);
            }
        }
    };

    template<class Cost>
    static long long cover(int n, int m, const vector<int>& parent,
                           const vector<int>& order, const vector<int>& heavy,
                           const vector<int>& leaves, const vector<int>& pathLength,
                           const vector<int>& d, const vector<long long>& price,
                           long long universal) {
        using Bundle = vector<Profile<Cost>>;
        vector<unique_ptr<Bundle>> rows(n);
        vector<unique_ptr<Bundle>> pool;
        vector<Cost> closed(n, price[0]);
        // A pendant path of length l contributes pathCost[l-h] when the
        // parent's open component takes its first h cities.
        int maxPath = *max_element(pathLength.begin(), pathLength.end());
        vector<Cost> pathCost(maxPath + 1);
        for (int len = 1; len <= maxPath; ++len) {
            Cost best = Cost(len) * price[0];
            for (int i = 0; i < m; ++i) {
                Cost rest = pathCost[max(0, len - d[i] - 1)];
                if (rest < best && price[i] < best - rest) best = rest + price[i];
            }
            pathCost[len] = best;
        }
        if (pathLength[0]) return (long long)min(Cost(universal), pathCost[n]);
        Scratch<Cost> scratch;
        auto startParent = [&](int v, int child) {
            if (rows[child]) {
                rows[v] = move(rows[child]);
                for (int i = 0; i < m; ++i)
                    (*rows[v])[i].lift(closed[child], d[i]);
            } else {
                if (pool.empty()) rows[v] = make_unique<Bundle>(m);
                else { rows[v] = move(pool.back()); pool.pop_back(); }
                for (int i = 0; i < m; ++i) {
                    auto& row = (*rows[v])[i];
                    int len = pathLength[child];
                    if (len == 1) row.push(true, 0); // Included with the leaf group.
                    else for (int h = 0; h <= min(len, d[i]); ++h)
                        row.push(false, pathCost[len - h]);
                }
            }
            // All leaf children together have height one and diameter two.
            if (leaves[v]) {
                Cost cut = Cost(leaves[v]) * price[0];
                for (int i = 0; i < m; ++i) {
                    auto& a = (*rows[v])[i];
                    if (d[i] == 0) { a.offset += cut; continue; }
                    if (a.length == d[i] + 1) {
                        Cost last = a.pop(false);
                        a.push(false, min(last + cut, a.back()));
                    }
                    if (a.length == 1) a.push(false, a.front());
                    Cost first = a.pop(true);
                    a.push(true, first + cut);
                }
            }
        };
        auto mergeSibling = [&](int v, int u) {
            int len = pathLength[u];
            if (len) {
                for (int i = 0; i < m; ++i)
                    scratch.merge((*rows[v])[i], min(len, d[i]), d[i],
                                  [&](int h) { return pathCost[len - h]; });
                return;
            }
            for (int i = 0; i < m; ++i) {
                auto& b = (*rows[u])[i];
                b.lift(closed[u], d[i]);
                int s = b.length - 1;
                scratch.shortRow.resize(s + 1);
                for (int h = 0; h <= s; ++h) scratch.shortRow[h] = b.pop(true);
                scratch.merge((*rows[v])[i], s, d[i],
                              [&](int h) { return scratch.shortRow[h]; });
                b.offset = 0;
            }
            pool.push_back(move(rows[u]));
        };
        // Finish the tallest child first and consume each sibling as soon
        // as it finishes. A high-degree vertex needs only one accumulator.
        for (auto it = order.rbegin(); it != order.rend(); ++it) {
            int v = *it;
            if (pathLength[v]) closed[v] = pathCost[pathLength[v]];
            else {
                Cost best = Cost(n) * price[0];
                for (int i = 0; i < m; ++i) {
                    Cost open = (*rows[v])[i].back();
                    if (open < best && price[i] < best - open) best = open + price[i];
                }
                closed[v] = best;
            }
            int u = parent[v];
            if (u < 0 || pathLength[u]) continue;
            if (heavy[u] == v) startParent(u, v);
            else if (pathLength[v] != 1) mergeSibling(u, v);
        }
        return (long long)min(Cost(universal), closed[0]);
    }

    // If every side branch fits inside the smallest radius, projecting any
    // station to its attachment on the spine preserves its coverage. At
    // coordinate x, an interval must contain [x-height, x+height].
    static optional<long long> coverOnSpine(const vector<vector<int>>& adj,
            const vector<int>& parent, const vector<int>& heavy, const vector<int>& height,
            const vector<int>& diameter, const vector<long long>& price, long long universal) {
        vector<int> left, right;
        for (int v = 0, x = 0; v >= 0; v = heavy[v], ++x) {
            int side = 0;
            for (int u : adj[v])
                if (u != parent[v] && u != heavy[v]) side = max(side, 1 + height[u]);
            if (2 * side > diameter.front()) return nullopt;
            int lo = x - side, hi = x + side;
            // Centers arrive in order. Among maximal intervals the left
            // and right endpoints must therefore both increase strictly.
            if (!right.empty() && hi <= right.back()) continue;
            while (!left.empty() && lo <= left.back()) {
                left.pop_back();
                right.pop_back();
            }
            left.push_back(lo);
            right.push_back(hi);
        }
        vector<int> first(diameter.size());
        vector<long long> dp(left.size() + 1);
        for (size_t j = 0; j < left.size(); ++j) {
            long long best = LLONG_MAX;
            for (size_t i = 0; i < diameter.size(); ++i) {
                while (left[first[i]] < right[j] - diameter[i]) ++first[i];
                long long rest = dp[first[i]];
                if (price[i] < best - rest) best = rest + price[i];
            }
            dp[j + 1] = best;
        }
        return min(universal, dp.back());
    }

public:
    long long solve(int n, int m, vector<int> A, vector<int> B,
                    vector<int> R, vector<long long> P) {
        vector<vector<int>> adj(n);
        for (int i = 0; i < n - 1; ++i) {
            int a = A[i] - 1, b = B[i] - 1;
            adj[a].push_back(b);
            adj[b].push_back(a);
        }
        vector<int> parent(n, -1), order, stack{0};
        while (!stack.empty()) {
            int v = stack.back();
            stack.pop_back();
            order.push_back(v);
            for (int u : adj[v]) if (u != parent[v]) {
                parent[u] = v;
                stack.push_back(u);
            }
        }
        vector<int> height(n), heavy(n, -1), leaves(n);
        int diameter = 0;
        for (int j = n - 1; j > 0; --j) {
            int u = order[j], v = parent[u], arm = height[u] + 1;
            diameter = max(diameter, height[v] + arm);
            if (arm > height[v]) { height[v] = arm; heavy[v] = u; }
            if (height[u] == 0) ++leaves[v];
        }
        vector<int> pathLength(n);
        for (auto it = order.rbegin(); it != order.rend(); ++it) {
            int v = *it, children = int(adj[v].size()) - (v != 0);
            if (children == 0) pathLength[v] = 1;
            else if (children == 1 && pathLength[heavy[v]])
                pathLength[v] = 1 + pathLength[heavy[v]];
        }
        int local = lower_bound(R.begin(), R.end(), 1 + (diameter + 1) / 2) - R.begin();
        long long universal = local == m ? LLONG_MAX : P[local];
        if (local == 0) return universal;
        vector<int> d(local);
        for (int i = 0; i < local; ++i) d[i] = 2 * (R[i] - 1);
        if (!pathLength[0] && R.front() > 1) {
            auto answer = coverOnSpine(adj, parent, heavy, height, d, P, universal);
            if (answer) return *answer;
        }
        order.clear();
        stack.push_back(0);
        while (!stack.empty()) {
            int v = stack.back();
            stack.pop_back();
            order.push_back(v);
            if (heavy[v] >= 0) stack.push_back(heavy[v]);
            for (int u : adj[v])
                if (u != parent[v] && u != heavy[v]) stack.push_back(u);
        }
        if (P[0] <= LLONG_MAX / n)
            return cover<long long>(n, local, parent, order, heavy, leaves, pathLength, d, P, universal);
        return cover<__int128_t>(n, local, parent, order, heavy, leaves, pathLength, d, P, universal);
    }
};
```
