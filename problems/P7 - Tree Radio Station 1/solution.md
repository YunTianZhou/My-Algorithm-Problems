## Subtask 1

A tree of maximum degree two is a path. For radius $R$, one station covers at most $w=2R-1$ consecutive cities. Split the path into blocks of length $w$, with a possibly shorter last block. A station at a midpoint covers each block, so the exact minimum is $K=\lceil N/w\rceil$. Try every $R$ from $1$ to $N$ and minimize the requested cost.

Time complexity: $O(N)$  
Space complexity: $O(1)$ auxiliary space

```cpp
class Solution {
public:
    int solve(int n, char plan, vector<int> A, vector<int> B) {
        int best = n + 1;
        for (int R = 1; R <= n; ++R) {
            int width = 2 * R - 1;
            int k = (n + width - 1) / width;
            best = min(best, plan == 'A' ? k + R : (k + 1) * R);
        }
        return best;
    }
};
```

## Subtask 2

Fix $R$ and measure distances in edges, so a station reaches $r=R-1$ edges. Root the tree anywhere and process children before their parent. At each vertex $u$, keep two distances within its subtree:

- `near` is the distance to the nearest installed station, or infinity if there is none.
- `far` is the greatest depth below $u$ of a city still uncovered by those stations, or $-1$ if all are covered.

Merge the children by taking the minimum station distance and maximum uncovered distance, adding one for each child edge. Include $u$ as an uncovered candidate at distance zero. If `near + far <= r`, every candidate is covered through $u$. Otherwise a deepest candidate remains uncovered: its own child's stations already failed to cover it, and a path from any other child goes through $u$. For $u$ itself the test is exact as well.

When `far == r`, install a station at $u$ and clear all remaining candidates. At the root, also install a station if any candidate remains. An uncovered distance passed to a parent is always less than $r$, so each installation covers all remaining candidates in its subtree.

**Optimality.** For each installation, choose a deepest still-uncovered city as its witness. A non-root witness is $r$ edges below its installation vertex, so stations outside that subtree are too far to cover it. A root witness has already been checked against all earlier stations. After installing at $u$, its entire subtree is covered, so every later witness lies outside that subtree. The path from the earlier witness to the later one passes through $u$. The earlier witness is exactly $r$ edges from $u$ (only the final root installation can be shorter), and the later one is more than $r$ edges from $u$, since it is still uncovered. Thus witnesses are pairwise more than $2r$ apart. Any station covers at most one witness, which proves the greedy count is minimum.

Try all $N$ radii. The code numbers vertices in breadth-first order so each vertex's children occupy one contiguous range. Scanning these ranges backwards avoids recursion on a long path.

Time complexity: $O(N^2)$  
Space complexity: $O(N)$

```cpp
class Solution {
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
        int best = n + 1;
        for (int R = 1; R <= n; ++R) {
            int k = stations(n, R - 1, near, far);
            best = min(best, plan == 'A' ? k + R : (k + 1) * R);
        }
        return best;
    }
};
```

## Subtask 3

For plan A, first try $R_0=\lceil\sqrt N\rceil$. The edge-radius $R_0-1$ balls around the greedy witnesses from subtask 2 are disjoint. Each contains at least $R_0$ cities: either it contains the entire tree, or a path from its centre to a city outside it starts with $R_0$ cities inside the ball. Hence $K(R_0)\le\lfloor N/R_0\rfloor$.

This gives a feasible cost at most $2\lceil\sqrt N\rceil$. Try increasing radii while $R+1$ is smaller than the best cost found. Every cover needs at least one station, so once this fails, no remaining radius can improve the answer.

Time complexity: $O(N\sqrt N)$  
Space complexity: $O(N)$

```cpp
class Solution {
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
        int best = R0 + stations(n, R0 - 1, near, far);
        for (int R = 1; R + 1 < best; ++R)
            best = min(best, R + stations(n, R - 1, near, far));
        return best;
    }
};
```

## Subtask 4

For plan B, let $K(R)$ be the greedy minimum station count at radius $R$. It is nonincreasing, and the disjoint witness balls from subtask 3 give $K(R)\le\lfloor N/R\rfloor$. On any interval where $K(R)$ is constant, the cost $(K(R)+1)R$ increases with $R$. Only the first radius of each such interval can be optimal.

Try all radii through $S=\lceil\sqrt N\rceil$. Cover the remaining radii with doubling intervals $[L,\min(2L,N)]$, starting at $L=S$. In each interval, evaluate both endpoints. If their station counts agree, every radius between them has that same count. Otherwise evaluate the midpoint and recurse on both halves, reusing the endpoint counts. As an optional shortcut, every interior radius costs at least $(l+1)(K(r)+1)$ on $[l,r]$, so discard the interior if this cannot improve the answer. Once a radius needs one station, larger radii cannot improve its cost.

**Number of greedy calls.** Consider a doubling interval starting at $L=2^j S$. It contains at most $q=\lfloor N/L\rfloor$ strict decreases. At recursion depth $h$, at most $\min(2^h,q)$ intervals need splitting: each contains a different decrease. Summing over at most $\lceil\log_2 L\rceil$ levels gives $O(q(1+\log_2(L/q)))$ midpoint evaluations. Since $q=\Theta(S/2^j)$ and $L/q=\Theta(4^j)$, this is $O(S(j+1)/2^j)$. Summing over $j$ gives $O(S)$ calls, including the endpoint evaluations. The small-radius scan also uses $O(S)$ calls.

Time complexity: $O(N\sqrt N)$  
Space complexity: $O(N)$

```cpp
class Solution {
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
```
