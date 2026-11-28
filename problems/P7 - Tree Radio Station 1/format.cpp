#include <bits/stdc++.h>
using namespace std;

// A[i] and B[i] are the 1-based endpoints of signal line i.
class Solution {
public:
    int solve(int n, char plan, vector<int> A, vector<int> B) {
        vector<vector<int>> adj(n);
        for (int i = 0; i < n - 1; ++i) {
            int a = A[i] - 1, b = B[i] - 1;
            adj[a].push_back(b);
            adj[b].push_back(a);
        }

        struct Solver {
            static constexpr int NEG = -1000000000;
            static constexpr int INF = 1000000000;

            int N;
            vector<vector<int>> adj;
            vector<int> parent, order;
            vector<int> mx, mn, seen;
            int version = 0;

            Solver(int n, vector<vector<int>>& adj_) 
                : N(n), adj(adj_), parent(n), order(), mx(n), mn(n), seen(n, 0) {
                order.reserve(n);
            }

            void build() {
                vector<int> st;
                st.push_back(0);
                parent[0] = -1;

                while (!st.empty()) {
                    int v = st.back();
                    st.pop_back();
                    order.push_back(v);

                    for (int u : adj[v]) {
                        if (u == parent[v]) continue;
                        parent[u] = v;
                        st.push_back(u);
                    }
                }
            }

            int exact_k(int r) {
                ++version;
                int cnt = 0;

                for (int idx = N - 1; idx >= 0; --idx) {
                    int v = order[idx];

                    if (seen[v] != version) {
                        seen[v] = version;
                        mx[v] = NEG;
                        mn[v] = INF;
                    }

                    int far = mx[v];
                    int near = mn[v];

                    if (far < 0) far = 0;

                    if (near <= r && far + near <= r) {
                        far = NEG;
                    }

                    if (far == r) {
                        ++cnt;
                        near = 0;
                        far = NEG;
                    }

                    int p = parent[v];

                    if (p != -1) {
                        if (seen[p] != version) {
                            seen[p] = version;
                            mx[p] = NEG;
                            mn[p] = INF;
                        }

                        if (far != NEG) {
                            int val = far + 1;
                            if (val > mx[p]) mx[p] = val;
                        }

                        if (near != INF) {
                            int val = near + 1;
                            if (val < mn[p]) mn[p] = val;
                        }
                    } else {
                        if (far != NEG) ++cnt;
                    }
                }

                return cnt;
            }

            bool can_cover(int r, int K) {
                ++version;
                int cnt = 0;

                for (int idx = N - 1; idx >= 0; --idx) {
                    int v = order[idx];

                    if (seen[v] != version) {
                        seen[v] = version;
                        mx[v] = NEG;
                        mn[v] = INF;
                    }

                    int far = mx[v];
                    int near = mn[v];

                    if (far < 0) far = 0;

                    if (near <= r && far + near <= r) {
                        far = NEG;
                    }

                    if (far == r) {
                        ++cnt;
                        if (cnt > K) return false;

                        near = 0;
                        far = NEG;
                    }

                    int p = parent[v];

                    if (p != -1) {
                        if (seen[p] != version) {
                            seen[p] = version;
                            mx[p] = NEG;
                            mn[p] = INF;
                        }

                        if (far != NEG) {
                            int val = far + 1;
                            if (val > mx[p]) mx[p] = val;
                        }

                        if (near != INF) {
                            int val = near + 1;
                            if (val < mn[p]) mn[p] = val;
                        }
                    } else {
                        if (far != NEG) {
                            ++cnt;
                            if (cnt > K) return false;
                        }
                    }
                }

                return true;
            }
        };

        Solver sol(n, adj);
        sol.build();

        long long bestA = (1LL << 60);
        long long bestB = (1LL << 60);

        const int LIM = min(n, 1000);
        bool allCovered = false;

        for (int r = 0; r < LIM; ++r) {
            int k = sol.exact_k(r);
            long long R = r + 1LL;

            bestA = min(bestA, (long long)k + R);
            bestB = min(bestB, (long long)(k + 1) * R);

            if (k == 1) {
                allCovered = true;
                break;
            }
        }

        if (!allCovered && LIM < n) {
            int KmaxA = 0;
            long long tmpA = bestA - (LIM + 1LL) - 1;
            if (tmpA > 0) KmaxA = (int)tmpA;

            int KmaxB = 0;
            long long maxPlusOne = (bestB - 1) / (LIM + 1LL);
            if (maxPlusOne >= 2) KmaxB = (int)(maxPlusOne - 1);

            int Kmax = max(KmaxA, KmaxB);
            Kmax = min(Kmax, n);

            if (Kmax > 0) {
                vector<int> rmin(Kmax + 1);

                function<void(int, int, int, int)> solveRange =
                    [&](int KL, int KR, int lowR, int highR) {
                        if (KL > KR) return;

                        int midK = (KL + KR) >> 1;
                        int lo = lowR, hi = highR, ans = highR;

                        while (lo <= hi) {
                            int midR = (lo + hi) >> 1;
                            if (sol.can_cover(midR, midK)) {
                                ans = midR;
                                hi = midR - 1;
                            } else {
                                lo = midR + 1;
                            }
                        }

                        rmin[midK] = ans;

                        solveRange(KL, midK - 1, ans, highR);
                        solveRange(midK + 1, KR, lowR, ans);
                    };

                solveRange(1, Kmax, 0, n - 1);

                for (int K = 1; K <= Kmax; ++K) {
                    long long R = rmin[K] + 1LL;
                    bestA = min(bestA, (long long)K + R);
                    bestB = min(bestB, (long long)(K + 1) * R);
                }
            }
        }

        return (int)(plan == 'A' ? bestA : bestB);
    }
};