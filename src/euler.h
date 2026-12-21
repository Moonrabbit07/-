#ifndef EULER_H
#define EULER_H
#include "matching.h"

/* MAXV=16, m <= 120, at most 8 added paths of <=15 edges.
   Max edge traversals <= 120 + 8*15 = 240, so max vertices = 241. */
#define MAX_ROUTE_VERTICES ((MAXV * (MAXV - 1) / 2) + ((MAXV / 2) * (MAXV - 1)) + 1)

typedef struct {
    int edge_times[MAXV][MAXV]; /* Planned undirected edge multiplicities; do not overwrite W. */
    int route[MAX_ROUTE_VERTICES]; /* Vertex indices 0..n-1, not characters. */
    int route_len;              /* A closed walk with E edges has E+1 vertices. */
    int planned_traversals;     /* Sum of edge_times[i][j] for i<j. */
    long long total_cost;      /* Sum of original W along the actual route. */
} EulerResult;

/* M4 stage 1: copy all original edges once, then duplicate each matching path. */
int buildAugmentedGraph(const Graph *g, const ShortestPath *sp,
                        const MatchingResult *match, EulerResult *er);

/* M4 stage 2: use Hierholzer with a LOCAL COPY of edge_times; do not consume original plan. */
int buildEulerTour(const Graph *g, EulerResult *er);

/* M4 stage 3: basic checks; M5 later repeats independent checks. */
int verifyEulerTour(const Graph *g, const MatchingResult *match,
                    const EulerResult *er);
void printEulerTour(const Graph *g, const EulerResult *er);
#endif
