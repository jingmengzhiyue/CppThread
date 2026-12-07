# C++ 并发、陷阱与 GPU 编程

约 20–25 分钟的中文技术分享。幻灯片使用 Slidev，演示源码在 `demos/`。

封面循环演示单核心 CPU 的时间片轮转，以及 GPU 将线程块分派给多个 SM（流式多处理器）的过程。动画从本地加载，随系统的减少动态效果设置切换为静态示意。

第一章在「启动线程」前用简化模型演示线程的就绪、运行、阻塞与唤醒。可切换一个或两个逻辑 CPU，并暂停讲解。动画布局参考 [Core Dumped 的《Threads On Multicore Systems》](https://www.youtube.com/watch?v=5sw9XJokAqw&t=84s)。

## 打开演示

建议使用 Node.js 22.12 或更新版本。

```powershell
npm.cmd ci
npm.cmd run dev
```

打开终端显示的网址。按 **→** 逐步播放，按 **←** 回退。通过底部工具栏打开演讲者视图查看逐页备注。静态构建使用 `npm.cmd run build`，输出到 `dist/`。在 macOS 或 Linux 上将 `npm.cmd` 改为 `npm`。

## 编译 CPU 示例

使用 GNU Make 时，在项目根目录按编号运行。例如下面的命令会编译并执行第一个 Demo。源码或依赖更新时会重新编译。

```powershell
make 01
```

`make 02` 到 `make 07` 同样直接运行对应示例。`make 08` 提示打开 Oracle 双会话步骤，`make 09` 使用 CUDA Toolkit，`make 10` 启动 π 实时绘图。Windows 上如果 GNU Make 的可执行文件叫 `mingw32-make`，可直接用 `mingw32-make 01`。

CPU Demo 统一用 `-O0` 编译，方便观察源代码对应的计算与线程开销。以下命令使用 PowerShell 和支持 C++20 的 g++，需要标准库支持 `std::jthread`、`std::barrier` 与 `std::osyncstream`。

```powershell
New-Item -ItemType Directory -Force build | Out-Null
Get-ChildItem demos -Filter *.cpp | ForEach-Object {
    g++ -std=c++20 -O0 -Wall -Wextra -Wpedantic -pthread $_.FullName -o "build/$($_.BaseName).exe"
    if ($LASTEXITCODE -ne 0) { throw "编译失败 $($_.Name)" }
}
```

也可以单独编译，例如 `g++ -std=c++20 -O0 -pthread demos/05_mutex.cpp -o counter`。在 Unix shell 中用 `./counter` 执行。

| 演示顺序 | PowerShell 命令 | 观察结果 |
| --- | --- | --- |
| 01 · 启动线程 | `./build/01_threads.exe` | 每次完整打印 1、2、3、4，顺序可能变化或重复 |
| 02 · 大任务 | `./build/02_speedup.exe` | 比较逐项计算平方根的中位耗时 |
| 03 · 小任务 | `./build/03_overhead.exe` | 求和缩为 8 项。比较单线程、双线程和空线程加 `join()` 的单次耗时 |
| 04 · 数据竞争 | `./build/04_data_race.exe` | 两线程各加 100,000 次。结果属于未定义行为，`-O0` 下也可能刚好输出 200000 |
| 05 · 互斥修复 | `./build/05_mutex.exe` | 输出 200000 |
| 06 · ABBA | `./build/06_abba.exe` | 在独立终端运行。打印双方持有和等待的锁后卡住，用 Ctrl+C 结束 |
| 07 · 一把大锁 | `./build/07_big_lock.exe` | 输出 A=2, B=2，正常结束 |
| 08 · Oracle | 见下方 Oracle 双会话演示 | 先观察行锁死锁，再统一更新顺序 |
| 09 · CUDA | `./build/09_cuda.exe` | 比较核函数计时和含传输计时 |
| 10 · 蒙特卡洛算法 | 见下方实时绘图命令 | 估算 π，对比达到同一误差目标的耗时 |

## 查看自增汇编

在项目根目录执行以下命令，用文本编辑器打开生成的文件。在 GCC x86-64 的输出中，找到 `add()`（符号名通常为 `_Z3addv`），查看循环里引用 `counter` 的读入与写回，以及它们之间的加法。

```powershell
New-Item -ItemType Directory -Force build | Out-Null
g++ -std=c++20 -O0 -S -masm=intel demos/04_data_race.cpp -o build/counter-x86-64.s
```

## Oracle 双会话复现

在测试 schema 中运行 [setup.sql](demos/08_oracle/setup.sql) 一次。打开两个独立连接 A 和 B，关闭自动提交。每次只选中当前步骤的一条 SQL 来执行。

1. A 执行 [session_a.sql](demos/08_oracle/session_a.sql) 中的第 1 步，更新 `id = 1`，保持事务打开。
2. B 执行 [session_b.sql](demos/08_oracle/session_b.sql) 中的第 2 步，更新 `id = 2`，保持事务打开。
3. A 执行第 3 步去更新 `id = 2`，让该连接保持等待。
4. 切到 B 执行第 4 步去更新 `id = 1`。Oracle 检测到环后，其中一条语句会报 `ORA-00060`。
5. 先在收到错误的会话执行 `ROLLBACK;`，再到解除阻塞的会话执行 `ROLLBACK;`。可以直接重复第 1 步。

两行构成整张演示表。执行两份会话脚本中标为「修复」的步骤时，A 先更新第 1 行，B 尝试更新第 1 行并等待。A 继续更新第 2 行并提交，随后 B 完成第 1 行和第 2 行的更新，最后回滚 B。

## CUDA 测速

需要 NVIDIA CUDA GPU、可用的驱动、支持 C++20 的 CUDA Toolkit，以及与 Toolkit 兼容的主机编译器。Windows 使用已配置 MSVC 的 x64 Developer PowerShell。

```powershell
New-Item -ItemType Directory -Force build | Out-Null
nvcc -std=c++20 -Xcompiler=/Od -G demos/09_cuda.cu -o build/09_cuda.exe
./build/09_cuda.exe
```

Linux 用 `nvcc -std=c++20 -O0 -Xcompiler=-pthread -G demos/09_cuda.cu -o build/09_cuda` 编译。若机器的 GPU 架构需要显式指定，按 Toolkit 支持的目标设置 `-arch=sm_XX`。

Windows 用 `/Od`，Linux 用 `-O0` 关闭主机端优化。两者都用 `-G` 关闭设备端优化，演示中的 GPU 耗时采用这套构建配置。

三种实现使用相同的两个 768 × 768 整数矩阵，程序会逐元素比较三份输出。GPU 部分先预热，再分别计量核函数耗时以及包含上传和下载的耗时。两项 GPU 计时均排除显存分配。CPU 双线程耗时包含线程创建与等待。

## 蒙特卡洛算法

安装 Python 3.12 后，用同一个解释器安装 Matplotlib。在 Windows PowerShell 中运行以下命令。

```powershell
py -3.12 -m pip install matplotlib
py -3.12 demos/10_plot_pi.py --run ./build/10_pi.exe
```

Python 直接启动 C++，每收到一个检查点就更新窗口。默认约 20 秒，依次演示单线程、双线程和四线程。最后叠加三条采样耗时曲线，横条显示达标耗时和相对单线程的加速比。完整图保存到 `build/pi.png`，窗口会留到手动关闭。采样耗时包含创建线程、等待与合并，展示间隔另计。Unix shell 中使用 `python3.12` 和对应的可执行文件名。

默认每 200 万点检查一次，每次采样分成四份。单线程顺序做四份，双线程各做两份，四线程各做一份。三种模式对每一份都使用相同的种子与点数。累计至少 1,600 万点后，连续 3 次落在 π ± 0.001 内即达标。到 6,400 万点仍未达标时显示 `limit`，横条显示截至上限的累计采样时间。

用 `--tol` 设置正数绝对误差阈值，用 `--batch` 设置检查间隔的一半（1 到 32,000,000，默认 1,000,000）。实时演示时，把这些参数加在可执行文件名之后。最后一次检查可以缩短间隔以恰好达到上限。自动验证可用管道和 `--no-show` 直接保存图片。以下命令复测采样上限。

```powershell
./build/10_pi.exe --tol 1e-12 --batch 3000000 | py -3.12 demos/10_plot_pi.py --out build/pi-limit.png --no-show
```

