---
theme: default
title: C++ 并发、陷阱与 GPU 编程
transition: thread-shift
colorSchema: dark
fonts:
  provider: none
class: schedule-cover-page
---

<div class="cover-composition">
<div class="cover-intro">
  <h1>C++ 并发、陷阱<br>与 GPU 编程</h1>
  <p class="cover-meta">
    <span class="cover-author">汇报人：霍帅</span>
    <span>时间：<time datetime="2026-12-09">2026年12月9日</time></span>
  </p>
</div>

<ScheduleCover />
</div>

<!--
开场问：如果两个线程同时对一个数加一，最后一定会增加 2 吗？
建议用时 20–25 分钟。先运行线程和 CPU 示例，随后运行计数与死锁，再切换到 Oracle、CUDA 和蒙特卡洛算法。
封面上半部用一个逻辑 CPU 示意固定时间片轮转。每个进程只画一个线程，三个就绪线程轮流运行。实际调度策略因操作系统而异。下半部的 GPU 把线程块分派给多个 SM（流式多处理器），不同 SM 可以并行执行。
调度模型参考 https://learn.microsoft.com/en-us/windows/win32/procthread/about-processes-and-threads
-->

---
layout: chapter
chapter: 1
---

# 线程与性能

启动工作线程，再用相同的求和任务比较不同规模下的单线程与双线程耗时。

---

# 多线程如何运行

<div class="lede">调度器从就绪线程中选择，把它们分配给可用的逻辑 CPU。</div>

<div class="split code-led">

<ThreadScheduling />

<div class="stack">
  <div class="note"><h2>并发</h2><p><strong>多个任务在同一时间段内推进。</strong>一个逻辑 CPU 可让线程交替执行。</p></div>
  <div class="note"><h2>并行</h2><p><strong>多个任务在同一时刻执行。</strong>不同逻辑 CPU 可同时运行不同线程。</p></div>
  <p>阻塞线程等待输入或 I/O。事件完成后，线程回到就绪态。</p>
</div>

</div>

<p class="caption">动画采用简化调度模型，实际策略因操作系统而异。启用 SMT 时，一个物理核心可以提供多个逻辑 CPU。</p>

<!--
先用一个逻辑 CPU。就绪线程可以运行，运行中的线程占用逻辑 CPU，阻塞线程要等事件完成才会重新就绪。指着 T1 看它等待输入、醒来，再次被调度的过程。
切换到两个逻辑 CPU，比较同一时刻有几张线程卡处于运行态。逻辑 CPU 是操作系统分配线程的执行上下文。SMT 可以让同一个物理核心提供多个逻辑 CPU。
动画使用简化的就绪队列和等待事件，实际操作系统有各自的调度策略。可点暂停停在某一帧，下一页再观察四个 C++ 线程的输出顺序。
参考 https://learn.microsoft.com/en-us/windows/win32/procthread/about-processes-and-threads
-->

---
class: thread-start
---

<div class="eyebrow">线程入门</div>

# 启动线程

<div class="lede">让四个 <code>std::jthread</code> 各打印一个数字。</div>

<div class="split code-led intro-code">

<div>

```cpp {all|10-11|2-6|9-12}
void print(int n) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution delay(1, 40);
    std::this_thread::sleep_for(
        std::chrono::milliseconds(delay(rng)));
    std::osyncstream(std::cout) << n << '\n';
}

int main() {
    std::jthread a(print, 1), b(print, 2);
    std::jthread c(print, 3), d(print, 4);
}
```

<div class="filepath">demos/01_threads.cpp</div>
</div>

<div class="stack">
  <pre v-click="1" class="terminal"><code>Run 1    Run 2
2        2
4        3
3        1
1        4</code></pre>
  <p v-click="2">每个线程把一行写入自己的 <code>osyncstream</code> 缓冲区，析构时整行提交到 <code>std::cout</code>，避免行内交错。</p>
  <p v-click="3"><code>jthread</code> 析构时若仍可 <code>join()</code>，先请求协作式停止，再等待线程结束。</p>
</div>
</div>

<!--
运行 build/01_threads.exe 两次。幻灯片记录本机两次实跑。每次包含 1、2、3、4，输出顺序可以变化，也可能重复。
先说明构造 jthread 后工作函数就有机会运行。即使只有一个逻辑 CPU，随机等待和调度也会改变打印顺序。
各线程都通过 osyncstream 向同一个 cout 缓冲区提交文本，因此各行不会相互穿插。析构先调用 request_stop()，再调用 join()。本例的 print 不接收 stop_token，会照常完成。
jthread 析构参考 https://eel.is/c++draft/thread.jthread.cons
同步输出参考 https://eel.is/c++draft/syncstream
-->

