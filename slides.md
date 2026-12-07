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
大家好，我是霍帅。先请大家想一个问题：两个线程同时给同一个数字加一，结果一定增加二吗？直觉上像是两位店员各收一笔款，账本应该记录两笔；可如果他们同时抄下同一个旧余额，其中一笔就可能被盖住。今天我就从这个小问题出发，看看线程怎样运行、为什么有时变快有时反而变慢，再把同样的并发思路带到 Oracle、CUDA 和蒙特卡洛算法里。
-->

---
layout: chapter
chapter: 1
---

# 线程与性能

启动工作线程，再用相同的求和任务比较不同规模下的单线程与双线程耗时。

<!--
第一章先回答最直观的疑问：多线程到底怎样运行，它又什么时候值得我们使用。我会先让几个线程真正跑起来，再给同一项大任务分工。这里先留一个悬念：两个人搬砖通常更快，但如果只是搬两张纸，分别叫人来帮忙，可能连招呼的时间都赚不回来。
-->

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
先把进程和线程分清。可以把进程想成一间有独立门牌的办公室，程序启动后，操作系统为这个运行实例提供独立的虚拟地址空间，并把文件句柄等资源归到它名下。线程则像办公室里的工作人员，是真正被操作系统调度、在 CPU 上执行指令的执行流。一个进程至少有一个线程，也可以同时有很多线程。

同一进程里的线程共享代码、全局变量、堆和大部分进程资源，但每个线程有自己的栈、寄存器上下文、调度状态和线程局部存储。所以两个线程访问同一个全局对象，看到的是同一份数据；两个进程即使运行同一份程序，默认也各有自己的全局变量副本。线程切换的是执行上下文，不是整间办公室。

这也带来通信方式的区别。线程像同一间办公室里协作，可以直接共享内存，速度通常较快，却必须用互斥锁、原子操作等方式同步，否则可能出现数据竞争。不同进程更像在不同办公室协作，通常通过管道、套接字、文件、消息队列或操作系统提供的共享内存来交换数据；即使使用共享内存，也仍然需要同步。一般来说，线程创建和上下文切换比进程更轻量，但具体成本取决于操作系统和硬件，绝不是免费。

隔离性也是关键差别。一个线程出现严重内存错误，往往会让整个进程一起结束；进程之间的地址空间边界更清楚，一个进程崩溃通常不会直接破坏另一个进程的内存。还要注意，C++ 标准提供 std::thread、std::jthread 等线程设施，却没有统一的进程创建和管理接口，进程操作需要使用操作系统 API 或相应库。

回到这张图，文档进程就是办公室，T1 到 T4 是里面的工作人员，逻辑 CPU 是工位。一个工位一次只执行一个线程，但可以在不同线程之间快速切换，这就是并发；两个工位同时执行不同线程，才是并行。我先保持一个逻辑 CPU，大家看 T1 等待输入时会进入阻塞，工位可以交给别人。再切到两个逻辑 CPU，就能同时看到两个运行状态。动画是简化模型，真实调度器还会考虑优先级等因素。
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
这段程序请了四位临时工，每人负责打印一个数字。随机休眠就像四个人走到打印机前的路程不同，所以两次运行的顺序不一样，但每次都包含一到四。osyncstream 可以理解为给每人一个信封：先把整行装好，再投进同一个邮箱，避免半句话被拆开。jthread 则像负责任的负责人，离开作用域时会先请求协作式停止，再等工作结束；这里的打印任务会正常完成。
-->

---
class: speedup-page
---

<div class="eyebrow">线程入门 / CPU 测速</div>

# 双线程加速

<div class="speedup-problem">
  <div class="problem-definition">
    <span class="problem-label">计算目标 · 1 亿个平方根之和</span>
    <div class="problem-formula">

$S(lo, hi) = \sum_{i=lo}^{hi-1} \sqrt{i}, \qquad hi-lo = 10^8$

