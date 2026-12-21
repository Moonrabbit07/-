# 中国邮递员问题（Chinese Postman Problem）

《数据结构》课程综合项目：使用 **C17** 实现无向带权连通图上的中国邮递员问题，构造经过全部原始道路且回到起点的最低代价巡回路线。

## 功能与数据结构

| 模块 | 功能 | 主要技术 |
|---|---|---|
| M1 | 建图、DFS 连通性检测、度数与奇度点统计 | 邻接矩阵 `W`、DFS |
| M2 | 任意两点最短路和路径还原 | Floyd、`dist`、`next` |
| M3 | 奇度点的最小代价完整配对 | 回溯枚举、`MatchingResult` |
| M4 | 在真实道路上增加边重数，构造欧拉回路 | `edge_times`、栈、Hierholzer |
| M5 | 统一入口、路线覆盖及费用独立复验 | `main.c`、`actual`、`verify.c` |

原图共有 **12 个路口、16 条道路、8 个奇度点**；原始权重之和 **42**，最优追加代价 **10**，最小总代价 **52**。生成的路线：

```text
A → B → C → D → E → F → E → G → C → G → A → L → H → F → I → J → H → J → K → L → A
```

这是对经典图算法的课程实现与测试，不是原创算法的研究成果。

## 编译运行

### Windows / MinGW-w64

进入 `src/` 目录后：

```bat
build.bat
run.bat
run_all.bat
```

或使用命令：

```bat
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -D__USE_MINGW_ANSI_STDIO=1 main.c graph.c shortest_path.c matching.c euler.c verify.c -o postal.exe
postal.exe tests\original.txt
python run_tests.py
```

注意：`verify_selftest.c` 为专项测试入口，不应与正式 `main.c` 一起链接进同一个可执行程序。`-D__USE_MINGW_ANSI_STDIO=1` 是某些旧版 MinGW 环境的格式化输出兼容选项。

### Linux / GCC

```bash
cd src
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror main.c graph.c shortest_path.c matching.c euler.c verify.c -o postal.exe
./postal.exe tests/original.txt
python3 run_tests.py --no-build
```

## 测试结果

- M1–M5 集成回归：**12/12**。
- M5 校验器专项：**10/10**（**2 个正例 + 8 个负例**）。
- 原图：最优追加成本 **10**，总成本 **52**，所有原始道路覆盖。

以上是已有测试范围内的结果；如运行环境、代码或测试数据变化，应重新编译并复测。

## 项目目录

- `src/`：M1–M5 C 源码、测试脚本及输入图；包含详细开发说明 `src/README.md`。
- `docs/`：课程报告与验收汇报材料。
- `evidence/`：真实 Windows/Linux 运行与测试证据。
- `notes/`：实验问题与改进记录。

## 教学与使用说明

本项目允许在课程学习中查看、复现与讨论；仓库**尚未附开源许可文件**，如需再分发、复用或修改使用，请先确认小组成员和学校的适用要求。