---
class: speedup-page
---

<div class="eyebrow">线程入门 / CPU 测速</div>

# 双线程加速

<div class="lede">对 1 亿项累加平方根，两种模式计算相同的区间。</div>

<div class="split code-led">
<div>

```cpp {all|1|3-6|7-8|all}
double one = sum(lo, hi);            // 单线程

const int mid = lo + (hi - lo) / 2; // 双线程
double left = 0;
std::jthread worker([&] { left = sum(lo, mid); });
const double right = sum(mid, hi);
worker.join();
double two = left + right;
```

<div class="filepath">demos/02_speedup.cpp · demos/sum.hpp</div>
</div>

<div class="benchmark-readout">
<p v-click="3">工作线程结束与 <code>join()</code> 成功返回同步，主线程随后可以读取工作线程写入的 <code>left</code>。</p>
<div v-click="4">
  <pre class="terminal"><code>Terms per mode: 100000000
Sums agree (rel. tol. 1e-10)
1 thread:  194.81 ms
2 threads: 99.81 ms
<b class="result">Speedup:   1.95x</b></code></pre>
  <p class="caption">实测示例 · Core Ultra 5 125H · GCC 16.2 · -O0<br>各测 7 次，分别取中位数</p>
</div>
</div>
</div>

<!--
运行 make 02。演示使用 -O0 关闭大部分编译优化。sum(lo, hi) 逐项累加 sqrt(i)，区间包含 lo，排除 hi。工作线程负责前半段，主线程负责后半段。工作线程结束与对应的 join() 成功返回同步，所以它对 left 的写入先行发生于主线程的读取。
加速比为两种模式的中位耗时之比，双线程计时包含创建与等待。浮点加法的结合顺序不同，按 1e-10 相对容差校验。实测收益随可用核心和调度变化。
join 同步参考 https://eel.is/c++draft/thread.jthread.mem
GCC 优化选项参考 https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html
-->

---
class: measurement
---

<div class="eyebrow">线程入门 / CPU 测速</div>

# 双线程也会变慢

<div class="lede">复用同一个求和函数，把每次任务缩到 8 项。</div>

<div class="split code-led">
<div>

```cpp {all|1-2|4-5|all}
one += sum(lo, lo + 8);     // 单线程
two += sum_two(lo, lo + 8); // 双线程，4 + 4 项

std::jthread worker([] {}); // 空线程对照
worker.join();
```

<div class="filepath">demos/03_overhead.cpp · 分三批计时</div>
</div>

<div class="benchmark-readout">
<div v-click="1">
  <pre class="terminal"><code>Terms per call: 8 | runs: 10000
Batch sums agree (rel. tol. 1e-10)
1 thread:     0.018 us/call
2 threads:    287.531 us/call
<b class="result">Empty + join: 248.139 us/call</b></code></pre>
  <p class="caption">实测示例 · Core Ultra 5 125H · GCC 16.2 · -O0<br>各重复 10,000 次，折算为单次耗时</p>
</div>
<p v-click="2">双线程每次调用都启动一个新线程并等待它结束。空线程对照用来观察这类开销的量级。</p>
</div>
</div>

<!--
运行 build/03_overhead.exe。示意代码的三种写法实际上在三个独立的循环里测量。两组计算的每轮起点 lo 都不同，并累加结果供最后校验，让优化后的程序仍需完成计算。
空线程对照测到的创建、调度和 join 会有波动，不能用一次相减精确扣除各项成本。
GCC 优化选项参考 https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html
-->

---
layout: chapter
chapter: 2
---

# 数据竞争

从一行自增看到三条汇编指令，再用互斥锁保护共享计数器。

---
class: race-evidence
---

<div class="eyebrow">陷阱一 / 数据竞争</div>

# 自增出错

<div class="lede">共享计数器从 0 开始，两个线程各加 100,000 次。</div>

<div class="split code-led counter-case evidence-grid">
<div>

```cpp {all|3-6|9-13|all}
int counter = 0;

void add() {
    for (int i = 0; i < 100'000; ++i)
        counter++;
}

int main() {
    std::jthread first(add);
    std::jthread second(add);
    first.join();
    second.join();
    std::cout << counter << '\n';
}
```

