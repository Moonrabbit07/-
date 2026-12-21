#include "euler.h"

#include <stdio.h>
#include <string.h>

/* 检查原始图和增广矩阵的基本性质，不消耗 edge_times。 */
static int validateAugmentedPlan(const Graph *g, const EulerResult *er)
{
    int i;
    int j;
    int traversals = 0;
    int original_edges = 0;

    if (g == NULL || er == NULL || g->n < 2 || g->n > MAXV) {
        return 0;
    }

    for (i = 0; i < g->n; i++) {
        int degree = 0;

        if (g->W[i][i] != 0 || er->edge_times[i][i] != 0) {
            return 0;
        }
        for (j = 0; j < g->n; j++) {
            if (g->W[i][j] < 0 || g->W[i][j] != g->W[j][i] ||
                er->edge_times[i][j] < 0 ||
                er->edge_times[i][j] != er->edge_times[j][i]) {
                return 0;
            }
            if ((g->W[i][j] > 0) != (er->edge_times[i][j] > 0)) {
                return 0;
            }
            degree += er->edge_times[i][j];
        }
        if (degree == 0 || degree % 2 != 0) {
            return 0;
        }
    }

    for (i = 0; i < g->n; i++) {
        for (j = i + 1; j < g->n; j++) {
            if (g->W[i][j] > 0) {
                original_edges++;
                if (er->edge_times[i][j] < 1) {
                    return 0;
                }
            }
            traversals += er->edge_times[i][j];
        }
    }

    return original_edges == g->m && traversals == er->planned_traversals &&
           traversals > 0 && traversals < MAX_ROUTE_VERTICES;
}

int buildAugmentedGraph(const Graph *g, const ShortestPath *sp,
                        const MatchingResult *match, EulerResult *er)
{
    int i;
    int j;
    int k;
    int original_edges = 0;
    int original_weight = 0;

    if (er == NULL) {
        return 0;
    }
    memset(er, 0, sizeof(*er));

    /* M3 的校验同时检查奇度点、配对合法性和最短距离。 */
    if (g == NULL || sp == NULL || match == NULL ||
        !verifyMatchingResult(g, sp, match)) {
        return 0;
    }

    /* 原图每条无向道路先计划经过一次，原始 W 始终只读。 */
    for (i = 0; i < g->n; i++) {
        if (g->W[i][i] != 0) {
            return 0;
        }
        for (j = 0; j < g->n; j++) {
            if (g->W[i][j] < 0 || g->W[i][j] != g->W[j][i]) {
                return 0;
            }
            if (g->W[i][j] > 0) {
                er->edge_times[i][j] = 1;
            }
        }
    }

    /* 配对点之间不能新增虚拟直边，必须复制 restorePath 的每一段原边。 */
    for (k = 0; k < match->pair_count; k++) {
        int path[MAXV];
        int path_len = 0;
        int u = match->pairs[k][0];
        int v = match->pairs[k][1];

        if (!restorePath(sp, g->n, u, v, path, &path_len) ||
            path_len < 2 || path_len > g->n) {
            return 0;
        }
        for (i = 1; i < path_len; i++) {
            int x = path[i - 1];
            int y = path[i];

            if (x < 0 || x >= g->n || y < 0 || y >= g->n ||
                x == y || g->W[x][y] <= 0) {
                return 0;
            }
            er->edge_times[x][y]++;
            er->edge_times[y][x]++;
        }
    }

    for (i = 0; i < g->n; i++) {
        for (j = i + 1; j < g->n; j++) {
            if (g->W[i][j] > 0) {
                original_edges++;
                original_weight += g->W[i][j];
            }
            er->planned_traversals += er->edge_times[i][j];
        }
    }

    if (original_edges != g->m || original_weight != g->total_weight ||
        er->planned_traversals <= 0 ||
        er->planned_traversals >= MAX_ROUTE_VERTICES ||
        !validateAugmentedPlan(g, er)) {
        return 0;
    }
    return 1;
}

