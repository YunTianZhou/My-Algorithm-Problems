#include <bits/stdc++.h>
using namespace std;

class Oracle {
    // Number vertices in BFS order so each child range is contiguous.
    vector<int> childEnd;
    void build(const vector<vector<int>>& graph) {
        vector<int> order{1}, parent(graph.size());
        childEnd.resize(graph.size());
        for (int i = 0; i < int(order.size()); ++i) {
            int u = order[i];
            for (int v : graph[u]) {
                if (v == parent[u]) continue;
                parent[v] = u;
                order.push_back(v);
            }
            childEnd[i] = int(order.size());
        }
    }

    int stations(int n, int r, vector<int>& near, vector<int>& far) {
        int count = 0;
        for (int i = n - 1; i >= 0; --i) {
            int closest = n + 1, deepest = 0;
            int first = i == 0 ? 1 : childEnd[i - 1];
            for (int j = first; j < childEnd[i]; ++j) {
                closest = min(closest, near[j] + 1);
                deepest = max(deepest, far[j] + 1);
            }
            if (closest + deepest <= r) deepest = -1;
            if (deepest == r || (i == 0 && deepest >= 0)) {
                ++count;
                closest = 0;
                deepest = -1;
            }
            near[i] = closest;
            far[i] = deepest;
        }
        return count;
    }

public:
    int solve(int n, char plan, vector<int> A, vector<int> B) {
        vector<vector<int>> graph(n + 1);
        for (int i = 0; i < n - 1; ++i) {
            graph[A[i]].push_back(B[i]);
            graph[B[i]].push_back(A[i]);
        }
        build(graph);
        vector<int> near(n), far(n);
        int R0 = int(ceil(sqrt(n)));
        if (plan == 'A') {
            int best = R0 + stations(n, R0 - 1, near, far);
            for (int R = 1; R + 1 < best; ++R)
                best = min(best, R + stations(n, R - 1, near, far));
            return best;
        }

        int best = n + 1;  // All cities transmit at radius 1.
        auto evaluate = [&](int R) {
            int k = stations(n, R - 1, near, far);
            best = min(best, (k + 1) * R);
            return k;
        };
        int k = n;
        for (int R = 1; R <= R0; ++R) {
            k = evaluate(R);
            if (k == 1) return best;
        }

        // Both endpoints have already been evaluated.
        auto search = [&](auto&& self, int l, int r, int kl, int kr) -> void {
            if (kl == kr || r - l <= 1 || (l + 1LL) * (kr + 1) >= best) return;
            int m = (l + r) / 2;
            int km = evaluate(m);
            self(self, l, m, kl, km);
            self(self, m, r, km, kr);
        };
        for (int l = R0; l < n && k > 1; ) {
            int r = min(2 * l, n);
            int kr = evaluate(r);
            search(search, l, r, k, kr);
            l = r;
            k = kr;
        }
        return best;
    }
};
