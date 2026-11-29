#include <bits/stdc++.h>
using namespace std;

// Frozen full-constraint reference; submission edits are compiled separately.
class Oracle {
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
