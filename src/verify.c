#include "verify.h"

#include <stdio.h>
#include <string.h>

/* ---------- 内部辅助：M3 配对结果的独立核对 ---------- */
static int checkMatching(const Graph *g, const ShortestPath *sp,
                         const MatchingResult *match)
{
    int used[MAXV] = {0};
    long long distance_sum = 0;
    int k;
    int i;

    if (g->odd_count < 0 || g->odd_count > g->n ||
        match->pair_count < 0 || match->pair_count > MAXV / 2 ||
        match->pair_count != g->odd_count / 2) {
        return 0;
    }
    if (match->extra_cost < 0) {
        return 0;
    }

    for (k = 0; k < match->pair_count; k++) {
        int u = match->pairs[k][0];
        int v = match->pairs[k][1];

        if (u < 0 || u >= g->n || v < 0 || v >= g->n || u == v) {
            return 0;
        }
        if ((g->degree[u] % 2) == 0 || (g->degree[v] % 2) == 0) {
            return 0;
        }
        if (used[u] || used[v]) {
            return 0;
        }
        if (sp->dist[u][v] < 0 || sp->dist[u][v] >= SP_INF) {
            return 0;
        }
        used[u] = 1;
        used[v] = 1;
        distance_sum += sp->dist[u][v];
    }

    /* 所有奇度点必须恰好出现一次，不能漏配或多配。 */
    for (i = 0; i < g->odd_count; i++) {
        int u = g->odd[i];

        if (u < 0 || u >= g->n || !used[u]) {
            return 0;
        }
    }

    return distance_sum == (long long)match->extra_cost;
}

int verifyWithM5(const Graph *g, const ShortestPath *sp,
                 const MatchingResult *match, const EulerResult *er,
                 VerifyResult *vr)
{
    int i;
    int j;
    int p;
    int planned_sum = 0;
    int missing = 0;
    int mismatch = 0;
    int bad_segments = 0;

    if (vr == NULL) {
        return 0;
    }
    memset(vr, 0, sizeof(*vr));

    if (g == NULL || sp == NULL || match == NULL || er == NULL) {
        return 0;
    }
    if (g->n < 2 || g->n > MAXV) {
        return 0;
    }

    vr->expected_cost = g->total_weight + match->extra_cost;

    /* ---------- 检查 1：输入范围 ---------- */
    vr->args_ok = 1;
    if (er->route_len < 2 || er->route_len > MAX_ROUTE_VERTICES) {
        vr->args_ok = 0;
    } else {
        for (p = 0; p < er->route_len; p++) {
            if (er->route[p] < 0 || er->route[p] >= g->n) {
                vr->args_ok = 0;
            }
        }
    }
    if (er->planned_traversals < 0) {
        vr->args_ok = 0;
    }

    /* ---------- 检查 2：M3 配对结果 ---------- */
    vr->matching_ok = checkMatching(g, sp, match);

    /* ---------- 检查 8、10：计划矩阵形状与总边数 ---------- */
    vr->plan_shape_ok = 1;
    for (i = 0; i < g->n; i++) {
        for (j = 0; j < g->n; j++) {
            if (i == j && er->edge_times[i][j] != 0) {
                vr->plan_shape_ok = 0;
            }
            if (er->edge_times[i][j] < 0 ||
                er->edge_times[i][j] != er->edge_times[j][i]) {
                vr->plan_shape_ok = 0;
            }
            if ((g->W[i][j] > 0) != (er->edge_times[i][j] > 0)) {
                vr->plan_shape_ok = 0;
            }
            if (g->W[i][j] > 0 && er->edge_times[i][j] < 1) {
                vr->plan_shape_ok = 0;
            }
        }
    }
    for (i = 0; i < g->n; i++) {
        for (j = i + 1; j < g->n; j++) {
            planned_sum += er->edge_times[i][j];
        }
    }
    vr->planned_sum = planned_sum;
    vr->plan_count_ok = (planned_sum > 0 &&
                         planned_sum == er->planned_traversals);

    /* ---------- 检查 3、4、5：路线本身 ---------- */
    if (vr->args_ok) {
        vr->closed = (er->route[0] == 0 &&
                      er->route[er->route_len - 1] == 0);
        vr->length_ok = (er->route_len == er->planned_traversals + 1);

        vr->adjacent_ok = 1;
        for (p = 1; p < er->route_len; p++) {
            int u = er->route[p - 1];
            int v = er->route[p];

            if (u == v || g->W[u][v] <= 0) {
                vr->adjacent_ok = 0;
                bad_segments++;
                continue;
            }
            vr->actual[u][v]++;
            vr->actual[v][u]++;
            vr->segment_cost += g->W[u][v];
        }
    }
    vr->bad_segments = bad_segments;

    /* ---------- 检查 6、7、11：覆盖、计划重数与代价折算 ---------- */
    vr->coverage_ok = 1;
    vr->plan_match_ok = 1;
    for (i = 0; i < g->n; i++) {
        for (j = i + 1; j < g->n; j++) {
            if (g->W[i][j] <= 0) {
                continue;
            }
            if (vr->actual[i][j] == 0) {
                vr->coverage_ok = 0;
                missing++;
            }
            if (vr->actual[i][j] != er->edge_times[i][j]) {
                vr->plan_match_ok = 0;
                mismatch++;
            }
            vr->matrix_cost += vr->actual[i][j] * g->W[i][j];
        }
    }
    vr->missing_edges = missing;
    vr->mismatch_edges = mismatch;

    /* ---------- 检查 9：增广度数 ---------- */
    vr->degree_ok = 1;
    for (i = 0; i < g->n; i++) {
        int degree = 0;

        for (j = 0; j < g->n; j++) {
            degree += er->edge_times[i][j];
        }
        if (degree <= 0 || (degree % 2) != 0) {
            vr->degree_ok = 0;
        }
    }

    /* ---------- 检查 11、12：费用 ---------- */
    vr->cost_ok = (vr->segment_cost == vr->expected_cost &&
                   vr->matrix_cost == vr->expected_cost);
    vr->m4_cost_ok = (er->total_cost == (long long)vr->expected_cost &&
                      er->total_cost == (long long)vr->segment_cost);

    vr->ok = vr->args_ok && vr->matching_ok && vr->closed && vr->length_ok &&
             vr->adjacent_ok && vr->coverage_ok && vr->plan_match_ok &&
             vr->plan_shape_ok && vr->degree_ok && vr->plan_count_ok &&
             vr->cost_ok && vr->m4_cost_ok;

    return 1;
}

