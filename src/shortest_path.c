#include "shortest_path.h"

#include <stdio.h>

int initShortestPath(const Graph *g, ShortestPath *sp)
{
    int i;
    int j;

    if (g == NULL || sp == NULL || g->n < 1 || g->n > MAXV) {
        return 0;
    }

    /* M1 输出无自环、无向、正权图；此处再次检查矩阵基本性质。 */
    for (i = 0; i < g->n; i++) {
        if (g->W[i][i] != 0) {
            return 0;
        }
        for (j = 0; j < g->n; j++) {
            if (g->W[i][j] < 0 || g->W[i][j] != g->W[j][i]) {
                return 0;
            }
        }
    }

    for (i = 0; i < g->n; i++) {
        for (j = 0; j < g->n; j++) {
            if (i == j) {
                sp->dist[i][j] = 0;
                sp->next[i][j] = i;
            } else if (g->W[i][j] > 0) {
                sp->dist[i][j] = g->W[i][j];
                sp->next[i][j] = j;
            } else {
                sp->dist[i][j] = SP_INF;
                sp->next[i][j] = -1;
            }
        }
    }

    return 1;
}

int floydWarshall(const Graph *g, ShortestPath *sp)
{
    int k;
    int i;
    int j;

    if (!initShortestPath(g, sp)) {
        return 0;
    }

    /* k 必须放在最外层，逐步允许更多顶点作为中转点。 */
    for (k = 0; k < g->n; k++) {
        for (i = 0; i < g->n; i++) {
            for (j = 0; j < g->n; j++) {
                long long candidate;

                if (sp->dist[i][k] == SP_INF ||
                    sp->dist[k][j] == SP_INF) {
                    continue;
                }

                candidate = (long long)sp->dist[i][k] + sp->dist[k][j];
                if (candidate < sp->dist[i][j]) {
                    sp->dist[i][j] = (int)candidate;
                    sp->next[i][j] = sp->next[i][k];
                }
            }
        }
    }

    return 1;
}

int restorePath(const ShortestPath *sp, int n, int start, int end,
                int path[MAXV], int *pathLen)
{
    int current;

    if (pathLen == NULL) {
        return 0;
    }
    *pathLen = 0;

    if (sp == NULL || path == NULL || n < 1 || n > MAXV ||
        start < 0 || start >= n || end < 0 || end >= n) {
        return 0;
    }

    if (sp->next[start][end] == -1) {
        return 0;
    }

    current = start;
    path[(*pathLen)++] = current;

    while (current != end) {
        int nextVertex = sp->next[current][end];

        if (nextVertex < 0 || nextVertex >= n || *pathLen >= n) {
            *pathLen = 0;
            return 0;
        }

        current = nextVertex;
        path[(*pathLen)++] = current;
    }

    return 1;
}

int printOddPairPaths(const Graph *g, const ShortestPath *sp)
{
    int a;
    int b;

    if (g == NULL || sp == NULL || g->n < 1 || g->n > MAXV ||
        g->odd_count < 0 || g->odd_count > g->n ||
        g->odd_count % 2 != 0) {
        fprintf(stderr, "M2 错误：奇度点数量或最短路径数据无效。\n");
        return 0;
    }

    /* 检查 odd 数组中的顶点编号合法且没有重复。 */
    for (a = 0; a < g->odd_count; a++) {
        if (g->odd[a] < 0 || g->odd[a] >= g->n) {
            fprintf(stderr, "M2 错误：奇度点编号越界。\n");
            return 0;
        }
        for (b = a + 1; b < g->odd_count; b++) {
            if (g->odd[a] == g->odd[b]) {
                fprintf(stderr, "M2 错误：奇度点数组存在重复编号。\n");
                return 0;
            }
        }
    }

    printf("\n========== M2 奇度点两两最短路径 ==========\n");
    printf("奇度点数量：%d\n", g->odd_count);

    if (g->odd_count == 0) {
        printf("原图没有奇度点，无需补走路径。\n");
        printf("============================================\n");
        return 1;
    }

    printf("不同奇度点对数量：%d\n",
           g->odd_count * (g->odd_count - 1) / 2);

    for (a = 0; a < g->odd_count; a++) {
        for (b = a + 1; b < g->odd_count; b++) {
            int u = g->odd[a];
            int v = g->odd[b];
            int path[MAXV];
            int pathLen = 0;
            int p;
            long long pathCost = 0;

            if (sp->dist[u][v] == SP_INF || sp->dist[u][v] < 0 ||
                !restorePath(sp, g->n, u, v, path, &pathLen)) {
                fprintf(stderr, "M2 错误：%c-%c 路径不存在或还原失败。\n",
                        'A' + u, 'A' + v);
                return 0;
            }

            /* 输出前再核验路径中的每一段都是真实原边，且权重和等于 dist。 */
            for (p = 1; p < pathLen; p++) {
                int x = path[p - 1];
                int y = path[p];
                if (g->W[x][y] <= 0) {
                    fprintf(stderr, "M2 错误：路径中出现不存在的街道。\n");
                    return 0;
                }
                pathCost += g->W[x][y];
            }
            if (pathCost != sp->dist[u][v]) {
                fprintf(stderr, "M2 错误：路径权重与最短距离不一致。\n");
                return 0;
            }

            printf("%c-%c | 最短距离：%d | 路径：",
                   'A' + u, 'A' + v, sp->dist[u][v]);
            for (p = 0; p < pathLen; p++) {
                printf("%c", 'A' + path[p]);
                if (p < pathLen - 1) {
                    printf(" -> ");
                }
            }
            printf("\n");
        }
    }

    printf("============================================\n");
    return 1;
}