<div class="filepath">demos/04_data_race.cpp</div>
</div>

<div class="stack">
  <p v-click="1">按次数相加，预期得到 <code>200000</code>。</p>
  <pre v-click="2" class="terminal"><code>PS&gt; ./build/04_data_race.exe
<b class="error">135106</b></code></pre>
  <div v-click="3" class="note warn outcome-caption"><p><code>join()</code> 将各工作线程与主线程同步。两个工作线程对同一变量的冲突访问仍无同步，构成数据竞争，行为<strong>未定义</strong>。</p></div>
</div>
</div>

<!--
运行 build/04_data_race.exe 两三次。用 -O0 便于观察。下一页只演示一次丢失更新。循环里的自增反复发生竞争，实测差距可能大得多。即使某次刚好输出 200000，也不能证明程序正确。
数据竞争参考 https://eel.is/c++draft/intro.races
join 同步参考 https://eel.is/c++draft/thread.jthread.mem
-->

---
class: interleave-page
---

<div class="eyebrow">陷阱一 / 数据竞争</div>

# 自增如何丢失

<div class="lede">以这段汇编示意一次丢失更新。计数器从 42 开始，两个线程各执行一次 <code>counter++</code>。</div>

<div class="split interleave">
<div>

```cpp
counter++;
```

<div class="instruction-list">

```asm {all|1|1-2|2-3|3}
mov eax, DWORD PTR "counter"[rip]
add eax, 1
mov DWORD PTR "counter"[rip], eax
```

<ul class="instruction-steps" aria-label="三条指令的作用">
  <li>读</li>
  <li>加</li>
  <li>写</li>
</ul>
</div>

<div class="filepath">GCC 16.2 · MinGW-w64 · -O0<br>x86-64 · Intel 语法 · 截取循环体</div>
</div>

<div>
<table class="signal-table" aria-label="两个线程的读、加、写顺序">
  <thead><tr class="thead"><th scope="col">步骤</th><th scope="col">线程 A</th><th scope="col">线程 B</th><th scope="col">共享值</th></tr></thead>
  <tbody>
    <tr v-click="1"><td>1</td><td>读到 42</td><td>—</td><td>42</td></tr>
    <tr v-click="2"><td>2</td><td>算出 43</td><td>也读到 42</td><td>42</td></tr>
    <tr v-click="3"><td>3</td><td>写回 43</td><td>也算出 43</td><td>43</td></tr>
    <tr v-click="4" class="lost"><td>4</td><td>完成</td><td>写回 43</td><td>43</td></tr>
  </tbody>
</table>

<p v-click="4" class="interleave-result"><strong>这次交错使共享值从 42 变成 43。</strong><br>B 覆盖了 A 的写回。C++ 数据竞争属于未定义行为。</p>
</div>
</div>

<!--
示例从 demos/04_data_race.cpp 的 add() 函数截取。用 g++ -std=c++20 -O0 -S -masm=intel demos/04_data_race.cpp -o build/counter-x86-64.s 可以复现。指令序列会随编译器、优化级别和架构变化。即使生成一条指令，普通自增也没有原子性保证。
两个线程各有自己的寄存器上下文，eax 同名也不会共享寄存器值。
[click] A 把共享值 42 读入自己的 eax。
[click] B 也读到 42，随后 A 算出 43。
[click] A 写回 43，B 再用自己保留的 42 算出 43。请听众猜最后一列。
[click] B 写回 43，覆盖 A 的结果。两次加法都执行了，共享值却只增加 1。这是这段汇编下的一种交错。两个工作线程间的冲突访问仍需保护。
数据竞争参考 https://eel.is/c++draft/intro.races
-->

---
class: lock-result
---

<div class="eyebrow">修复一 / 互斥锁</div>

# 互斥保护

<div class="lede"><code>lock_guard</code> 构造时加锁，离开本次循环的作用域时释放。</div>

<div class="split code-led">
<div>

```cpp {all|2,6|5-8|all}
int counter = 0;
std::mutex counter_mutex;

void add() {
    for (int i = 0; i < 100'000; ++i) {
        std::lock_guard lock(counter_mutex);
        ++counter;
    }
}
```

<div class="filepath">demos/05_mutex.cpp</div>
</div>

