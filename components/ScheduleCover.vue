<script setup lang="ts">
const processes = ['P1', 'P2', 'P3']
</script>

<template>
  <div class="schedule-cover">
    <section class="schedule-panel cpu-schedule">
      <h2>CPU <span>进程轮转</span></h2>
      <div class="schedule-labels" aria-hidden="true">
        <span>就绪队列</span><span>单核心 · 时间片</span>
      </div>
      <div class="cpu-lanes" role="img" aria-label="单核心轮转调度。P1、P2、P3 按顺序轮流运行，每次只有一个进程获得时间片">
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
  display: grid;
  padding: 2px 17px;
  border: 1px solid #50756a;
  border-radius: 8px;
  background: linear-gradient(145deg, #182b2b, #102322);
  --panel-line: #50756a;
  --muted: #b2c7bf;
}
.schedule-panel {
  padding: 13px 0;
}
.cpu-schedule { --signal: #fac779; }
.gpu-schedule {
  border-top: 1px solid var(--panel-line);
  --signal: #7befd3;
  --dispatch-slot: .72s;
  --dispatch-round: calc(8 * var(--dispatch-slot));
}
.schedule-panel h2 {
  margin: 0 0 5px;
  color: var(--signal);
  font: 700 22px/1 var(--mono);
}
.schedule-panel h2 span {
  margin-left: 8px;
  color: var(--ink);
  font: 600 16px/1 var(--sans);
  letter-spacing: .06em;
}
.schedule-labels {
  display: flex;
  justify-content: space-between;
  padding-bottom: 4px;
  color: var(--muted);
  font-size: 13px;
  letter-spacing: .08em;
}
.cpu-lanes { display: grid; gap: 5px; }
.cpu-lane {
  display: grid;
  grid-template-columns: 61px minmax(0, 1fr) 92px;
  align-items: center;
  --cycle: 7.2s;
}
.process, .slice {
  display: grid;
  place-items: center;
  height: 25px;
  border: 1px solid #6b6956;
  background: #201f1a;
  color: var(--signal);
}
.process { font: 700 17px var(--mono); }
.slice { position: relative; overflow: hidden; font-size: 14px; }
.slice :is(.ready, .running) { position: relative; grid-area: 1 / 1; }
.ready { color: var(--muted); }
.slice i { position: absolute; inset: 0; transform-origin: left; background: #594727; }
.cpu-trace {
  position: relative;
  height: 1px;
  margin-inline: 5px;
  background: #827353;
}
.cpu-trace i {
  position: absolute;
  inset: -1px 0;
  transform-origin: left;
  background: var(--signal);
  box-shadow: 0 0 10px var(--signal);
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
  background: #26483f;
}
.dispatch-bus { position: relative; height: 1px; background: var(--panel-line); }
.dispatch-bus::after {
  position: absolute;
  top: -1px;
  right: 0;
  width: 13px;
  height: 3px;
  background: var(--signal);
  box-shadow: 0 0 8px var(--signal);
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
  gap: 5px;
  padding: 6px;
  border: 1px solid #46766b;
  background: #16312e;
  color: var(--signal);
  /* Offset each SM by one dispatch slot. The bus pulse reaches the array 65% into that slot. */
  --dispatch: calc((var(--dispatch-order) - 8 + .65) * var(--dispatch-slot));
}
.sm b { font: 700 13px/1 var(--mono); white-space: nowrap; }
.sm-lanes {
  height: 23px;
  background: repeating-linear-gradient(to bottom, #437a6c 0 4px, transparent 4px 10px);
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
  0%, 61%, 100% { border-color: #46766b; background: #16312e; }
  10%, 47% { border-color: var(--signal); background: #20433b; }
}
@keyframes run-block {
  0%, 6% { transform: scaleX(0); opacity: .9; }
  51% { transform: scaleX(1); opacity: .9; }
  61%, 100% { transform: scaleX(1); opacity: 0; }
}
</style>
