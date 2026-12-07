<script setup lang="ts">
const processes = ['P1', 'P2', 'P3']
</script>

<template>
  <div class="schedule-cover">
    <section class="schedule-panel cpu-schedule">
      <h2>CPU <span>进程轮转</span></h2>
      <div class="schedule-labels" aria-hidden="true">
        <span>就绪队列</span><span>单个逻辑 CPU · 简化时间片</span>
      </div>
      <div class="cpu-lanes" role="img" aria-label="单个逻辑 CPU 上的简化轮转调度。P1、P2、P3 依次获得时间片，每个进程仅示意一个线程">
        <div v-for="(process, index) in processes" :key="process" class="cpu-lane"
             :style="{ '--turn': index * 2.4 + 's' }">
          <b class="process">{{ process }}</b>
          <div class="cpu-trace"><i></i></div>
          <span class="slice"><i></i><span class="ready">就绪</span><b class="running">运行</b></span>
        </div>
      </div>
    </section>

    <section class="schedule-panel gpu-schedule">
      <h2>GPU <span>线程块调度</span></h2>
      <div class="schedule-labels" aria-hidden="true">
        <span>待分派线程块</span><span>SM 阵列</span>
      </div>
      <div class="gpu-dispatch" role="img" aria-label="线程块经过分派，多个流式多处理器同时执行不同的线程块">
        <div class="block-feed"><i v-for="block in 3" :key="block"></i></div>
        <div class="dispatch-bus"></div>
        <div class="sm-array">
          <div v-for="unit in 8" :key="unit" class="sm" :style="{ '--dispatch-order': unit - 1 }">
            <b>SM {{ String(unit - 1).padStart(2, '0') }}</b>
            <div class="sm-lanes"></div>
          </div>
        </div>
      </div>
    </section>
  </div>
</template>

<style scoped>
.schedule-cover {
  position: relative;
  display: grid;
  overflow: hidden;
  padding: 18px 20px;
  border: 1px solid color-mix(in oklab, var(--focus) 24%, var(--rule));
  border-radius: 20px;
  background: linear-gradient(145deg, oklch(25% 0.038 220 / .94), oklch(17% 0.028 240 / .96));
  box-shadow: 0 28px 70px oklch(5% 0.025 250 / .38), inset 0 1px oklch(95% 0.02 190 / .06);
  --panel-line: var(--rule);
  --signal: var(--focus);
  --signal-wash: var(--focus-wash);
}
.schedule-cover::before {
  position: absolute;
  top: 0;
  right: 24px;
  left: 24px;
  height: 1px;
  background: linear-gradient(90deg, transparent, var(--focus), var(--cyan), transparent);
  content: "";
}
.schedule-panel {
  padding: 14px 2px;
}
.cpu-schedule {
  --signal: var(--wait);
  --signal-wash: var(--wait-wash);
}
.gpu-schedule {
  margin-top: 8px;
  padding-top: 20px;
  border-top: 1px solid var(--panel-line);
  --dispatch-slot: .72s;
  --dispatch-round: calc(8 * var(--dispatch-slot));
}
.schedule-panel h2 {
  margin: 0 0 8px;
  color: var(--signal);
  font: 700 21px/1 var(--mono);
  letter-spacing: -.02em;
}
.schedule-panel h2 span {
  margin-left: 10px;
  color: var(--ink);
  font: 600 15px/1 var(--sans);
  letter-spacing: .04em;
}
.schedule-labels {
  display: flex;
  justify-content: space-between;
  padding-bottom: 7px;
  color: var(--quiet);
  font: 11px var(--mono);
  letter-spacing: .04em;
}
.cpu-lanes { display: grid; gap: 7px; }
.cpu-lane {
  display: grid;
  grid-template-columns: 58px minmax(0, 1fr) 90px;
  align-items: center;
  --cycle: 7.2s;
}
.process, .slice {
  display: grid;
  place-items: center;
  height: 27px;
  border: 1px solid var(--rule);
  border-radius: 6px;
  background: var(--terminal);
  color: var(--signal);
}
.process { color: var(--signal); font: 700 16px var(--mono); }
.slice { position: relative; overflow: hidden; font-size: 13px; }
.slice :is(.ready, .running) { position: relative; grid-area: 1 / 1; }
.ready { color: var(--wait); }
.slice i { position: absolute; inset: 0; transform-origin: left; background: var(--signal-wash); }
.cpu-trace {
  position: relative;
  height: 1px;
  margin-inline: 5px;
  background: var(--rule);
}
.cpu-trace i {
  position: absolute;
  inset: -1px 0;
  transform-origin: left;
  background: var(--signal);
}
.cpu-lane:first-child .ready,
.cpu-lane:not(:first-child) :is(.cpu-trace i, .slice i, .running) { opacity: 0; }

