<template>
  <div class="matrix-comparison">
    <section class="compute-panel" aria-label="CPU 双线程按行计算">
      <h2>CPU 双线程 <small>按行分工</small></h2>
      <div class="memory">主机内存 · A、B、C</div>
      <div class="compute-path">
        <div class="cpu-cores">
          <div class="unit"><strong>CPU 核心</strong><span>工作线程 · 上半行</span></div>
          <div class="unit second"><strong>CPU 核心</strong><span>主线程 · 下半行</span></div>
        </div>
        <span class="connector" aria-hidden="true">→</span>
        <figure>
          <div class="matrix-grid cpu-grid" aria-hidden="true">
            <i v-for="cell in 36" :key="cell" :class="{ second: cell > 18 }"></i>
          </div>
          <figcaption>输出 C · 两段行</figcaption>
        </figure>
      </div>
      <p>每个线程逐格计算自己负责的行。</p>
    </section>

    <section class="compute-panel" aria-label="CUDA 将线程块分派给多个 SM，每个线程写一个输出元素">
      <h2>CUDA <small>按输出元素分工</small></h2>
      <div class="memory">主机内存 <span class="transfer">⇄</span> 显存 · A、B、C</div>
      <div class="compute-path">
        <div class="gpu-device">
          <small>48 × 48 个线程块分派到多个 SM</small>
          <div class="sm-grid">
            <div v-for="unit in 3" :key="unit" class="unit">
              <strong>SM</strong><span class="execution-lanes" aria-hidden="true"></span>
            </div>
          </div>
        </div>
        <span class="connector" aria-hidden="true">→</span>
        <figure>
          <div class="matrix-grid gpu-grid" aria-hidden="true">
            <i v-for="block in 9" :key="block"></i>
          </div>
          <figcaption>输出 C · 分成小块</figcaption>
        </figure>
      </div>
      <p>每块 16 × 16 个线程，每线程计算一个 C 元素。</p>
    </section>
  </div>
  <p class="takeaway">各个输出元素可以独立计算，GPU 的多个流式多处理器（SM）能同时推进大量同类乘加运算。</p>
  <p class="caption">比较整项任务时，还要计入上传 A、B 和下载 C 的时间。</p>
</template>

<style scoped>
.matrix-comparison { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; }
.compute-panel { padding: 14px; border: 1px solid var(--rule); border-radius: var(--radius); background: var(--field); }
.compute-panel h2 { display: flex; justify-content: space-between; align-items: baseline; gap: 8px; margin: 0 0 10px; }
.compute-panel h2 small, .compute-panel p { color: var(--quiet); font-size: 14px; }
.compute-panel p { margin: 10px 0 0; }
.memory { padding: 4px 9px; border-radius: 6px; background: var(--terminal); color: var(--quiet); font-size: 14px; }
.transfer { padding: 0 4px; color: var(--wait); }
.compute-path { display: grid; grid-template-columns: minmax(0, 1fr) auto auto; align-items: center; gap: 8px; margin-top: 12px; }
.cpu-cores { display: grid; gap: 6px; }
.unit { padding: 3px 7px; border: 1px solid var(--focus); border-radius: 5px; background: var(--focus-wash); }
.unit.second { border-color: var(--cyan); background: var(--terminal); color: var(--cyan); }
.unit strong, .unit span { display: block; white-space: nowrap; }
.unit strong { font-size: 14px; }
.unit span { font-size: 12px; }
.gpu-device { padding: 6px; border: 1px solid var(--rule); border-radius: 6px; }
.gpu-device small { display: block; margin: 0 0 6px; font-size: 12px; text-align: center; }
.sm-grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 4px; text-align: center; }
.execution-lanes { height: 22px; background: repeating-linear-gradient(to bottom, var(--focus) 0 2px, transparent 2px 6px); }
.connector { color: var(--focus); }
figure { margin: 0; text-align: center; }
figcaption { margin-top: 3px; color: var(--quiet); font-size: 12px; }
.matrix-grid { display: grid; width: 82px; aspect-ratio: 1; margin: auto; }
.cpu-grid { grid-template-columns: repeat(6, 1fr); gap: 1px; }
.cpu-grid i { background: var(--focus); opacity: .65; }
.cpu-grid i.second { background: var(--cyan); }
.gpu-grid { grid-template-columns: repeat(3, 1fr); gap: 3px; }
.gpu-grid i {
  border: 1px solid var(--focus);
  background: repeating-linear-gradient(to right, transparent 0 7px, var(--field) 7px 8px),
    repeating-linear-gradient(to bottom, var(--focus-wash) 0 7px, var(--field) 7px 8px);
}
.takeaway { margin: 14px 0 0; }
.takeaway + .caption { margin-top: 4px; }
</style>