</div>
    <p>两种模式计算同一区间，并校验结果一致。</p>
  </div>
  <div class="problem-flow" aria-label="原始区间从中点切分，工作线程计算左半区间，主线程计算右半区间，join 后合并两份结果">
    <div class="flow-node flow-source"><span>原始任务</span><strong>[lo, hi)</strong></div>
    <span class="flow-arrow" aria-hidden="true">→</span>
    <div class="flow-branches">
      <div><span>工作线程 · left</span><strong>[lo, mid)</strong></div>
      <div><span>主线程 · right</span><strong>[mid, hi)</strong></div>
    </div>
    <span class="flow-arrow" aria-hidden="true">→</span>
    <div class="flow-node flow-result"><span>join 后合并</span><strong>left + right</strong></div>
  </div>
</div>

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

<div class="filepath">demos/02_speedup.cpp</div>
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
公式里的 S 表示从 lo 到 hi-1 每个整数平方根的和，区间左闭右开，总共一亿项。这项计算像一条很长的传送带。单线程从头跑到尾，双线程则在中间切开：工作线程算左半边，主线程算右半边，最后用 join 等左侧完成再合并。join 不只是“等一下”，它还建立同步关系，所以主线程随后读取 left 是安全的。实测从 194.81 毫秒降到 99.81 毫秒，约 1.95 倍。没有完美两倍很正常，分工、调度和汇合本身也要花时间。
-->

---
class: measurement
---

<div class="eyebrow">线程入门 / CPU 测速</div>

# 双线程也会变慢

<div class="lede">沿用上一页的求和算法，把每次任务缩到 8 项。</div>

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
上一页是一亿项，这一页每次只有八项，相当于为了搬八本书，每次都专门叫一支搬家队。双线程版本每次都新建一个工作线程。启动线程时，系统要为它准备栈和执行上下文，再调度它运行。主线程还要通过 join 等待它结束。

看输出里的 Empty + join。线程函数是空的，程序每轮创建一个线程并立即 join。重复 10,000 次后，平均每次约 248 微秒，其中包括线程创建、调度、退出和 join。这是这台机器上启动并等待一个线程的开销量级。

单线程算完八项只花约 0.018 微秒。哪怕把计算时间省掉一半，也只省约 0.009 微秒，远抵不上新开一个线程的开销，所以这次双线程平均要花约 288 微秒。任务越大，并行计算省下的时间才越有机会抵消这笔开销。
-->

---
layout: chapter
chapter: 2
---

# 数据竞争

从一行自增看到三条汇编指令，再用互斥锁保护共享计数器。

<!--
有了速度，还要回答更重要的问题：结果对不对。接下来我把镜头从性能转向共享数据。一行看起来毫不复杂的 counter 加加，到了机器里其实要经过读、加、写三个动作。两个线程同时做这件事，就像两个人同时改同一份文档，冲突往往藏在最普通的一行代码里。
-->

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
两个线程各加十万次，按直觉最后应该是二十万，但实测只有 135106。别把这个数字当成固定答案，换次运行可能又不同，甚至偶尔看起来正确也不能证明程序没问题。join 只保证主线程等工作线程结束，并没有让两个工作线程彼此排队。这里已经构成数据竞争，C++ 把它定义为未定义行为，不只是“结果有点小误差”。下一页我把时间放慢，看一次更新究竟怎样丢失。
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
counter 加加看起来像一句话，机器却把它拆成读、加、写三步。把它想成两个人共用一块白板：先看旧数字，在心里加一，再写回去。只要两个人看的都是旧数字，就可能算出同一个答案。右边表格从 42 开始，我们一步一步走。
[click]
第一步，A 读到 42，并把它放进自己的寄存器。注意，寄存器就像各自手里的草稿纸，不是共享白板。
[click]
第二步，B 也读到 42，因为它还没有被修改；与此同时 A 已经算出 43。两个人手里的草稿都合法，问题出在依据都是旧值。
[click]
第三步，A 把 43 写回共享值，B 也根据自己的 42 算出 43。现在请大家猜一下，B 最后写回的会是 44 还是 43？
[click]
答案是 43。B 覆盖了 A 的写回，两次加法只让共享值增加一。这是丢失更新的一种典型交错；在 C++ 里，真正的数据竞争仍属于未定义行为，不能指望每次都按这张表发生。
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
解决办法像给白板只配一支记号笔：谁拿到笔，谁才能完成“看、算、写”的完整过程。counter_mutex 就是那支笔，lock_guard 在进入作用域时拿到它，离开时自动归还，因此不需要手写解锁。现在两个线程不能同时修改计数器，结果恢复为二十万。代价是争用时要排队，所以锁要保护必要的数据，但临界区不要无意义地做大。若只是一个独立整数计数器，也可以考虑原子类型。
-->

