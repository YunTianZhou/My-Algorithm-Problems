# P0007 Tree Radio Station 1

**Time limit: 3000 ms per test case.**

A country has $N$ cities numbered from $1$ to $N$. The cities are connected by $N - 1$ signal lines, where the $i$-th line connects cities $A_i$ and $B_i$. The signal lines form a tree.

Let $d(a, b)$ denote the signal distance between city $a$ and city $b$. That is, the **number of cities** contained on the unique path connecting these two cities (where the path consists of signal lines). In particular, $d(a, a)$ is always $1$.

You want to install radio stations in some cities. However, you can only install stations with the **same positive integer radius** to ensure they work together.

A radio station installed in city $a$ with radius $R$ can cover all cities $b$ where $d(a, b) \le R$. You want every city to be covered by **at least one station**.

There are two charging plans: plan A and plan B. If you install $K$ stations with radius $R$:

- Plan A: Each station costs $1$, and the network has a one-time setup fee of $R$. The total cost is $K + R$.
- Plan B: Each station costs $R$, and the network has a one-time setup fee of $R$. The total cost is $(K + 1)R$.

For plan $P$, find the minimum cost to install stations such that every city is covered. 

## Constraints

- $1 \le N \le 2 \cdot 10^5$
- $P$ is either `A` or `B`.
- $1 \le A_i \lt B_i \le N$
- $(A_i, B_i) \ne (A_j, B_j)$ for all $i \ne j$

### Subtasks

| Subtask | Constraints |
|---------|--------------------------|
| 1 | Every city is connected by at most $2$ different signal lines |
| 2 | $N \le 3000$ |
| 3 | $P$ is always `A` |
| 4 | No additional constraints |

## Input Specification

```
N P
A_1 B_1
A_2 B_2
...
A_{N-1} B_{N-1}
```

## Output Specifications

Output a single line containing the minimum cost.

## Example 1

### Input

```
1 A
```

### Output

```
2
```

### Explanation

The only city needs one station of radius $1$, giving cost $1+1=2$.

## Example 2

### Input

```
9 A
1 2
2 3
3 4
4 5
5 6
6 7
7 8
8 9
```

### Output

```
5
```

### Explanation

Stations at cities $2$, $5$, and $8$ with radius $2$ cover the path for cost $3+2=5$. A cost of at most $4$ could cover at most six cities: two radius-$2$ stations cover at most six, one radius-$3$ station covers at most five, and radius $1$ covers only the station cities.

## Example 3

### Input

```
8 A
1 2
1 3
1 4
4 5
5 6
6 7
6 8
```

### Output

```
4
```

### Explanation

Two radius-$2$ stations at cities $1$ and $6$ cover all cities. A cost below $4$ allows at most two radius-$1$ stations or one radius-$2$ station. Neither covers the tree.

## Example 4

### Input

```
8 B
1 2
1 3
1 4
4 5
5 6
6 7
6 8
```

### Output

```
6
```

### Explanation

On the same tree as Example 3, stations at cities $1$ and $6$ with radius $2$ cost $(2+1)\cdot2=6$. Radius $1$ needs all eight stations, and one radius-$2$ station cannot cover both cities $2$ and $8$. Every radius of at least $3$ costs at least $2\cdot3=6$.
