#include "graph.h"
 
#include <ctype.h>
#include <stdio.h>
#include <string.h>
 
void initGraph(Graph *g) {
    int i;
    int j;
 
    g->n = 0;
    g->m = 0;
    g->odd_count = 0;
    g->total_weight = 0;
 
    for (i = 0; i < MAXV; i++) {
        g->degree[i] = 0;
        g->odd[i] = 0;
        for (j = 0; j < MAXV; j++) {
            g->W[i][j] = 0;
        }
    }
}
 
void addEdge(Graph *g, int u, int v, int weight) {
    /* 同一条无向边必须对称写入两个位置。 */
    g->W[u][v] = weight;
    g->W[v][u] = weight;
}
 
static int parseVertex(const char *token, int n) {
    char c;
 
    if (strlen(token) != 1) {
        return -1;
    }
 
    c = (char)toupper((unsigned char)token[0]);
    if (c < 'A' || c >= 'A' + n) {
        return -1;
    }
 
    return c - 'A';
}
 
int readGraph(Graph *g) {
    int n;
    int m;
    int maxEdges;
    int i;
 
    printf("请输入路口数 n 和街道数 m（例如 12 16）: ");
    if (scanf("%d%d", &n, &m) != 2) {
        fprintf(stderr, "输入错误：n 和 m 必须是整数。\n");
        return 0;
    }
 
    if (n < 2 || n > MAXV) {
        fprintf(stderr, "输入错误：路口数 n 必须在 2 到 %d 之间。\n", MAXV);
        return 0;
    }
 
    maxEdges = n * (n - 1) / 2;
    if (m < 1 || m > maxEdges) {
        fprintf(stderr, "输入错误：街道数 m 必须在 1 到 %d 之间。\n", maxEdges);
        return 0;
    }
 
    g->n = n;
    g->m = m;
 
    for (i = 0; i < m; i++) {
        char uToken[32];
        char vToken[32];
        int weight;
        int u;
        int v;
 
        printf("请输入第 %d 条街道（例如 A B 5）: ", i + 1);
        if (scanf("%31s%31s%d", uToken, vToken, &weight) != 3) {
            fprintf(stderr, "输入错误：第 %d 条街道格式不正确。\n", i + 1);
            return 0;
        }
 
        u = parseVertex(uToken, n);
        v = parseVertex(vToken, n);
        if (u < 0 || v < 0) {
            fprintf(stderr,
                    "输入错误：第 %d 条街道端点必须是 A 到 %c 之间的单个字母。\n",
                    i + 1, 'A' + n - 1);
            return 0;
        }
 
        if (u == v) {
            fprintf(stderr, "输入错误：第 %d 条街道是自环（%s-%s）。\n",
                    i + 1, uToken, vToken);
            return 0;
        }
 
        if (weight < 1 || weight > 1000) {
            fprintf(stderr, "输入错误：第 %d 条街道权重必须在 1 到 1000 之间。\n",
                    i + 1);
            return 0;
        }
 
        if (g->W[u][v] != 0) {
            fprintf(stderr,
                    "输入错误：第 %d 条街道是重复无向边（%c-%c 已存在）。\n",
                    i + 1, 'A' + u, 'A' + v);
            return 0;
        }
 
        addEdge(g, u, v, weight);
    }
 
    return 1;
}
 
void dfs(const Graph *g, int v, int visited[MAXV]) {
    int j;
 
    visited[v] = 1;
    for (j = 0; j < g->n; j++) {
        if (g->W[v][j] != 0 && !visited[j]) {
            dfs(g, j, visited);
        }
    }
}
 
int checkConnected(const Graph *g) {
    int visited[MAXV] = {0};
    int i;
 
    /* 邮局固定在 A，即数组下标 0。 */
    dfs(g, 0, visited);
    for (i = 0; i < g->n; i++) {
        if (!visited[i]) {
            return 0;
        }
    }
 
    return 1;
}
 
void calculateDegrees(Graph *g) {
    int i;
    int j;
 
    for (i = 0; i < g->n; i++) {
        g->degree[i] = 0;
        for (j = 0; j < g->n; j++) {
            if (g->W[i][j] != 0) {
                g->degree[i]++;
            }
        }
    }
}
 
void findOddVertices(Graph *g) {
    int i;
 
    g->odd_count = 0;
    for (i = 0; i < g->n; i++) {
        if (g->degree[i] % 2 != 0) {
            g->odd[g->odd_count++] = i;
        }
    }
}
 
void calculateTotalWeight(Graph *g) {
    int i;
    int j;
 
    g->total_weight = 0;
    for (i = 0; i < g->n; i++) {
        for (j = i + 1; j < g->n; j++) {
            g->total_weight += g->W[i][j];
        }
    }
}
 
int checkSymmetry(const Graph *g) {
    int i;
    int j;
 
    for (i = 0; i < g->n; i++) {
        for (j = i + 1; j < g->n; j++) {
            if (g->W[i][j] != g->W[j][i]) {
                return 0;
            }
        }
    }
 
    return 1;
}
 
int checkDegreeSum(const Graph *g) {
    int sum = 0;
    int i;
 
    for (i = 0; i < g->n; i++) {
        sum += g->degree[i];
    }
 
    return sum == 2 * g->m;
}
 
void printGraph(const Graph *g, int connected) {
    int i;
    int j;
    int degreeSum = 0;
 
    printf("\n========== M1 建图与奇度点统计结果 ==========\n");
    printf("路口数量 n = %d，街道数量 m = %d\n", g->n, g->m);
 
    printf("\n邻接矩阵（0 表示无直接街道）：\n     ");
    for (j = 0; j < g->n; j++) {
        printf("%4c", 'A' + j);
    }
    printf("\n");
 
    for (i = 0; i < g->n; i++) {
        printf("%4c ", 'A' + i);
        for (j = 0; j < g->n; j++) {
            printf("%4d", g->W[i][j]);
        }
        printf("\n");
    }
 
    printf("\n连通性：%s\n", connected ? "连通（从邮局 A 可到达所有路口）"
                                       : "不连通（本次图数据不满足项目要求）");
 
    printf("\n各路口度数：\n");
    for (i = 0; i < g->n; i++) {
        printf("%c:%d%s", 'A' + i, g->degree[i],
               (i == g->n - 1) ? "\n" : "  ");
        degreeSum += g->degree[i];
    }
 
    printf("\n奇度点列表：");
    if (g->odd_count == 0) {
        printf("无");
    } else {
        for (i = 0; i < g->odd_count; i++) {
            printf("%c%s", 'A' + g->odd[i],
                   (i == g->odd_count - 1) ? "" : "、");
        }
    }
    printf("\n奇度点数量：%d\n", g->odd_count);
    printf("原始街道总权重：%d\n", g->total_weight);
 
    printf("\n内部检查结果：\n");
    printf("1. 邻接矩阵对称：%s\n", checkSymmetry(g) ? "通过" : "未通过");
    printf("2. 度数总和 = %d，2m = %d：%s\n", degreeSum, 2 * g->m,
           checkDegreeSum(g) ? "通过" : "未通过");
    printf("3. 奇度点数量为偶数：%s\n",
           g->odd_count % 2 == 0 ? "通过" : "未通过");
    printf("4. 图连通：%s\n", connected ? "通过" : "未通过");
    printf("==============================================\n");
}