.gpu-dispatch {
  display: grid;
  grid-template-columns: 36px 50px minmax(0, 1fr);
  align-items: center;
  padding-top: 2px;
}
.block-feed { display: grid; justify-items: center; gap: 6px; }
.block-feed i {
  width: 22px;
  height: 16px;
  border: 1px solid var(--signal);
  border-radius: 4px;
  background: var(--signal-wash);
}
.dispatch-bus { position: relative; height: 1px; background: var(--panel-line); }
.dispatch-bus::after {
  position: absolute;
  top: -1px;
  right: 0;
  width: 13px;
  height: 3px;
  background: var(--signal);
  content: '';
}
.sm-array {
  position: relative;
  display: grid;
  grid-template-columns: repeat(4, minmax(0, 1fr));
  gap: 8px;
  padding-left: 10px;
}
.sm-array::before {
  position: absolute;
  inset: 0 auto 0 0;
  border-left: 1px solid var(--panel-line);
  content: '';
}
.sm {
  display: grid;
  gap: 6px;
  padding: 7px;
  border: 1px solid var(--rule);
  border-radius: 7px;
  background: var(--terminal);
  box-shadow: inset 0 1px oklch(95% 0.02 190 / .035);
  color: var(--signal);
  /* Offset each SM by one dispatch slot. The bus pulse reaches the array 65% into that slot. */
  --dispatch: calc((var(--dispatch-order) - 8 + .65) * var(--dispatch-slot));
}
.sm b { font: 700 13px/1 var(--mono); white-space: nowrap; }
.sm-lanes {
  height: 23px;
  background: repeating-linear-gradient(to bottom, var(--rule) 0 4px, transparent 4px 10px);
}
.sm-lanes::after {
  display: block;
  width: 100%;
  height: 100%;
  transform: scaleX(.72);
  transform-origin: left;
  background: repeating-linear-gradient(to bottom, var(--signal) 0 4px, transparent 4px 10px);
  content: '';
}
.sm:nth-child(3n) .sm-lanes::after { opacity: 0; }

@media (prefers-reduced-motion: no-preference) {
  .cpu-lane .running { animation: show-slice var(--cycle) steps(1) var(--turn) infinite; }
  .cpu-lane .ready { animation: show-ready var(--cycle) steps(1) var(--turn) infinite; }
  .cpu-lane :is(.cpu-trace i, .slice i) { animation: fill-slice var(--cycle) linear var(--turn) infinite; }
  .dispatch-bus::after { animation: dispatch var(--dispatch-slot) linear infinite; }
  .sm { animation: pulse-sm var(--dispatch-round) ease-in-out var(--dispatch) infinite; }
  .sm .sm-lanes::after { animation: run-block var(--dispatch-round) linear var(--dispatch) infinite; }
  .block-feed i:first-child { animation: dispatch-block var(--dispatch-slot) ease-out infinite; }
}

@keyframes show-slice {
  0% { opacity: 1; }
  33.333%, 100% { opacity: 0; }
}
@keyframes show-ready {
  0% { opacity: 0; }
  33.333%, 100% { opacity: 1; }
}
@keyframes fill-slice {
  0% { transform: scaleX(0); opacity: 1; }
  33.32% { transform: scaleX(1); opacity: 1; }
  33.333%, 100% { transform: scaleX(1); opacity: 0; }
}
@keyframes dispatch {
  0%, 12% { transform: translateX(-37px); opacity: 0; }
  22% { opacity: 1; }
  65% { transform: translateX(0); opacity: 1; }
  80%, 100% { transform: translateX(0); opacity: 0; }
}
@keyframes dispatch-block {
  0%, 18% { transform: translateX(0); opacity: 1; }
  43% { transform: translateX(12px); opacity: .2; }
  44% { transform: translateX(0); opacity: .2; }
  82%, 100% { opacity: 1; }
}
@keyframes pulse-sm {
  0%, 61%, 100% { border-color: var(--rule); background: var(--terminal); }
  10%, 47% { border-color: var(--signal); background: var(--signal-wash); }
}
@keyframes run-block {
  0%, 6% { transform: scaleX(0); opacity: .9; }
  51% { transform: scaleX(1); opacity: .9; }
  61%, 100% { transform: scaleX(1); opacity: 0; }
}
</style>