<div class="stack">
  <div v-click="1" class="note"><p>用同一把锁保护计数器的并发读写。每个线程先取得 <code>counter_mutex</code>，才能执行自增。</p></div>
  <pre v-click="2" class="terminal"><code>PS&gt; ./build/05_mutex.exe
<b class="result">200000</b></code></pre>
</div>
</div>

<!--
运行 build/05_mutex.exe。程序也会自行校验最终结果。
每次自增都加锁便于观察临界区，频繁争用这把锁会增加开销。
主线程在两次 join() 返回后读取最终值，此时两个工作线程都已结束。如果只需更新独立计数器，也可以用 std::atomic<int> 执行原子自增。
数据竞争参考 https://eel.is/c++draft/intro.races
原子整数参考 https://eel.is/c++draft/atomics.types.int
-->

---
layout: chapter
chapter: 3
---

# 线程死锁

沿着两把锁的获取顺序，看看等待怎样成环，以及怎样拆开它。

---
class: abba-page
---

<div class="eyebrow">陷阱二 / ABBA 死锁</div>

# 反向加锁形成循环等待

<div class="lede">线程 A 按 a → b 加锁，线程 B 按 b → a 加锁。</div>

<div class="split code-led">
<div>

```cpp {all|5-6|8|all}
std::mutex a, b;
std::barrier<> both_locked(2);

void work(std::mutex& first, std::mutex& second) {
    std::lock_guard lock(first);
    both_locked.arrive_and_wait();
    // 完整 Demo 在这里打印双方的等待日志。
    std::lock_guard wait(second);
}
// A: work(a, b)    B: work(b, a)
```

<div class="filepath">demos/06_abba.cpp</div>
<p v-click="1">屏障保证两边都先拿到第一把锁。</p>
</div>

<div v-click="2" class="stack">
  <div class="wait-cycle" aria-label="线程 A 等待线程 B 持有的 b，线程 B 等待线程 A 持有的 a">
    <strong>A 持有 a</strong><div class="wait-arrows"><span><i>等 b</i></span><span><i>等 a</i></span></div><strong>B 持有 b</strong>
  </div>
  <pre class="terminal"><code>B holds b, waits for a
A holds a, waits for b</code></pre>
  <p>两个线程都要先拿到第二把锁，才能走到释放第一把锁的地方。</p>
</div>
</div>

<!--
用独立终端运行 build/06_abba.exe。两条日志会立即刷新，顺序可能互换。程序随后卡住，用 Ctrl+C 结束。
让听众沿两条箭头各读一遍。箭头从正在等待的线程指向持有所需锁的线程。普通程序即使没有屏障，也可能因调度形成同样的等待环。
屏障参考 https://eel.is/c++draft/thread.barrier
-->

---
class: serial-page
---

<div class="eyebrow">修复二 / 一把大锁</div>

# 一把锁保护两项操作

<div class="lede">无论先改哪个值，都先拿同一把锁。</div>

<div class="split code-led">
<div>

```cpp {all|5|6-12|all}
std::mutex both_mutex;
int a = 0, b = 0;

void work(bool a_first) {
    std::lock_guard lock(both_mutex);
    if (a_first) {
        ++a;
        ++b;
    } else {
        ++b;
        ++a;
    }
}
```

<div class="filepath">demos/07_big_lock.cpp</div>
</div>

<div class="stack">
  <div v-click="1" class="note"><h2>排队等待一把锁</h2><p>一个线程持有 <code>both_mutex</code> 并完成两次修改，另一线程等待这把锁。</p></div>
  <pre v-click="2" class="terminal"><code>PS&gt; ./build/07_big_lock.exe
A=2, B=2</code></pre>
  <p v-click="3">代价是整个临界区串行执行。保留两把锁时，所有相关路径都要遵守同一加锁顺序，也可以用 <code>std::scoped_lock</code> 成组获取。</p>
</div>
</div>

<!--
运行 build/07_big_lock.exe，程序校验结果后正常退出。两个线程通过不同的布尔参数选择更新顺序，并先获取同一把锁。
多锁获取参考 https://eel.is/c++draft/thread.lock.scoped
-->

---
layout: chapter
chapter: 4
---

# Oracle 行锁

把等待环放进两个数据库会话，观察反向更新同一张表的结果。

---
class: oracle-page
---

<div class="eyebrow">Oracle / 行锁</div>

# Oracle 行锁死锁

