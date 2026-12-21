#ifndef SHORTEST_PATH_H
#define SHORTEST_PATH_H

#include "graph.h"

#define SP_INF 1000000000

typedef struct {
    int dist[MAXV][MAXV];  /* dist[i][j]：i 到 j 的最短距离 */
    int next[MAXV][MAXV];  /* next[i][j]：i 到 j 最短路径的下一跳 */
} ShortestPath;

int initShortestPath(const Graph *g, ShortestPath *sp);
int floydWarshall(const Graph *g, ShortestPath *sp);
int restorePath(const ShortestPath *sp, int n, int start, int end,
                int path[MAXV], int *pathLen);
int printOddPairPaths(const Graph *g, const ShortestPath *sp);

#endif
