/*
 * M5 独立校验器的负例测试。
 *
 * 校验器如果永远打印“通过”就等于没写。本程序先用真实的 M1-M4 模块生成一条
 * 正确路线，再故意改坏某个字段，检查 verifyWithM5 能不能逐项查出来。
 *
 * 编译：
 *   gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -D__USE_MINGW_ANSI_STDIO=1 ^
 *       verify_selftest.c graph.c shortest_path.c matching.c euler.c verify.c -o selftest.exe
 * 运行：selftest.exe
 * 退出码：0 表示全部用例符合预期。
 */

#include "euler.h"
#include "graph.h"
#include "matching.h"
#include "shortest_path.h"
#include "verify.h"

#include <stdio.h>
#include <string.h>

#define FLAG_COUNT 13

typedef struct {
    const char *label;
    int expect[FLAG_COUNT];
} Expect;

/* 按顺序打印并比对 13 个标志位：
 * args, matching, closed, length, adjacent, coverage, plan_match,
 * plan_shape, degree, plan_count, cost, m4_cost, ok */
static int runCase(const Graph *g, const ShortestPath *sp,
                   const MatchingResult *match, const EulerResult *er,
                   const Expect *expect)
{
    VerifyResult vr;
    int got[FLAG_COUNT];
    int i;
    int ok = 1;

    if (!verifyWithM5(g, sp, match, er, &vr)) {
        printf("  [%s] verifyWithM5 返回 0（无法展开输入）\n", expect->label);
        return 0;
    }

    got[0] = vr.args_ok;
    got[1] = vr.matching_ok;
    got[2] = vr.closed;
    got[3] = vr.length_ok;
    got[4] = vr.adjacent_ok;
    got[5] = vr.coverage_ok;
    got[6] = vr.plan_match_ok;
    got[7] = vr.plan_shape_ok;
    got[8] = vr.degree_ok;
    got[9] = vr.plan_count_ok;
    got[10] = vr.cost_ok;
    got[11] = vr.m4_cost_ok;
    got[12] = vr.ok;

    for (i = 0; i < FLAG_COUNT; i++) {
        if (got[i] != expect->expect[i]) {
            ok = 0;
        }
    }

    printf("  %-30s ", expect->label);
    for (i = 0; i < FLAG_COUNT; i++) {
        printf("%d", got[i]);
    }
    printf("   %s\n", ok ? "符合预期" : "不符合预期");
    if (!ok) {
        printf("      预期：");
        for (i = 0; i < FLAG_COUNT; i++) {
            printf("%d", expect->expect[i]);
        }
        printf("\n");
    }
    return ok;
}

/* 用真实 M1-M4 模块生成一条正确的 EulerResult。 */
static int prepare(Graph *g, ShortestPath *sp, MatchingResult *match,
                   EulerResult *er, const int edges[][3], int n, int edge_count)
{
    int i;

    initGraph(g);
    g->n = n;
    g->m = edge_count;
    for (i = 0; i < edge_count; i++) {
        addEdge(g, edges[i][0], edges[i][1], edges[i][2]);
    }
    calculateDegrees(g);
    findOddVertices(g);
    calculateTotalWeight(g);

    if (!floydWarshall(g, sp)) {
        return 0;
    }
    if (!solveOddMatching(g, sp, match)) {
        return 0;
    }
    if (!buildAugmentedGraph(g, sp, match, er)) {
        return 0;
    }
    if (!buildEulerTour(g, er)) {
        return 0;
    }
    return 1;
}