<div class="lede">演示表只有两行。两个独立事务分别按正序和逆序更新全部行。</div>

<table class="signal-table oracle-table" aria-label="Oracle 会话的更新顺序和等待状态">
  <thead><tr class="thead"><th scope="col">步骤</th><th scope="col">会话 A（1 → 2）</th><th scope="col">会话 B（2 → 1）</th><th scope="col">状态</th></tr></thead>
  <tbody>
    <tr v-click><td>1</td><td>UPDATE id = 1</td><td>—</td><td>A 持有行 1</td></tr>
    <tr v-click><td>2</td><td>—</td><td>UPDATE id = 2</td><td>B 持有行 2</td></tr>
    <tr v-click class="waiting"><td>3</td><td>UPDATE id = 2</td><td>—</td><td>A 等行 2</td></tr>
    <tr v-click class="lost"><td>4</td><td>请求行 2</td><td>UPDATE id = 1</td><td>形成等待环<br><code>ORA-00060</code></td></tr>
  </tbody>
</table>

<p class="caption">demos/08_oracle/ · 关闭自动提交，按步骤执行单条 SQL。</p>

<!--
运行 demos/08_oracle/setup.sql 一次，再在两个独立连接中按 1、2、3、4 的顺序选中并执行单条 UPDATE。第 3 步阻塞时切换到 B。第 4 步形成等待环后，Oracle 让其中一条语句报 ORA-00060 并回滚该语句。先回滚报错会话的事务，等另一侧解除阻塞后再回滚另一侧。
Oracle 死锁处理参考 https://docs.oracle.com/en/database/oracle/oracle-database/19/cncpt/data-concurrency-and-consistency.html
-->

---
class: transaction-page
---

<div class="eyebrow">Oracle / 事务边界</div>

# 统一更新顺序

<div class="split transaction">
  <div class="note warn">
    <h2>死锁发生以后</h2>
    <p>Oracle 检测到环后，会让一个语句以 <code>ORA-00060</code> 失败并回滚该语句。事务先前取得的行锁仍可能保留。</p>
    <p>演示中先在报错的会话执行 <code>ROLLBACK</code>，等另一边解除阻塞后也执行 <code>ROLLBACK</code>。</p>
  </div>
  <div v-click class="note">
    <h2>让所有事务先更新 id = 1</h2>
    <p>后到的事务在第一行等待。先到的事务可以继续更新第二行，再提交并释放锁。</p>
    <p>本例用两条语句控制顺序。单条全表 <code>UPDATE</code> 的取行过程受执行计划影响，不能依赖主键自然顺序。</p>
  </div>
</div>

<!--
按 demos/08_oracle/ 的脚本注释和 README 复测统一更新顺序。事务失败后是否重试取决于业务语义。排查真实问题时查看 Oracle 的 trace 中记录的死锁图。
参考 https://docs.oracle.com/en/error-help/db/ora-00060/
语句级回滚参考 https://docs.oracle.com/en/database/oracle/oracle-database/19/cncpt/data-concurrency-and-consistency.html
-->

---
layout: chapter
chapter: 5
---

# CUDA 编程

让每个 GPU 线程算一格，再区分核函数耗时与含传输耗时。

---
class: cuda-flow-page
---

<div class="eyebrow">CUDA / 主机与设备</div>

# CUDA 程序的五个步骤

<ol class="cuda-flow">
  <li><strong>准备输入</strong><span>主机上的 A、B<br>和 CPU 参考结果</span></li>
  <li v-click><strong>分配显存</strong><span>在设备上为<br>A、B、C 留空间</span></li>
  <li v-click><strong>上传数据</strong><span>把 A、B<br>复制到设备</span></li>
  <li v-click><strong>启动核函数</strong><span>GPU 并行<br>计算 C</span></li>
  <li v-click><strong>下载并校验</strong><span>把 C 复制回主机<br>逐元素对照</span></li>
</ol>

<div class="filepath">demos/09_cuda.cu</div>

<!--
以 demos/09_cuda.cu 为例。把步骤逐一指给听众，区分哪些数据在主机，哪些在 GPU 显存。CUDA 核函数是运行在 GPU 上的函数，一次启动会让网格中许多线程分别执行。
-->

---
class: kernel-page
---

<div class="eyebrow">CUDA / 核函数</div>

# 一线程一元素

<div class="lede">每个 GPU 线程负责一个输出元素，线程坐标确定行和列。</div>