int buildEulerTour(const Graph *g, EulerResult *er)
{
    int remaining[MAXV][MAXV];
    int stack[MAX_ROUTE_VERTICES];
    int reverse_route[MAX_ROUTE_VERTICES];
    int stack_len = 0;
    int reverse_len = 0;
    int i;
    int j;

    if (er == NULL) {
        return 0;
    }
    er->route_len = 0;
    er->total_cost = 0;
    if (!validateAugmentedPlan(g, er)) {
        return 0;
    }
    memcpy(remaining, er->edge_times, sizeof(remaining));

    stack[stack_len++] = 0; /* 邮局固定为 A（下标 0）。 */
    while (stack_len > 0) {
        int current = stack[stack_len - 1];
        int next = -1;

        for (j = 0; j < g->n; j++) {
            if (remaining[current][j] > 0) {
                next = j;
                break;
            }
        }

        if (next >= 0) {
            if (stack_len >= MAX_ROUTE_VERTICES) {
                return 0;
            }
            remaining[current][next]--;
            remaining[next][current]--;
            stack[stack_len++] = next;
        } else {
            if (reverse_len >= MAX_ROUTE_VERTICES) {
                return 0;
            }
            reverse_route[reverse_len++] = current;
            stack_len--;
        }
    }

    for (i = 0; i < g->n; i++) {
        for (j = 0; j < g->n; j++) {
            if (remaining[i][j] != 0) {
                return 0;
            }
        }
    }
    if (reverse_len != er->planned_traversals + 1) {
        return 0;
    }

    for (i = 0; i < reverse_len; i++) {
        er->route[i] = reverse_route[reverse_len - 1 - i];
    }
    er->route_len = reverse_len;

    /* 费用来自实际路线的每一段原边，不直接采用 M3 的理论值。 */
    for (i = 1; i < er->route_len; i++) {
        int u = er->route[i - 1];
        int v = er->route[i];

        if (u < 0 || u >= g->n || v < 0 || v >= g->n ||
            g->W[u][v] <= 0) {
            er->route_len = 0;
            er->total_cost = 0;
            return 0;
        }
        er->total_cost += g->W[u][v];
    }
    return 1;
}

int verifyEulerTour(const Graph *g, const MatchingResult *match,
                    const EulerResult *er)
{
    int actual[MAXV][MAXV] = {{0}};
    long long cost = 0;
    long long expected_cost;
    int i;
    int j;

    if (g == NULL || match == NULL || er == NULL ||
        match->pair_count < 0 || match->pair_count > MAXV / 2 ||
        match->extra_cost < 0 || !validateAugmentedPlan(g, er) ||
        er->route_len != er->planned_traversals + 1 ||
        er->route_len < 2 || er->route_len > MAX_ROUTE_VERTICES ||
        er->route[0] != 0 || er->route[er->route_len - 1] != 0) {
        return 0;
    }

    /* 独立按 route 统计无向边次数并复算真实费用。 */
    for (i = 1; i < er->route_len; i++) {
        int u = er->route[i - 1];
        int v = er->route[i];

        if (u < 0 || u >= g->n || v < 0 || v >= g->n ||
            u == v || g->W[u][v] <= 0) {
            return 0;
        }
        actual[u][v]++;
        actual[v][u]++;
        cost += g->W[u][v];
    }

    for (i = 0; i < g->n; i++) {
        for (j = 0; j < g->n; j++) {
            if (actual[i][j] != er->edge_times[i][j]) {
                return 0;
            }
        }
    }

    expected_cost = (long long)g->total_weight + match->extra_cost;
    return cost == er->total_cost && cost == expected_cost;
}

void printEulerTour(const Graph *g, const EulerResult *er)
{
    int i;
    int j;

    if (g == NULL || er == NULL || er->route_len <= 0) {
        puts("M4 输出失败：欧拉结果为空。");
        return;
    }

    printf("\n========== M4 增广矩阵与欧拉回路 ==========\n");
    printf("增广边重数矩阵（计划经过次数）：\n     ");
    for (j = 0; j < g->n; j++) {
        printf("%4c", 'A' + j);
    }
    printf("\n");
    for (i = 0; i < g->n; i++) {
        printf("%4c ", 'A' + i);
        for (j = 0; j < g->n; j++) {
            printf("%4d", er->edge_times[i][j]);
        }
        printf("\n");
    }

    printf("\n增广度数：\n");
    for (i = 0; i < g->n; i++) {
        int degree = 0;
        for (j = 0; j < g->n; j++) {
            degree += er->edge_times[i][j];
        }
        printf("%c:%d（%s）%s", 'A' + i, degree,
               degree % 2 == 0 ? "偶度" : "奇度",
               i == g->n - 1 ? "\n" : "  ");
    }

    printf("计划经过总边次数：%d\n", er->planned_traversals);
    printf("完整路线（共 %d 个顶点）：\n", er->route_len);
    for (i = 0; i < er->route_len; i++) {
        printf("%c%s", 'A' + er->route[i],
               i == er->route_len - 1 ? "\n" : " -> ");
    }
    printf("按实际路线逐段复算的总代价：%lld\n", er->total_cost);
    printf("===========================================\n");
}
