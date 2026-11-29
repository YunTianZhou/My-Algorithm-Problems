#include <bits/stdc++.h>
using namespace std;

class Oracle {
    using Cost = long long;
    static constexpr Cost INF = LLONG_MAX / 4;

    struct RangeMin {
        int size;
        vector<Cost> tree;

        explicit RangeMin(int n) : size(n), tree(2 * n, INF) {}
        Cost at(int i) const { return tree[size + i]; }

        void set(int i, Cost cost) {
            i += size;
            tree[i] = cost;
            for (i /= 2; i; i /= 2) {
                Cost best = min(tree[2 * i], tree[2 * i + 1]);
                if (tree[i] == best) break;
                tree[i] = best;
            }
        }

        Cost minimum(int first, int end) const {
            Cost best = INF;
            for (first += size, end += size; first < end; first /= 2, end /= 2) {
                if (first & 1) best = min(best, tree[first++]);
                if (end & 1) best = min(best, tree[--end]);
            }
            return best;
        }
    };

public:
    long long solve(int n, int m, vector<int> A, vector<int> B,
                    vector<int> R, vector<long long> P) {
        vector<vector<int>> light(n);
        for (int i = 0; i < n - 1; ++i) {
            int u = A[i] - 1, v = B[i] - 1;
            light[u].push_back(v);
            light[v].push_back(u);
        }

        // Root the tree, then keep the tallest child separate from its siblings.
        vector<int> order{0}, parent(n, -1), heavy(n, -1), height(n);
        for (int i = 0; i < n; ++i) {
            int v = order[i];
            auto& children = light[v];
            if (v != 0) children.erase(find(children.begin(), children.end(), parent[v]));
            for (int u : children) {
                parent[u] = v;
                order.push_back(u);
            }
        }
        for (auto it = order.rbegin(); it != order.rend(); ++it) {
            int v = *it;
            auto& children = light[v];
            if (children.empty()) continue;
            auto tallest = max_element(children.begin(), children.end(),
                [&](int a, int b) { return height[a] < height[b]; });
            heavy[v] = *tallest;
            height[v] = height[*tallest] + 1;
            children.erase(tallest);
        }

        // Shifting up a heavy edge reuses both child tables in place.
        vector<int> g(n), e(n);
        int start = 0;
        for (int head : order) {
            if (head != 0 && heavy[parent[head]] == head) continue;
            int length = height[head] + 1;
            for (int v = head, j = 0; v >= 0; v = heavy[v], ++j) {
                g[v] = start + j;
                e[v] = 2 * start + length - 1 - j;
            }
            start += length;
        }

        vector<Cost> outside(n), sideCost, merged;
        RangeMin inside(2 * n);
        for (auto it = order.rbegin(); it != order.rend(); ++it) {
            int v = *it;
            int count = 0;
            for (int u : light[v]) count = max(count, height[u] + 1);
            sideCost.assign(count, 0);
            merged.resize(count);
            for (int u : light[v])
                for (int s = 0; s <= height[u]; ++s)
                    sideCost[s] += outside[g[u] + s]; // G_u(s-1)

            // First try the heavy child as supplier, then each light child.
            for (int s = 0; s < count; ++s)
                merged[s] = inside.at(e[v] + s) + sideCost[s];
            for (int u : light[v]) {
                for (int s = 0; s < height[u]; ++s) {
                    Cost other = outside[g[v] + s + 1] + sideCost[s] - outside[g[u] + s];
                    merged[s] = min(merged[s], inside.at(e[u] + s + 1) + other);
                }
            }
            for (int s = 0; s < count; ++s) {
                inside.set(e[v] + s, min(INF, merged[s]));
                outside[g[v] + s + 1] += sideCost[s];
            }

            // Alternatively, buy the supplying station at v itself.
            for (int i = 0; i < m; ++i) {
                int s = min(R[i] - 1, height[v]);
                Cost cost = P[i];
                if (s < height[v]) cost += outside[g[v] + s + 1];
                if (cost < inside.at(e[v] + s)) inside.set(e[v] + s, cost);
                if (s == height[v]) break;
            }

            Cost full = inside.minimum(e[v], e[v] + height[v] + 1);
            outside[g[v]] = full; // G_v(-1)
            for (int s = 0; s < count; ++s) {
                Cost& partial = outside[g[v] + s + 1];
                partial = min(partial, full);
            }
        }
        return outside[g[0]];
    }
};