void printRouteDetail(const Graph *g, const EulerResult *er)
{
    int cnt[MAXV][MAXV];
    int i;
    int j;
    int p;
    long long accumulated = 0;

    for (i = 0; i < MAXV; i++) {
        for (j = 0; j < MAXV; j++) {
            cnt[i][j] = 0;
        }
    }

    printf("\n【逐段明细】\n");
    printf(" 段   段首 -> 段尾   本段代价   累计代价   标记\n");
    for (p = 1; p < er->route_len; p++) {
        int u = er->route[p - 1];
        int v = er->route[p];
        int w;

        if (u < 0 || u >= g->n || v < 0 || v >= g->n || u == v ||
            g->W[u][v] <= 0) {
            printf("%4d   %c -> %c   （非法路段，不是原街道）\n", p,
                   'A' + (u < 0 || u >= g->n ? 0 : u),
                   'A' + (v < 0 || v >= g->n ? 0 : v));
            continue;
        }
        w = g->W[u][v];
        cnt[u][v]++;
        cnt[v][u]++;
        accumulated += w;
        printf("%4d     %c   ->  %c   %8d  %10ld   ", p, 'A' + u, 'A' + v, w,
               (long)accumulated);
        if (cnt[u][v] == 1) {
            printf("首次经过\n");
        } else {
            printf("第 %d 次（补走）\n", cnt[u][v]);
        }
    }
}

