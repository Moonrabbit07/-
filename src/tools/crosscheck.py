# -*- coding: utf-8 -*-
"""独立交叉核验：不调用任何 C 代码，用纯 Python 重算一遍答案。

用途：M5 的“独立复验”本身也可能写错，所以再用一份完全不同的实现对照：
1. 用 Dijkstra 求全源最短路（C 里用的是 Floyd）；
2. 暴力枚举全部完美配对，求最小追加代价（C 里用的是回溯）；
3. 读取 C 程序打印的路线，逐段核对是否都是真实街道、是否覆盖全部街道、
   总代价是否等于 原边总权重 + 最小追加代价。
"""
import re
import sys
from heapq import heappush, heappop


def load(path):
    with open(path, encoding="utf-8") as f:
        tokens = f.read().split()
    n, m = int(tokens[0]), int(tokens[1])
    edges = []
    idx = 2
    for _ in range(m):
        u = ord(tokens[idx].upper()) - ord("A")
        v = ord(tokens[idx + 1].upper()) - ord("A")
        w = int(tokens[idx + 2])
        idx += 3
        edges.append((u, v, w))
    return n, edges


def build_adj(n, edges):
    adj = [[] for _ in range(n)]
    for u, v, w in edges:
        adj[u].append((v, w))
        adj[v].append((u, w))
    return adj


def dijkstra(adj, src):
    dist = {src: 0}
    pq = [(0, src)]
    while pq:
        d, u = heappop(pq)
        if d > dist.get(u, 1 << 30):
            continue
        for v, w in adj[u]:
            nd = d + w
            if nd < dist.get(v, 1 << 30):
                dist[v] = nd
                heappush(pq, (nd, v))
    return dist


def all_pairs(n, edges):
    adj = build_adj(n, edges)
    return [dijkstra(adj, i) for i in range(n)]


def matchings(items):
    """枚举 items 的全部完美配对。"""
    if not items:
        yield []
        return
    first = items[0]
    for i in range(1, len(items)):
        rest = items[1:i] + items[i + 1:]
        for m in matchings(rest):
            yield [(first, items[i])] + m


def main():
    n, edges = load(sys.argv[1])
    output_path = sys.argv[2]
    dist = all_pairs(n, edges)

    degree = [0] * n
    for u, v, _ in edges:
        degree[u] += 1
        degree[v] += 1
    odd = [i for i in range(n) if degree[i] % 2 == 1]
    total = sum(w for _, _, w in edges)

    print(f"路口 {n} 个，街道 {len(edges)} 条")
    print(f"度数：{' '.join(f'{chr(65 + i)}={degree[i]}' for i in range(n))}")
    print(f"奇度点：{'、'.join(chr(65 + i) for i in odd) or '无'}，共 {len(odd)} 个")
    print(f"原始街道总权重：{total}")

    best = None
    best_pairing = None
    count = 0
    for m in matchings(odd):
        count += 1
        cost = sum(dist[a][b] for a, b in m)
        if best is None or cost < best:
            best = cost
            best_pairing = m
    print(f"完整配对方案数：{count}")
    print(f"最小追加代价：{best}")
    print("最优配对：" + ("，".join(
        f"{chr(65 + a)}-{chr(65 + b)}({dist[a][b]})" for a, b in best_pairing) or "空"))
    print(f"理论最小总代价：{total + best}")

    with open(output_path, encoding="utf-8") as f:
        text = f.read()

    m = re.search(r"完整路线（共\s*\d+\s*个顶点）：\s*\n([^\n]+)", text)
    if not m:
        print("!! 没有找到 M4 打印的路线行")
        return 1
    seq = [ord(c) - 65 for c in re.findall(r"[A-Z]", m.group(1))]

    edge_map = {(min(u, v), max(u, v)): w for u, v, w in edges}
    cnt = {}
    cost = 0
    ok = True
    if seq[0] != 0 or seq[-1] != 0:
        print("!! 首尾不是 A")
        ok = False
    for a, b in zip(seq, seq[1:]):
        key = (min(a, b), max(a, b))
        if key not in edge_map:
            print(f"!! 路线中出现不存在的街道 {chr(65 + a)}-{chr(65 + b)}")
            ok = False
        else:
            cost += edge_map[key]
        cnt[key] = cnt.get(key, 0) + 1

    missing = [k for k in edge_map if k not in cnt]
    print(f"路线段数：{len(seq) - 1}，顶点数：{len(seq)}")
    print(f"路线总代价：{cost}")
    print(f"未覆盖街道：{[f'{chr(65 + a)}-{chr(65 + b)}' for a, b in missing] or '无'}")
    print("经过次数：" + " ".join(
        f"{chr(65 + a)}-{chr(65 + b)}:{cnt[(a, b)]}" for a, b in sorted(edge_map)))

    ok = ok and not missing and cost == total + best and seq[-1] == 0
    print("独立核验结论：" + ("通过" if ok else "未通过"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
