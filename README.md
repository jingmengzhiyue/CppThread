# C++ 并发、陷阱与 GPU 编程

约 20–25 分钟的中文技术分享。幻灯片使用 Slidev，演示源码在 `demos/`。

封面循环演示单核心 CPU 的时间片轮转，以及 GPU 将线程块分派给多个 SM（流式多处理器）的过程。动画从本地加载，随系统的减少动态效果设置切换为静态示意。

第一章在「启动线程」前用简化模型演示线程的就绪、运行、阻塞与唤醒。可切换一个或两个逻辑 CPU，并暂停讲解。动画布局参考 [Core Dumped 的《Threads On Multicore Systems》](https://www.youtube.com/watch?v=5sw9XJokAqw&t=84s)。

## 克隆并启动幻灯片

先安装 Git 和 Node.js 22.22.0 或更新版本（包含 npm）。浏览幻灯片只需要这些工具，C++、Python、CUDA 和 Oracle 按下面的示例单独准备。

### Windows PowerShell

```powershell
git --version
node --version
npm.cmd --version
git clone https://github.com/jingmengzhiyue/CppThread.git
cd CppThread
npm.cmd ci
npm.cmd run dev
```

### macOS / Linux

```bash
git --version
node --version
npm --version
git clone https://github.com/jingmengzhiyue/CppThread.git
cd CppThread
npm ci
npm run dev
```

`npm ci` 按 `package-lock.json` 安装依赖。拉取更新后，如果锁文件有变化，重新执行 `npm ci`（PowerShell 中用 `npm.cmd ci`）。

保持终端运行，用浏览器打开终端显示的本地网址，默认是 `http://localhost:3030/`。按 **→** 逐步播放，按 **←** 回退。通过底部工具栏打开演讲者视图查看逐页备注。返回终端按 **Ctrl+C** 停止服务。

要生成可部署到静态网站的文件，在项目根目录运行 `npm.cmd run build`（PowerShell）或 `npm run build`（macOS / Linux），输出在 `dist/`。

## 编译 CPU 示例

在项目根目录运行下面的命令。需要支持 C++20 的 GCC 和 GNU Make。Windows 可使用 MSYS2 UCRT64 提供的 GCC 和 `mingw32-make`，并将 MSYS2 安装目录下的 `ucrt64/bin` 加到 `PATH`。Linux 可通过发行版的包管理器安装 GCC 和 GNU Make。

```powershell
g++ --version
make --version
make 01
```

Windows 上如果 GNU Make 的可执行文件叫 `mingw32-make`，用 `mingw32-make --version` 检查安装，再运行 `mingw32-make 01`。示例 01 会打印 1、2、3、4，顺序由线程调度决定。在 Windows 和 Linux 上，`make 02` 到 `make 07` 同样编译并运行对应示例。`make 09` 和 `make 10` 两个平台都支持，分别需要下文的 CUDA 和 Python 环境。Oracle C++ 示例 08 需要 Windows。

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
| 06 · ABBA 死锁 | `./build/06_abba.exe` | A 按 a → b、B 按 b → a 加锁，准备各给两个计数器加 1。打印等待日志后卡住，用 Ctrl+C 结束 |
| 07 · 修复 06 | `./build/07_big_lock.exe` | 保持更新顺序，改用一把公共锁。输出 `a=2, b=2` 后正常结束 |
| 08 · Oracle | `make 08`，然后按下方说明运行 | 先观察行锁死锁，再统一更新顺序 |
| 09 · CUDA | `./build/09_cuda.exe` | 比较核函数计时和含传输计时 |
| 10 · 蒙特卡洛算法 | 见下方实时绘图命令 | 估算 π，对比达到同一误差目标的耗时 |

## 查看自增汇编

在项目根目录执行以下命令，用文本编辑器打开生成的文件。在 GCC x86-64 的输出中，找到 `add()`（符号名通常为 `_Z3addv`），查看循环里引用 `counter` 的读入与写回，以及它们之间的加法。

```powershell
New-Item -ItemType Directory -Force build | Out-Null
g++ -std=c++20 -O0 -S -masm=intel demos/04_data_race.cpp -o build/counter-x86-64.s
```

## Oracle 双线程 C++ 演示

`make 08` 使用 Visual Studio 2017 的 MSVC 构建 Debug x86 程序，输出 `build/08_oracle.exe` 和 `build/08_oracle.pdb`。构建使用 `demos/08_oracle/AutoSQL.lib` 和 `D:/Env/PCDP` 下的 `API`、`LIB`。运行环境的 `PATH` 需要包含 PCDP 的 32 位 `Bin` 目录，供程序加载 `MdwSystem.dll` 和 `AlarmAPI.dll`。

运行目标默认用 `D:\Env\instantclient_11_2` 的 32 位 Oracle ODBC 驱动连接 `192.168.1.228:1521/NERCAR`。提示输入用户名时可直接按回车使用 `fce`，密码输入时不回显。启动脚本会生成本次运行需要的用户 DSN、TNS 配置和两份 UDL 文件，程序退出后清理。可通过 `ORACLE_CLIENT` 指定其他 Instant Client 路径。

```powershell
make 08-probe
make 08-run
```

也可在 `build` 下同时放置 `oracle-a.udl` 和 `oracle-b.udl`，或用 `ORACLE_UDL_A`、`ORACLE_UDL_B` 指定已有文件。启动脚本会将两个路径转成绝对路径再传给 PCDP。直接启动程序时传入相对路径，旧版 PCDP 可能会转去查找工程配置目录并报错误号 2。

- `08-probe` 验证两个独立会话、目标表的 `YPOS` 列表和空事务回滚。成功时会输出 `Connected.` 和位置数。
- 要演示反序，在 [演示文件](demos/08_oracle/track_material.cpp) 中让 A 保持 `YPOS ASC`，将 B 改为 `YPOS DESC`，然后运行 `make 08-run`。两个线程各更新第一个位置后再继续。
- 要演示同序，将 B 改为 `YPOS ASC` 后再次运行 `make 08-run`。这会消除不同位置组之间由反序加锁形成的等待环。同一位置存在多行时，组内行的加锁顺序由 Oracle 决定。

演示更新现有的 `FCE.TRACK_MATERIAL1`，需要至少两个不同的 `YPOS`。请在该测试表没有其他写入时运行。每个会话先用 AutoSQL 的 `ExecSQL` 查出去重的 `YPOS` 列表，再关闭记录集。演示代码的 `for` 循环按列表顺序用 `WHERE YPOS = ...` 更新该位置的所有行，每个位置只更新一次。计算时将 `NULL` 温度视为 0，最终通过回滚恢复原值。正常结束只显示 `Done.`，数据库报错时显示原始错误并返回失败状态。

## Oracle 手动双会话演示

在测试 schema 中运行 [setup.sql](demos/08_oracle/setup.sql) 一次。打开两个独立连接 A 和 B，关闭自动提交。每次只选中当前步骤的一条 SQL 来执行。

演示使用订单表 `demo_orders` 和发票表 `demo_invoices`，各有 id 为 101、102、103 的三条记录。两个事务都逐行增加版本号。

1. 交替执行 [会话 A](demos/08_oracle/session_a.sql) 和 [会话 B](demos/08_oracle/session_b.sql) 的第 1 至 6 步。A 按升序更新三条订单，B 按降序更新三条发票。
2. 第 7 步，A 请求发票 101 并等待。切换到 B 执行第 8 步，请求订单 103，形成循环等待。
3. Oracle 检测到死锁并回滚其中一条语句。先在收到 `ORA-00060` 的会话执行 `ROLLBACK;`，再回滚解除阻塞的另一侧。
4. 执行脚本的修复段。两个事务都按订单、发票的表序和表内 id 升序更新。A 先更新订单 101，B 在同一行等待。A 完成剩余更新并提交后，B 可继续，最后回滚 B。

## CUDA 测速

需要 NVIDIA CUDA GPU、可用的驱动、支持 C++20 的 CUDA Toolkit，以及与 Toolkit 兼容的主机编译器。Windows 使用已配置 MSVC 的 x64 Developer PowerShell。

```powershell
New-Item -ItemType Directory -Force build | Out-Null
nvcc -std=c++20 -Xcompiler=/Od -G demos/09_cuda.cu -o build/09_cuda.exe
./build/09_cuda.exe
```

Linux 在项目根目录运行以下命令。若机器的 GPU 架构需要显式指定，按 Toolkit 支持的目标设置 `-arch=sm_XX`。

```bash
mkdir -p build
nvcc -std=c++20 -O0 -Xcompiler=-pthread -G demos/09_cuda.cu -o build/09_cuda
./build/09_cuda
```

Windows 用 `/Od`，Linux 用 `-O0` 关闭主机端优化。两者都用 `-G` 关闭设备端优化，演示中的 GPU 耗时采用这套构建配置。

三种实现使用相同的两个 768 × 768 整数矩阵，程序会逐元素比较三份输出。GPU 部分先预热，再分别计量核函数耗时以及包含上传和下载的耗时。两项 GPU 计时均排除显存分配。CPU 双线程耗时包含线程创建与等待。

## 蒙特卡洛算法

先准备「编译 CPU 示例」一节所需的 GCC 和 GNU Make。Windows 使用 Python 3.12，在项目根目录创建虚拟环境并安装 Matplotlib。

```powershell
py -3.12 -m venv build/pi-venv
./build/pi-venv/Scripts/python.exe -m pip install matplotlib
make 10
```

如果 GNU Make 的命令名是 `mingw32-make`，运行 `mingw32-make 10`。

Debian 可用系统的 `python3` 和 Matplotlib。`python3-tk` 提供实时绘图窗口所需的图形后端。

```bash
sudo apt install python3-matplotlib python3-tk
make 10
```

Linux 也可以把 Matplotlib 安装到项目虚拟环境中。有 `build/pi-venv` 时，`make 10` 会优先使用其中的 Python，也可以用 `make 10 PYTHON=python3` 指定系统解释器。Debian 上创建虚拟环境需要 `python3-venv`，使用 Tk 窗口时还需安装 `python3-tk`。

```bash
python3 -m venv build/pi-venv
./build/pi-venv/bin/python -m pip install matplotlib
make 10
```

Python 直接启动 C++，每收到一个检查点就更新窗口。默认约 20 秒，依次演示单线程、双线程和四线程。最后叠加三条采样耗时曲线，横条显示达标耗时和相对单线程的加速比。完整图保存到 `build/pi.png`，窗口会留到手动关闭。如果 Matplotlib 选用无窗口的 Agg 后端，示例会直接运行到结束并保存图片。采样耗时包含创建线程、等待与合并，展示间隔另计。

默认每 200 万点检查一次，每次采样分成四份。单线程顺序做四份，双线程各做两份，四线程各做一份。三种模式对每一份都使用相同的种子与点数。累计至少 1,600 万点后，连续 3 次落在 π ± 0.001 内即达标。到 6,400 万点仍未达标时显示 `limit`，横条显示截至上限的累计采样时间。

用 `--tol` 设置正数绝对误差阈值，用 `--batch` 设置检查间隔的一半（1 到 32,000,000，默认 1,000,000）。实时演示时，把这些参数加在可执行文件名之后。最后一次检查可以缩短间隔以恰好达到上限。自动验证可用管道和 `--no-show` 直接保存图片。以下命令复测采样上限。

```powershell
./build/10_pi.exe --tol 1e-12 --batch 3000000 | ./build/pi-venv/Scripts/python.exe demos/10_plot_pi.py --out build/pi-limit.png --no-show
```