---
layout: chapter
chapter: 3
---

# 线程死锁

沿着两把锁的获取顺序，看看等待怎样成环，以及怎样拆开它。

<!--
一把锁能解决竞争，多把锁却可能带来新的麻烦。想象两个人各拿一把钥匙，又都盯着对方手里的那一把，而且谁也不肯先放手。接下来这个 ABBA 示例会把这种尴尬稳定地复现出来，再看我们怎样拆开等待环。
-->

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
线程 A 的顺序是 a 再 b，线程 B 正好反过来。屏障像发令员，先确保两个人都拿到第一把锁，再允许继续，于是 A 拿着 a 等 b，B 拿着 b 等 a。每个人都必须拿到第二把锁，才走到释放第一把锁的位置，结果是谁也无法前进。完整程序运行后会停在两条等待日志上，需要中断结束。屏障只是为了让演示稳定，真实程序没有它，也可能在某次调度中撞上同样顺序。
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
这里把两把锁换成一把大锁，像把两个窗口改成一个总服务台。无论线程想先改 a 还是先改 b，都必须先拿到 both_mutex，然后连续完成两次修改，另一个线程只能在后面排队，所以最后 A 和 B 都是 2。代价也很直观：整个临界区被串行化，并行空间被压缩。如果业务确实需要两把锁，就要让所有路径遵守同一顺序，或者用 scoped_lock 一次性成组获取，避免各拿一半。
-->

---
layout: chapter
chapter: 4
---

# Oracle 行锁

把等待环放进两个数据库会话，观察反向更新同一张表的结果。

<!--
同样的等待环不只存在于 C++。数据库里，每个事务也像一位拿着多把钥匙的工作人员，只是钥匙变成了行锁。下面我把刚才的 A、B 两个线程换成两个 Oracle 会话，更新顺序仍然一正一反，看看数据库会怎样发现和处理这个环。
-->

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
把这两行数据想成两个保险柜。第一步，会话 A 锁住一号；第二步，会话 B 锁住二号。第三步，A 要更新二号，只能等 B。第四步，B 又回头请求一号，等待环就闭合了。Oracle 不会像普通互斥锁那样一直等下去，它会检测到死锁，让一个语句报 ORA-00060，并回滚这个语句。注意不是整个事务自动归零，演示中仍需先回滚报错会话，再处理另一侧。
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
发生死锁以后，第一件事不是盲目重试，而是看清事务边界。报错语句虽然回滚，之前取得的行锁仍可能保留，所以演示里两个会话都要完成回滚。预防则像给所有车辆规定同一个通行方向：所有事务先更新 id 等于 1，再更新 id 等于 2，后来者只会在第一行排队，不会形成交叉等待。这里特意用两条语句控制顺序，因为单条全表 UPDATE 的取行顺序受执行计划影响，不能靠主键看起来有顺序就想当然。
-->

---
layout: chapter
chapter: 5
---

# CUDA 编程

让每个 GPU 线程算一格，再区分核函数耗时与含传输耗时。

