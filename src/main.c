/*
 * 中国邮递员问题 —— M5 主控、独立复验与输出
 *
 * 本文件是小组程序唯一的 main。流程：
 *   M1 建图与奇度点 -> M2 奇度点最短路 -> M3 最优配对
 *   -> M4 补边与欧拉回路 -> M5 独立复验与逐段计费
 *
 * 用法：
 *   postal.exe                      手动逐行输入
 *   postal.exe tests\original.txt   从文件读入
 *
 * 退出码：
 *   0 全部通过        1 输入非法        2 M1 检查未通过
 *   3 M2 失败         4 M3 失败         5 M4 失败
 *   6 M5 独立复验未通过
 */

#include "euler.h"
#include "graph.h"
#include "matching.h"
#include "shortest_path.h"
#include "verify.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    Graph graph;
    ShortestPath sp;
    MatchingResult matching;
    EulerResult euler;
    VerifyResult vr;
    int connected;
    int m1Passed;

    if (argc > 2) {
        fprintf(stderr, "用法：postal.exe [输入文件]\n");
        return 1;
    }
    if (argc == 2) {
        if (freopen(argv[1], "r", stdin) == NULL) {
            fprintf(stderr, "无法打开输入文件：%s\n", argv[1]);
            return 1;
        }
    }

    /* ================= M1 建图与奇度点统计 ================= */
    initGraph(&graph);
    if (!readGraph(&graph)) {
        return 1;
    }

    connected = checkConnected(&graph);
    calculateDegrees(&graph);
    findOddVertices(&graph);
    calculateTotalWeight(&graph);
    printGraph(&graph, connected);

    m1Passed = checkSymmetry(&graph) && checkDegreeSum(&graph) &&
               (graph.odd_count % 2 == 0) && connected;
    if (!m1Passed) {
        printf("\nM1 检查未通过，流程在这里停止：\n");
        if (!connected) {
            printf("  图不连通：从邮局 A 出发无法到达全部路口，"
                   "走遍所有街道并回到 A 是不可能的。\n");
        }
        if (graph.odd_count % 2 != 0) {
            printf("  奇度点个数为 %d，是奇数：奇度点不可能两两配对。\n",
                   graph.odd_count);
        }
        if (!checkSymmetry(&graph)) {
            printf("  邻接矩阵不对称：无向边没有对称写入。\n");
        }
        if (!checkDegreeSum(&graph)) {
            printf("  度数总和与 2m 不一致：度数统计有误。\n");
        }
        return 2;
    }

    /* ================= M2 奇度点两两最短路径 ================= */
    if (!floydWarshall(&graph, &sp)) {
        fprintf(stderr, "M2 错误：邻接矩阵初始化或 Floyd 计算失败。\n");
        return 3;
    }
    if (!printOddPairPaths(&graph, &sp)) {
        fprintf(stderr, "M2 错误：奇度点路径输出失败。\n");
        return 3;
    }

    /* ================= M3 最优奇度点配对 ================= */
    if (!solveOddMatching(&graph, &sp, &matching)) {
        fprintf(stderr, "M3 错误：无法得到完整的奇度点配对方案。\n");
        return 4;
    }
    if (!verifyMatchingResult(&graph, &sp, &matching)) {
        fprintf(stderr, "M3 错误：配对结果的独立检查未通过。\n");
        return 4;
    }
    if (!printMatchingResult(&graph, &sp, &matching)) {
        fprintf(stderr, "M3 错误：配对结果输出失败。\n");
        return 4;
    }

    /* ================= M4 补边与欧拉回路 ================= */
    if (!buildAugmentedGraph(&graph, &sp, &matching, &euler)) {
        fprintf(stderr, "M4 错误：增广图构建失败。\n");
        return 5;
    }
    if (!buildEulerTour(&graph, &euler)) {
        fprintf(stderr, "M4 错误：Hierholzer 路线生成失败。\n");
        return 5;
    }
    if (!verifyEulerTour(&graph, &matching, &euler)) {
        fprintf(stderr, "M4 错误：M4 自检未通过，停止执行 M5。\n");
        return 5;
    }
    printEulerTour(&graph, &euler);

    /* ================= M5 独立复验与逐段计费 ================= */
    if (!verifyWithM5(&graph, &sp, &matching, &euler, &vr)) {
        fprintf(stderr, "M5 错误：输入数据非法，无法完成独立复验。\n");
        return 6;
    }
    printVerifyReport(&graph, &matching, &euler, &vr);

    return vr.ok ? 0 : 6;
}