<div class="split code-led">
<div>

```cpp {all|3-5|7-10|all}
__global__ void multiply_gpu(const int* a, const int* b,
                             int* c, int n) {
    const int col = blockIdx.x * blockDim.x + threadIdx.x;
    const int row = blockIdx.y * blockDim.y + threadIdx.y;
    if (row >= n || col >= n) return;

    int sum = 0;
    for (int k = 0; k < n; ++k)
        sum += a[row * n + k] * b[k * n + col];
    c[row * n + col] = sum;
}
```

<div class="filepath">demos/09_cuda.cu</div>
</div>

<div class="stack">
  <figure class="kernel-example">
    <div class="matrix-example" role="img" aria-label="A 的第一行为 1、2，B 的第二列为 6、8，对应 C 的第一行第二列为 22">
      <div class="matrix"><b>A</b><div class="matrix-cells"><span class="selected">1</span><span class="selected">2</span><span>3</span><span>4</span></div></div>
      <span>×</span>
      <div class="matrix"><b>B</b><div class="matrix-cells"><span>5</span><span class="selected">6</span><span>7</span><span class="selected">8</span></div></div>
      <span>=</span>
      <div class="matrix"><b>C</b><div class="matrix-cells"><span>19</span><span class="answer">22</span><span>43</span><span>50</span></div></div>
    </div>
    <figcaption><code>C[0, 1] = 1 × 6 + 2 × 8 = 22</code></figcaption>
  </figure>
  <div v-click="1" class="note"><p>每个线程块包含 <strong>16 × 16</strong> 个线程，网格覆盖全部输出元素。</p></div>
  <div v-click="2" class="note"><p>每个线程只写自己的位置。</p></div>
</div>
</div>

<!--
第 3 到 5 行完成定位和边界检查。指一下右侧小图中的 22。负责 C[0, 1] 的线程把 A 的第 1 行和 B 的第 2 列逐项相乘再求和。其他输出元素也可以独立计算。
-->

---
class: timing-page
---

<div class="eyebrow">CUDA / 性能对比</div>

# GPU 如何计时

<div class="lede">三种实现都将两个 768 × 768 的整数矩阵相乘，计算后逐元素校验。</div>

<div class="timing-window" aria-label="全程计时覆盖上传、核函数和下载，核函数计时仅覆盖计算">
  <span>上传 A、B</span><span>GPU 计算 C</span><span>下载 C</span>
  <b v-click="1" class="kernel-window">核函数 · CUDA Event</b>
  <b v-click="2" class="transfer-window">含传输 · 主机时钟</b>
</div>
<div class="timing-notes">
  <div class="note"><h2>CPU 单线程 / 双线程</h2><p>计时到计算完成，双线程包含启动和等待。</p></div>
  <div v-click="1" class="note"><h2>GPU 两种计时</h2><p>核函数耗时取同一流中核函数前后两个 CUDA 事件的时间差。</p><p v-click="2">含传输耗时用主机时钟，从上传 A、B 前计到 C 下载完成。</p></div>
</div>
<p v-click="2" class="caption">显存分配、预热与逐元素校验均在计时区间之外。设备端使用 <code>-G</code> 调试构建。</p>

<!--
在有 CUDA Toolkit 与 NVIDIA GPU 的机器上运行 build/09_cuda.exe，读出四项耗时。第一轮测量在默认流中记录两个事件，等待结束事件完成后读取时间差。第二轮在同一默认流中重新上传、启动和下载。设备到主机的 cudaMemcpy 返回时，C 已经复制完成。
比较本例的 CPU 与 GPU 任务耗时时，使用含传输的时间。程序在两段 GPU 计时结束后逐元素校验三种结果。主机端用关闭优化的构建，设备端的 -G 生成设备调试信息，默认关闭设备优化。
CUDA 事件计时参考 https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/index.html#timing
CUDA 复制同步参考 https://docs.nvidia.com/cuda/cuda-runtime-api/api-sync-behavior.html
nvcc 调试选项参考 https://docs.nvidia.com/cuda/cuda-compiler-driver-nvcc/index.html#device-debug-g
-->

---
class: pi-sampling
---

<div class="eyebrow">随机采样 / 估算 π</div>

# 蒙特卡洛算法

