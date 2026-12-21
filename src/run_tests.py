# -*- coding: utf-8 -*-
"""M5 自动回归测试（C 组员交付物）。

用法（在本目录下）：
    python run_tests.py            # 编译 + 跑全部用例
    python run_tests.py --no-build # 跳过编译，直接用已有的 postal.exe

每个用例核对四件事：
1. 进程退出码（0=全部通过，1=输入非法，2=M1 检查未通过）；
2. 控制台打印的理论最小总代价、最小追加代价、逐段重算代价是否等于预期；
3. M5 是否给出“十二项独立检查全部通过”的结论；
4. 有效用例还要用 tools/crosscheck.py 做一次完全独立的交叉核验。
"""
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
EXE = "postal.exe"
PY = sys.executable

# (用例文件, 期望退出码, 期望追加代价, 期望总代价, 说明, 输出关键字)
CASES = [
    ("original.txt", 0, 10, 52, "附件原图：12 路口 / 16 街道 / 8 奇度点", "十二项独立检查全部通过"),
    ("triangle.txt", 0, 0, 9, "三角形（2、3、4）：0 个奇度点", "十二项独立检查全部通过"),
    ("square_even.txt", 0, 0, 10, "四边形（1、2、3、4）：0 个奇度点", "十二项独立检查全部通过"),
    ("chain.txt", 0, 5, 10, "链 A-B-C：补走路径经过中间路口 B", "十二项独立检查全部通过"),
    ("four_odd.txt", 0, 2, 20, "四点完全图：4 个奇度点，3 种配对", "十二项独立检查全部通过"),
    ("disconnected.txt", 2, None, None, "两个分离三角形：应提示图不连通", "图不连通"),
    ("m1_duplicate.txt", 1, None, None, "同时录入 A B 与 B A：应提示重复无向边", "重复无向边"),
    ("m1_self_loop.txt", 1, None, None, "录入自环 A A：应提示自环", "自环"),
    ("m1_zero_weight.txt", 1, None, None, "边权为 0：应提示权重范围", "权重必须在 1 到 1000"),
    ("m1_weight_over_1000.txt", 1, None, None, "边权 1001：应提示权重范围", "权重必须在 1 到 1000"),
    ("m1_invalid_vertex.txt", 1, None, None, "端点超出范围：应提示端点非法", "端点必须是"),
    ("bad_n.txt", 1, None, None, "路口数 n=1：应提示路口数范围", "路口数 n 必须在"),
]


def build():
    cmd = [
        "gcc", "-std=c17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
        # 这台 MinGW 的旧 msvcrt 格式检查会把 %lld/%I64d 当错误；
        # 加上该宏后统一使用 ANSI stdio，既消除警告也保证 64 位打印正确。
        "-D__USE_MINGW_ANSI_STDIO=1",
        "main.c", "graph.c", "shortest_path.c", "matching.c", "euler.c",
        "verify.c", "-o", EXE,
    ]
    print("编译：" + " ".join(cmd))
    r = subprocess.run(cmd, cwd=HERE, capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    if r.returncode != 0:
        print(r.stdout, r.stderr)
        print("!! 编译失败")
        return False
    if r.stderr.strip():
        print("编译警告：\n" + r.stderr)
    print("编译通过，无警告。\n")
    return True


def run_case(name):
    path = os.path.join(HERE, "tests", name)
    r = subprocess.run([os.path.join(HERE, EXE), path], cwd=HERE,
                       capture_output=True, text=True, encoding="utf-8",
                       errors="replace")
    return r.returncode, (r.stdout or "") + (r.stderr or "")


def pick(pattern, text):
    m = re.search(pattern, text)
    return int(m.group(1)) if m else None


def crosscheck(name, output):
    fd, tmp = tempfile.mkstemp(suffix=".txt")
    os.close(fd)
    with open(tmp, "w", encoding="utf-8") as f:
        f.write(output)
    env = dict(os.environ, PYTHONIOENCODING="utf-8")
    r = subprocess.run([PY, os.path.join(HERE, "tools", "crosscheck.py"),
                        os.path.join(HERE, "tests", name), tmp],
                       cwd=HERE, capture_output=True, text=True,
                       encoding="utf-8", errors="replace", env=env)
    os.unlink(tmp)
    ok = r.returncode == 0
    tail = r.stdout.strip().splitlines()[-1] if r.stdout.strip() else "（无输出）"
    return ok, tail


def main():
    if "--no-build" not in sys.argv and not build():
        return 1
    if not os.path.exists(os.path.join(HERE, EXE)):
        print("!! 找不到 postal.exe，请先编译")
        return 1

    print("用例                          期望码  实际码  期望追加  实际追加  期望代价  实际代价  独立核验  结论")
    print("-" * 104)
    passed = 0
    failed = []

    for name, want_code, want_extra, want_cost, desc, keyword in CASES:
        code, out = run_case(name)
        got_extra = pick(r"最小追加代价（M3）\s*：\s*(\d+)", out)
        got_cost = pick(r"沿路线逐段重算的代价\s*：\s*(\d+)", out)
        good = (code == want_code) and (keyword in out)
        if want_cost is not None:
            good = good and (got_cost == want_cost) and (got_extra == want_extra)
            cc_ok, cc_tail = crosscheck(name, out)
            good = good and cc_ok
            cc_text = "通过" if cc_ok else "未通过"
        else:
            cc_text = "-"

        print("%-26s %6d  %6d  %8s  %8s  %8s  %8s  %8s  %s" % (
            name, want_code, code,
            "-" if want_extra is None else want_extra,
            "-" if got_extra is None else got_extra,
            "-" if want_cost is None else want_cost,
            "-" if got_cost is None else got_cost,
            cc_text, "通过" if good else "未通过"))

        if good:
            passed += 1
        else:
            failed.append((name, desc, code, want_code))

    print("-" * 104)
    print("合计：%d / %d 通过" % (passed, len(CASES)))
    for name, desc, code, want_code in failed:
        print("  失败：%s（%s）退出码 %d，期望 %d" % (name, desc, code, want_code))
    return 0 if not failed else 1


if __name__ == "__main__":
    sys.exit(main())
