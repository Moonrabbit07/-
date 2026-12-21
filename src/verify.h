#ifndef VERIFY_H
#define VERIFY_H

#include "euler.h"

/*
 * M5 对 M4 输出做独立复核。
 *
 * 所有检查只读取 Graph / ShortestPath / MatchingResult / EulerResult，
 * 不修改它们，也不调用 M4 的 verifyEulerTour 来代替（那只是辅助自检）。
 */
typedef struct {
    int args_ok;       /* 1. 指针、n、route_len 与数组下标都在合法范围内 */
    int matching_ok;   /* 2. M3 配对合法，extra_cost == 各对最短距离之和 */
    int closed;        /* 3. 路线首尾都是邮局 A */
    int length_ok;     /* 4. route_len == planned_traversals + 1 */
    int adjacent_ok;   /* 5. 每段相邻顶点不同，且存在原始街道 */
    int coverage_ok;   /* 6. 每条原街道至少经过一次 */
    int plan_match_ok; /* 7. 每条原街道的实际次数 == edge_times */
    int plan_shape_ok; /* 8. edge_times 对称、对角为 0、仅原边非 0 */
    int degree_ok;     /* 9. 增广度数全部为正偶数 */
    int plan_count_ok; /* 10. planned_traversals == 上三角之和 */
    int cost_ok;       /* 11. 逐段重算 == 次数矩阵折算 == total_weight + extra_cost */
    int m4_cost_ok;    /* 12. M4 记录的 total_cost 与独立重算值和理论值一致 */
    int ok;            /* 以上全部通过 */

    int actual[MAXV][MAXV]; /* 实际遍历次数矩阵（无向，两侧对称计数） */
    int segment_cost;       /* 沿 route 逐段按原始 W 累加 */
    int matrix_cost;        /* 用 actual 矩阵折算 */
    int expected_cost;      /* total_weight + extra_cost */
    int planned_sum;        /* 上三角 edge_times 之和 */
    int missing_edges;      /* 漏走的街道条数 */
    int mismatch_edges;     /* 次数与计划不符的街道条数 */
    int bad_segments;       /* 非法路段数 */
} VerifyResult;

/* 校验成功执行返回 1（结论看 vr->ok）；指针等无法展开时返回 0。 */
int verifyWithM5(const Graph *g, const ShortestPath *sp,
                 const MatchingResult *match, const EulerResult *er,
                 VerifyResult *vr);

/* 逐段明细：段号、起止路口、本段代价、累计代价、首次或补走标记。 */
void printRouteDetail(const Graph *g, const EulerResult *er);

/* 输出覆盖核对表、代价复核表与十二项检查结论。 */
void printVerifyReport(const Graph *g, const MatchingResult *match,
                       const EulerResult *er, const VerifyResult *vr);

#endif
