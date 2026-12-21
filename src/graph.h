#ifndef GRAPH_H
#define GRAPH_H
 
#define MAXV 16
 
typedef struct {
    int n;                    /* 路口数量 */
    int m;                    /* 街道数量 */
    int W[MAXV][MAXV];        /* 邻接矩阵，0 表示无直接街道 */
    int degree[MAXV];         /* 各路口度数 */
    int odd[MAXV];            /* 奇度点下标 */
    int odd_count;            /* 奇度点数量 */
    int total_weight;         /* 原始街道总权重 */
} Graph;
 
void initGraph(Graph *g);
int readGraph(Graph *g);
void addEdge(Graph *g, int u, int v, int weight);
void dfs(const Graph *g, int v, int visited[MAXV]);
int checkConnected(const Graph *g);
void calculateDegrees(Graph *g);
void findOddVertices(Graph *g);
void calculateTotalWeight(Graph *g);
int checkSymmetry(const Graph *g);
int checkDegreeSum(const Graph *g);
void printGraph(const Graph *g, int connected);
 
#endif