<!--
前面我们一直在少数几个线程之间分工，现在把场景切到 GPU。它不像几位全能厨师各做一道菜，更像一个大型装配车间，让大量工人同时处理许多相似的小格子。关键问题是：怎样给每个线程分配一个格子，以及把数据搬进、搬出车间的成本怎样计入性能。
-->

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
CUDA 程序可以想成一次中央厨房协作。第一步在主机备好原料和参考结果；第二步在 GPU 显存里腾出台面；第三步把 A、B 送进去；第四步启动核函数，让许多线程一起计算 C；最后把成品送回主机，逐元素验收。不要只盯着“计算”这一步，上传和下载也是整条流水线的一部分。一次核函数启动对应的是一大批线程，而不是只调用一次普通函数。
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
这页的分工像给一张大表格编号，每个线程只填一格。blockIdx、blockDim 和 threadIdx 合起来算出行列坐标，越界线程直接返回。右边这格里，负责 C[0,1] 的线程拿 A 的第一行和 B 的第二列，算出 1 乘 6 加 2 乘 8，也就是 22。每个线程块有 16 乘 16 个线程，网格覆盖整个输出。最重要的是，每个线程只写自己的位置，因此这里天然避免了多个线程抢同一个输出格。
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
比较 GPU 和 CPU，最容易踩的坑是计时口径。只测核函数，就像只统计烤箱工作的时间；含传输计时，则把备料送进厨房和成品端回来都算进去。CUDA Event 适合测同一流里核函数前后的设备时间，主机时钟则覆盖上传、计算和下载。若要回答“这项任务交给 GPU 总共快不快”，应使用含传输的结果。这里显存分配、预热和校验都在计时区间外，设备端还是调试构建，比较时必须说明这些条件。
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
蒙特卡洛估算圆周率，可以理解为往一张正方形靶纸上均匀撒豆子。绿色豆子落在四分之一圆里，紫色落在外面。因为正方形面积是 1，四分之一圆面积是 π/4，所以圆内豆子的比例会逐渐接近 π/4，再乘以 4 就得到 π 的估计。它不需要记住复杂公式，核心就是“用数量比例估计面积比例”。样本增多通常会更稳定，但随机误差仍可能暂时上下波动。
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
为了让三种模式公平比较，我们先准备完全相同的四份样本，就像四个包装好的任务盒。单线程依次打开四盒，双线程每人两盒，四线程每人一盒。hits 用固定种子生成样本，因此换线程数不会偷偷换考题。每个线程只写自己的 counts 槽位，主线程等工作结束后再汇总，这也沿用了前面“尽量分开处理”的原则。默认每两百万点检查一次，每份五十万点。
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
左图三条采样曲线重合，说明三种模式确实在做同一批题，不是各算各的。中图圆圈标出首次达标，右图则比较到达同一精度所需的时间。实测单线程 402.2 毫秒，双线程 218.0 毫秒，四线程 149.9 毫秒，加速比分别约 1.84 和 2.68。四线程没有达到四倍并不奇怪，启动、合并和等待都在计时里。这里连续三次误差不超过 0.001 才停止，避免一次偶然的好运就宣布收敛。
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

<!--
这一页是会后可以继续使用的工具箱。左侧按今天的顺序列出所有演示，想复习某个现象，就从对应的小程序重新运行，编译命令都在 README 里。右侧是我更愿意推荐的原始资料：C++ 工作草案、Oracle 官方说明和 NVIDIA 指南。博客可以帮助入门，但遇到内存模型、事务边界和计时口径这类细节，最好回到原始文档核对。
-->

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
最后把今天压缩成三句话。第一，能分开的工作先分开，像蒙特卡洛那样各算一份，最后汇总；必须共享可变数据时，用同一把锁保护相关读写。第二，多把锁要约定统一获取方式，别让不同代码各走各的顺序。第三，先确认结果正确，再比较耗时，并把启动、等待和传输这些真实成本算进去。回到开场的问题：两个线程同时加一，结果不一定增加二；工程上的答案，是永远把正确性放在直觉之前。
-->

---
layout: statement
---

# 感谢聆听

<!--
我的分享就到这里，谢谢大家。希望今天留下的不是几条孤立的 API，而是一种判断并发程序的思路：先看分工，再看共享，最后看完整的协作成本。接下来欢迎提问，也欢迎大家说说自己遇到过的一次诡异的并发问题，我们一起把它拆开看看。
-->