<div class="split pi-grid">
<figure class="pi-square">
<svg viewBox="0 0 270 242" role="img" aria-label="单位正方形内的随机点，绿色在单位四分之一圆内，紫色在圆外">
  <path class="quarter-disc" d="M56 218V33A185 185 0 0 1 241 218Z" />
  <rect class="square-border" x="56" y="33" width="185" height="185" />
  <path class="inside-points" d="M72 193h.01M147 68h.01M114 88h.01M183 99h.01M225 163h.01M132 117h.01M201 160h.01M142 194h.01M133 76h.01M76 204h.01M59 158h.01M140 111h.01M61 46h.01M109 51h.01M84 151h.01M183 141h.01M96 91h.01M198 148h.01M138 154h.01M129 58h.01M114 153h.01M135 66h.01M163 164h.01M105 174h.01M162 118h.01M131 93h.01M73 72h.01M142 76h.01M59 34h.01M229 211h.01M62 69h.01M79 178h.01M205 217h.01M147 113h.01M190 173h.01M62 46h.01M166 137h.01M74 184h.01M60 158h.01M213 123h.01M196 111h.01M186 158h.01M222 156h.01M57 54h.01M152 135h.01M236 185h.01M142 153h.01M120 135h.01M80 200h.01M63 140h.01M158 130h.01M60 143h.01M72 176h.01M107 214h.01M150 198h.01M181 106h.01M108 211h.01M136 80h.01M160 108h.01M96 109h.01M210 218h.01M139 101h.01M99 41h.01M120 186h.01M74 195h.01M57 198h.01M181 116h.01M116 161h.01M127 152h.01M111 73h.01M108 183h.01" />
  <path class="outside-points" d="M166 52h.01M187 78h.01M171 51h.01M195 77h.01M236 152h.01M103 34h.01M240 164h.01M208 34h.01M150 39h.01M226 111h.01M191 41h.01M178 64h.01M178 60h.01M205 49h.01M147 47h.01M140 43h.01M196 79h.01M170 60h.01M233 40h.01M240 65h.01M134 41h.01M173 44h.01M224 83h.01M204 44h.01" />
  <text x="42" y="39">1</text><text x="42" y="224">0</text>
  <text x="237" y="237">1</text><text x="255" y="224">x</text><text x="52" y="23">y</text>
</svg>
<figcaption><span class="pi-inside">● 圆内</span><span class="pi-outside">■ 圆外</span></figcaption>
</figure>

<div class="stack">
  <p>在单位正方形里均匀取点。满足 <code>x² + y² ≤ 1</code> 的点落在四分之一圆内。</p>
  <p v-click="1">正方形面积为 1，四分之一圆面积为 π/4。点落在圆内的比例会接近面积比。</p>
  <div v-click="2" class="pi-equation">

$$
\hat\pi = 4 \times \frac{\text{圆内点数}}{\text{总点数}}
$$

  </div>
</div>
</div>

<!--
假设 x 和 y 各自在 0 到 1 之间独立、均匀采样。可以先指一颗在圆内的点、再指一颗在圆外的点，让听众用公式判断。
这里展示的是用固定种子生成的一小批示意点。样本增多时，估计值通常波动更小，误差仍可能在某个检查点变大。
-->

---
class: pi-code
---

<div class="eyebrow">蒙特卡洛算法 / 采样与分工</div>

# 四份样本，怎样分给不同线程？

<div class="split pi-code-grid">
<div>

```cpp {all|2-4|6-10|all}
int hits(int seed, int n) {
    std::mt19937 rng(seed);
    constexpr double unit =
        1.0 / 4'294'967'296.0;
    int count = 0;
    for (int i = 0; i < n; ++i) {
        const double x = rng() * unit;
        const double y = rng() * unit;
        if (x * x + y * y <= 1) ++count;
    }
    return count;
}
```

<div class="filepath">demos/10_pi.cpp</div>
</div>

<div v-click="2">

```cpp
auto work = [&](int lane) {
    int lo = lane * 4 / threads;
    int hi = (lane + 1) * 4 / threads;
    for (int part = lo; part < hi; ++part) {
        int size = n / 4 + (part < n % 4);
        counts[part] = hits(seed + part, size);
    }
};
```

<p v-click="3">三种模式用相同种子和份量生成同一批样本。每个线程写入各自负责的计数槽位，主线程等工作线程结束后再合并。</p>
</div>
</div>

