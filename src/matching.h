#ifndef MATCHING_H
#define MATCHING_H

#include "shortest_path.h"

#include <stdint.h>

typedef struct {
    int pair_count;                     /* 完整配对中的点对数量 */
    int pairs[MAXV / 2][2];            /* 保存真实路口下标，不是 odd 的位置 */
    int extra_cost;                     /* 所选配对的最小追加代价 */
    uint64_t complete_matchings;        /* 实际枚举的完整配对方案数 */
    uint64_t search_nodes;              /* 递归函数调用次数 */
} MatchingResult;

/* 精确回溯：枚举所有完整配对；MAXV=16 时最多有 2,027,025 种。 */
int solveOddMatching(const Graph *g, const ShortestPath *sp, MatchingResult *result);

/* 独立检查每个奇度点恰好配对一次，且追加代价等于各对最短距离之和。 */
int verifyMatchingResult(const Graph *g, const ShortestPath *sp,
                         const MatchingResult *result);

/* 还原最优配对的实际路线，按原图 W 逐段检查并打印结果。 */
int printMatchingResult(const Graph *g, const ShortestPath *sp,
                        const MatchingResult *result);

#endif