int main(void)
{
    /* 三角形 A-B 2、B-C 3、C-A 4：原边总权重 9，无奇度点。 */
    static const int triangle[][3] = {{0, 1, 2}, {1, 2, 3}, {2, 0, 4}};
    /* 正方形四边权重均为 3：原边总权重 12，无奇度点。 */
    static const int square[][3] = {
        {0, 1, 3}, {1, 2, 3}, {2, 3, 3}, {3, 0, 3}};
    /* 链 A-B 2、B-C 3：奇度点为 A、C，追加代价 5，总代价 10。 */
    static const int chain[][3] = {{0, 1, 2}, {1, 2, 3}};

    Graph g;
    ShortestPath sp;
    MatchingResult match;
    EulerResult er;
    EulerResult e2;
    MatchingResult m2;
    int passed = 0;
    int total = 0;

    static const Expect expect_valid_triangle = {
        "正确路线（三角形）", {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}};
    static const Expect expect_valid_chain = {
        "正确路线（链）", {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}};
    static const Expect expect_not_closed = {
        "没回到 A（从 B 出发）", {1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0}};
    static const Expect expect_missing = {
        "漏走街道且代价不符", {1, 1, 1, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0}};
    static const Expect expect_fake_edge = {
        "经过不存在的街道", {1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0}};
    static const Expect expect_twice = {
        "每条街走两遍", {1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 0, 0, 0}};
    static const Expect expect_cost_ok_missing = {
        "代价正确但漏走街道", {1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 0}};
    static const Expect expect_bad_plan_shape = {
        "计划矩阵不对称", {1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 0}};
    static const Expect expect_bad_matching = {
        "M3 的 extra_cost 被改错", {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}};
    static const Expect expect_bad_total_cost = {
        "M4 的 total_cost 被改错", {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0}};

    printf("========== M5 独立校验器负例测试 ==========\n");
    printf("标志位顺序：范围 配对 闭合 长度 邻接 覆盖 重数 形状 度数 计数 代价 M4代价 总判定\n");
    printf("1 = 该项检查通过，0 = 该项被查出问题；最后一位 1 才表示整条路线可交付。\n\n");

    /* ---------- 1. 正确的三角形路线 ---------- */
    if (!prepare(&g, &sp, &match, &er, triangle, 3, 3)) {
        printf("!! 三角形基准用例准备失败\n");
        return 1;
    }
    printf("基准：三角形路线 ");
    {
        int i;
        for (i = 0; i < er.route_len; i++) {
            printf("%c%s", 'A' + er.route[i], i + 1 < er.route_len ? "->" : "\n");
        }
    }
    total++;
    passed += runCase(&g, &sp, &match, &er, &expect_valid_triangle);

    /* ---------- 2. 正确的链式路线 ---------- */
    {
        Graph g2;
        ShortestPath sp2;

        if (!prepare(&g2, &sp2, &m2, &e2, chain, 3, 2)) {
            printf("!! 链式基准用例准备失败\n");
            return 1;
        }
        total++;
        passed += runCase(&g2, &sp2, &m2, &e2, &expect_valid_chain);
    }

    /* ---------- 3. 起点不是 A 的闭合路线（从 B 出发绕一圈回到 B） ---------- */
    if (!prepare(&g, &sp, &match, &er, triangle, 3, 3)) {
        printf("!! 基准用例准备失败\n");
        return 1;
    }
    e2 = er;
    e2.route[0] = 1;
    e2.route[1] = 2;
    e2.route[2] = 0;
    e2.route[3] = 1;
    total++;
    passed += runCase(&g, &sp, &match, &e2, &expect_not_closed);

    /* ---------- 4. 只走了 A->B->A，漏走 B-C、C-A ---------- */
    if (!prepare(&g, &sp, &match, &er, triangle, 3, 3)) {
        printf("!! 基准用例准备失败\n");
        return 1;
    }
    e2 = er;
    e2.route[0] = 0;
    e2.route[1] = 1;
    e2.route[2] = 0;
    e2.route_len = 3;
    total++;
    passed += runCase(&g, &sp, &match, &e2, &expect_missing);

    /* ---------- 5. 正方形中走了不存在的 A-C 街道 ---------- */
    {
        Graph g2;
        ShortestPath sp2;

        if (!prepare(&g2, &sp2, &m2, &e2, square, 4, 4)) {
            printf("!! 正方形基准用例准备失败\n");
            return 1;
        }
        e2.route[0] = 0;
        e2.route[1] = 1;
        e2.route[2] = 2;
        e2.route[3] = 0;
        e2.route_len = 4;
        total++;
        passed += runCase(&g2, &sp2, &m2, &e2, &expect_fake_edge);
    }

    /* ---------- 6. 三角形每条街都走了两遍 ---------- */
    if (!prepare(&g, &sp, &match, &er, triangle, 3, 3)) {
        printf("!! 基准用例准备失败\n");
        return 1;
    }
    e2 = er;
    e2.route[0] = 0;
    e2.route[1] = 1;
    e2.route[2] = 2;
    e2.route[3] = 0;
    e2.route[4] = 1;
    e2.route[5] = 2;
    e2.route[6] = 0;
    e2.route_len = 7;
    e2.planned_traversals = 6;
    e2.total_cost = 18;
    total++;
    passed += runCase(&g, &sp, &match, &e2, &expect_twice);

    /* ---------- 7. 代价恰好正确，但漏走两条街（关键反例） ---------- */
    {
        Graph g2;
        ShortestPath sp2;

        if (!prepare(&g2, &sp2, &m2, &e2, square, 4, 4)) {
            printf("!! 正方形基准用例准备失败\n");
            return 1;
        }
        /* 原图总权重 12；A->B->C->B->A 每段权重 3，代价也正好 12，
         * 但 C-D、D-A 从未经过。 */
        e2.route[0] = 0;
        e2.route[1] = 1;
        e2.route[2] = 2;
        e2.route[3] = 1;
        e2.route[4] = 0;
        e2.route_len = 5;
        e2.total_cost = 12;
        total++;
        passed += runCase(&g2, &sp2, &m2, &e2, &expect_cost_ok_missing);
    }

    /* ---------- 8. 计划矩阵被改成不对称 ---------- */
    if (!prepare(&g, &sp, &match, &er, triangle, 3, 3)) {
        printf("!! 基准用例准备失败\n");
        return 1;
    }
    e2 = er;
    e2.edge_times[0][1]++;
    total++;
    passed += runCase(&g, &sp, &match, &e2, &expect_bad_plan_shape);

    /* ---------- 9. M3 给出的 extra_cost 与最短距离之和不符 ---------- */
    {
        Graph g2;
        ShortestPath sp2;

        if (!prepare(&g2, &sp2, &m2, &e2, chain, 3, 2)) {
            printf("!! 链式基准用例准备失败\n");
            return 1;
        }
        m2.extra_cost = 4; /* 正确值是 dist[A][C] = 5 */
        total++;
        passed += runCase(&g2, &sp2, &m2, &e2, &expect_bad_matching);
    }

    /* ---------- 10. M4 的 total_cost 被改错 ---------- */
    if (!prepare(&g, &sp, &match, &er, triangle, 3, 3)) {
        printf("!! 基准用例准备失败\n");
        return 1;
    }
    e2 = er;
    e2.total_cost = 10;
    total++;
    passed += runCase(&g, &sp, &match, &e2, &expect_bad_total_cost);

    printf("\n负例测试合计：%d / %d 通过\n", passed, total);
    return (passed == total) ? 0 : 1;
}