<!--
hits 用固定种子生成样本，把随机整数换算到 [0, 1)，再循环计数。每个检查点都划分为四份。单线程做 4 份，双线程各做 2 份，四线程各做 1 份。主线程负责 lane 0，等待工作线程结束后再合并 counts。
默认每 200 万点检查一次，每份 50 万点。
随机数引擎参考 https://eel.is/c++draft/rand.predef
join 同步参考 https://eel.is/c++draft/thread.jthread.mem
-->

---
class: pi-result
---

<div class="eyebrow">蒙特卡洛算法 / 收敛与计时</div>

# 单线程、双线程、四线程耗时对比

<p class="caption"><code>make 10</code> · 实测示例 · Core Ultra 5 125H · GCC 16.2 · -O0<br>本次演示从 1600 万点起判定，连续 3 次绝对误差 ≤ 0.001 即达标并停止，最多采样 6400 万点。</p>

<img class="pi-chart" src="/pi-convergence.png" alt="左图展示三种模式重合的采样曲线，中图叠加三条累计耗时曲线，右图用横条比较达标耗时和相对单线程的加速比。">

<pre v-click class="terminal"><code>1 thread  reached 20M | pi=3.141380 | 402.2 ms | 1.00x vs 1 thread
2 threads reached 20M | pi=3.141380 | 218.0 ms | 1.84x vs 1 thread
4 threads reached 20M | pi=3.141380 | 149.9 ms | 2.68x vs 1 thread</code></pre>

<!--
运行 make 10。Windows 上也可用 py -3.12 demos/10_plot_pi.py --run ./build/10_pi.exe。Python 直接启动 C++，每收到一个检查点就更新图表。默认演示约 20 秒，依次运行单线程、双线程和四线程。最后叠加三条耗时曲线，将图保存到 build/pi.png，窗口留到手动关闭。
本页图像和终端摘要来自同一次本机实跑，Core Ultra 5 125H，GCC 16.2，-O0。三种模式分别累加各检查点的采样耗时，多线程计入启动、合并与等待。展示停顿另计。
左图的三种模式复用相同样本，所以曲线重合。中图的圆圈标出首次达标。看右边横条，条越短，达标越快。加速比以单线程耗时为基准。到 6400 万点仍未达标时显示 limit。可用 --tol 调误差阈值，--batch 调检查间隔。自动验证加 --no-show。
GCC 优化选项参考 https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html
-->

---
class: resource-page
---

<div class="eyebrow">附录</div>

# 演示与参考

<div class="split resources">
<div>

## 现场运行
- `01_threads.cpp`、`02_speedup.cpp`、`03_overhead.cpp`
- `04_data_race.cpp`、`05_mutex.cpp`
- `06_abba.cpp`、`07_big_lock.cpp`
- `08_oracle/` 中的建表和会话脚本
- `09_cuda.cu`
- `10_pi.cpp`、`10_plot_pi.py`

<p class="caption">编译命令和演示顺序见 README.md。</p>
</div>
<div>

## 官方资料
- [C++ 工作草案 · 数据竞争](https://eel.is/c++draft/intro.races)
- [C++ 工作草案 · jthread](https://eel.is/c++draft/thread.jthread.class)
- [Oracle · ORA-00060](https://docs.oracle.com/en/error-help/db/ora-00060/)
- [Oracle · 并发与一致性](https://docs.oracle.com/en/database/oracle/oracle-database/19/cncpt/data-concurrency-and-consistency.html)
- [NVIDIA · CUDA Best Practices Guide](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/index.html)

</div>
</div>

---
class: closing-page
---

<div class="eyebrow">回顾</div>

# C++ 并发编程建议

<div class="takeaways">
  <div class="note"><h2>让线程各自处理一份数据</h2><p>能分开处理时，可以让每个线程负责一份，结束后再汇总。需要共享可变数据时，可以用同一把互斥锁保护相关读写。</p></div>
  <div v-click class="note"><h2>给多把锁约定获取方式</h2><p>多处代码需要获取同一组锁时，可以约定统一的顺序，也可以用 <code>std::scoped_lock</code> 成组获取。</p></div>
  <div v-click class="note"><h2>先校验，再比较耗时</h2><p>可以用相同输入和工作量测几轮，把实际需要的线程启动、等待和数据传输都算进去。</p></div>
</div>

<!--
重提开场问题。然后邀请听众指出自己代码里的一处共享写入或一段可拆分的独立计算。
-->

---
layout: statement
---

# 感谢聆听
