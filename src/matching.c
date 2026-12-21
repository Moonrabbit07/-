#include "matching.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const Graph *graph;
    const ShortestPath *sp;
    MatchingResult *result;
    int used[MAXV];
    int current[MAXV / 2][2];
    long long best_cost;
} SearchContext;

/* 固定第一个尚未配对的奇度点，再与其余未配对点逐一尝试。 */
static void enumerateMatchings(SearchContext *ctx, int depth, long long cost)
{
    int a;
    int b;
    const Graph *g = ctx->graph;
    MatchingResult *out = ctx->result;

    out->search_nodes++;
    a = 0;
    while (a < g->odd_count && ctx->used[a]) {
        a++;
    }

    if (a == g->odd_count) {
        int k;
        out->complete_matchings++;
        if (cost < ctx->best_cost) {
            ctx->best_cost = cost;
            out->extra_cost = (int)cost;
            for (k = 0; k < depth; k++) {
                out->pairs[k][0] = ctx->current[k][0];
                out->pairs[k][1] = ctx->current[k][1];
            }
        }
        return;
    }

    ctx->used[a] = 1;
    for (b = a + 1; b < g->odd_count; b++) {
        if (!ctx->used[b]) {
            int u = g->odd[a];
            int v = g->odd[b];
            ctx->used[b] = 1;
            ctx->current[depth][0] = u;
            ctx->current[depth][1] = v;
            enumerateMatchings(ctx, depth + 1, cost + ctx->sp->dist[u][v]);
            ctx->used[b] = 0;         /* 回溯：恢复现场，尝试另一个搭档。 */
        }
    }
    ctx->used[a] = 0;
}

static int validateInput(const Graph *g, const ShortestPath *sp)
{
    int i;
    int j;
    int expected = 0;
    int seen[MAXV] = {0};

    if (g == NULL || sp == NULL || g->n < 2 || g->n > MAXV ||
        g->odd_count < 0 || g->odd_count > g->n ||
        (g->odd_count & 1) != 0) {
        return 0;
    }

    for (i = 0; i < g->n; i++) {
        if ((g->degree[i] & 1) != 0) {
            expected++;
        }
    }
    if (expected != g->odd_count) {
        return 0;
    }

    for (i = 0; i < g->odd_count; i++) {
        int u = g->odd[i];
        if (u < 0 || u >= g->n || seen[u] || (g->degree[u] & 1) == 0) {
            return 0;
        }
        seen[u] = 1;
        if (sp->dist[u][u] != 0) {
            return 0;
        }
        for (j = 0; j < i; j++) {
            int v = g->odd[j];
            if (sp->dist[u][v] < 0 || sp->dist[u][v] >= SP_INF ||
                sp->dist[v][u] != sp->dist[u][v]) {
                return 0;
            }
        }
    }
    return 1;
}

int solveOddMatching(const Graph *g, const ShortestPath *sp,
                     MatchingResult *result)
{
    SearchContext ctx;
    if (result == NULL || !validateInput(g, sp)) {
        return 0;
    }

    memset(result, 0, sizeof(*result));
    memset(&ctx, 0, sizeof(ctx));
    ctx.graph = g;
    ctx.sp = sp;
    ctx.result = result;
    ctx.best_cost = LLONG_MAX;
    result->pair_count = g->odd_count / 2;

    enumerateMatchings(&ctx, 0, 0);

    if (result->complete_matchings == 0 || ctx.best_cost > INT_MAX ||
        result->extra_cost != ctx.best_cost) {
        return 0;
    }
    return verifyMatchingResult(g, sp, result);
}

int verifyMatchingResult(const Graph *g, const ShortestPath *sp,
                         const MatchingResult *result)
{
    int seen[MAXV] = {0};
    int odd_membership[MAXV] = {0};
    int i;
    long long cost = 0;

    if (result == NULL || !validateInput(g, sp) ||
        result->pair_count != g->odd_count / 2) {
        return 0;
    }

    for (i = 0; i < g->odd_count; i++) {
        odd_membership[g->odd[i]] = 1;
    }
    for (i = 0; i < result->pair_count; i++) {
        int u = result->pairs[i][0];
        int v = result->pairs[i][1];
        if (u < 0 || v < 0 || u >= g->n || v >= g->n ||
            u == v || !odd_membership[u] || !odd_membership[v] ||
            seen[u] || seen[v]) {
            return 0;
        }
        seen[u] = 1;
        seen[v] = 1;
        cost += sp->dist[u][v];
    }
    for (i = 0; i < g->odd_count; i++) {
        if (!seen[g->odd[i]]) {
            return 0;
        }
    }
    return cost == result->extra_cost;
}

int printMatchingResult(const Graph *g, const ShortestPath *sp,
                        const MatchingResult *result)
{
    int i;
    long long total = 0;
    if (!verifyMatchingResult(g, sp, result)) {
        fprintf(stderr, "M3 错误：配对结果不合法，不能继续。\n");
        return 0;
    }

    printf("\n========== M3 最优奇度点配对 ==========\n");
    printf("奇度点数量：%d\n", g->odd_count);
    printf("完整配对方案枚举数：%" PRIu64 "\n", result->complete_matchings);
    printf("回溯搜索节点数：%" PRIu64 "\n", result->search_nodes);

    if (result->pair_count == 0) {
        printf("原图没有奇度点，空配对的追加代价为 0。\n");
    }

    for (i = 0; i < result->pair_count; i++) {
        int path[MAXV];
        int path_len = 0;
        int j;
        int u = result->pairs[i][0];
        int v = result->pairs[i][1];
        long long path_cost = 0;

        if (!restorePath(sp, g->n, u, v, path, &path_len) || path_len < 2) {
            fprintf(stderr, "M3 错误：%c-%c 无法还原真实路径。\n", 'A'+u, 'A'+v);
            return 0;
        }
        for (j = 1; j < path_len; j++) {
            int x = path[j-1];
            int y = path[j];
            if (g->W[x][y] <= 0) {
                fprintf(stderr, "M3 错误：最优配对使用了不存在的原始街道。\n");
                return 0;
            }
            path_cost += g->W[x][y];
        }
        if (path_cost != sp->dist[u][v]) {
            fprintf(stderr, "M3 错误：所还原路径的权重与 dist 不一致。\n");
            return 0;
        }
        total += path_cost;
        printf("M3 配对 %d: %c-%c | 追加代价：%lld | 路径：",
               i+1, 'A'+u, 'A'+v, path_cost);
        for (j = 0; j < path_len; j++) {
            printf("%c", 'A' + path[j]);
            if (j+1 < path_len) {
                printf(" -> ");
            }
        }
        printf("\n");
    }

    if (total != result->extra_cost) {
        fprintf(stderr, "M3 错误：最优配对总追加代价不一致。\n");
        return 0;
    }
    printf("最小追加代价：%d\n", result->extra_cost);
    printf("原始街道总权重：%d\n", g->total_weight);
    printf("理论最小总代价：%lld\n", (long long)g->total_weight + total);
    printf("备注：此时仅得到最优配对，尚未生成欧拉回路。\n");
    printf("======================================\n");
    return 1;
}