void printVerifyReport(const Graph *g, const MatchingResult *match,
                       const EulerResult *er, const VerifyResult *vr)
{
    int i;
    int j;

    printf("\n========== M5 主控：独立复验与逐段计费 ==========\n");
    printf("路线共 %d 段、%d 个路口；计划经过 %d 段道路。\n",
           er->route_len - 1, er->route_len, er->planned_traversals);

    if (vr->args_ok) {
        printRouteDetail(g, er);
    }

    /* ---------- 覆盖核对表 ---------- */
    printf("\n【街道覆盖与计划重数核对】\n");
    printf("街道    计划重数   实际次数   结论\n");
    for (i = 0; i < g->n; i++) {
        for (j = i + 1; j < g->n; j++) {
            if (g->W[i][j] <= 0) {
                continue;
            }
            printf("%c - %c   %8d   %8d   ", 'A' + i, 'A' + j,
                   er->edge_times[i][j], vr->actual[i][j]);
            if (vr->actual[i][j] == 0) {
                printf("漏走\n");
            } else if (vr->actual[i][j] != er->edge_times[i][j]) {
                printf("与计划不符\n");
            } else {
                printf("一致\n");
            }
        }
    }

    /* ---------- 代价复核 ---------- */
    printf("\n【代价复核（按原始街道权重重新计算）】\n");
    printf("原始街道总权重（M1）        ：%8d\n", g->total_weight);
    printf("最小追加代价（M3）          ：%8d\n", match->extra_cost);
    printf("理论最小总代价              ：%8d\n", vr->expected_cost);
    printf("沿路线逐段重算的代价        ：%8d\n", vr->segment_cost);
    printf("用遍历次数矩阵折算的代价    ：%8d\n", vr->matrix_cost);
    printf("M4 记录的 total_cost        ：%8ld\n", (long)er->total_cost);
    printf("逐段重算与理论值的差值      ：%8d\n",
           vr->segment_cost - vr->expected_cost);

    /* ---------- 十二项检查 ---------- */
    printf("\n【十二项独立检查】\n");
    printf(" 1. 输入指针、n 与数组范围合法        ：%s\n",
           vr->args_ok ? "通过" : "未通过");
    printf(" 2. M3 配对合法且 extra_cost 正确     ：%s\n",
           vr->matching_ok ? "通过" : "未通过");
    printf(" 3. 路线首尾均为邮局 A                ：%s\n",
           vr->closed ? "通过" : "未通过");
    printf(" 4. 路线长度 == 计划经过次数 + 1        ：%s（%d 与 %d + 1）\n",
           vr->length_ok ? "通过" : "未通过", er->route_len,
           er->planned_traversals);
    printf(" 5. 相邻路口不同且都是原街道          ：%s（非法段 %d）\n",
           vr->adjacent_ok ? "通过" : "未通过", vr->bad_segments);
    printf(" 6. 每条街道至少经过一次              ：%s（漏走 %d 条）\n",
           vr->coverage_ok ? "通过" : "未通过", vr->missing_edges);
    printf(" 7. 实际次数 == 计划重数              ：%s（不符 %d 条）\n",
           vr->plan_match_ok ? "通过" : "未通过", vr->mismatch_edges);
    printf(" 8. 计划矩阵对称、对角为 0、仅原边非 0：%s\n",
           vr->plan_shape_ok ? "通过" : "未通过");
    printf(" 9. 增广度数全部为正偶数              ：%s\n",
           vr->degree_ok ? "通过" : "未通过");
    printf("10. planned_traversals == 上三角之和   ：%s（%d 与 %d）\n",
           vr->plan_count_ok ? "通过" : "未通过", er->planned_traversals,
           vr->planned_sum);
    printf("11. 重算总代价 == 理论最小总代价      ：%s\n",
           vr->cost_ok ? "通过" : "未通过");
    printf("12. M4 的 total_cost 与重算值一致     ：%s\n",
           vr->m4_cost_ok ? "通过" : "未通过");

    if (vr->ok) {
        printf("\n结论：十二项独立检查全部通过。该路线是合法的欧拉回路，"
               "覆盖全部 %d 条街道，总代价 %d，与理论最小值 %d 一致。\n",
               g->m, vr->segment_cost, vr->expected_cost);
    } else {
        printf("\n结论：独立复验未通过，路线不可交付，请按上面未通过的项定位问题。\n");
    }
    printf("================================================\n");
}
