<script setup lang="ts">
import { useIsSlideActive, useNav } from "@slidev/client";
import { usePreferredReducedMotion } from "@vueuse/core";
import { computed, ref, watch } from "vue";

const threads = [
  { task: "响应输入", wait: 3, initialWait: 0 },
  { task: "拼写检查", wait: 0, initialWait: 0 },
  { task: "页面排版", wait: 0, initialWait: 0 },
  { task: "自动保存", wait: 4, initialWait: 2 },
];
const statusLabels = {
  ready: "就绪 Ready",
  running: "运行 Running",
  blocked: "阻塞 Blocked",
};
const cpuCount = ref<1 | 2>(1);
const running = ref<(number | null)[]>([]);
const blocked = ref<number[]>([]);
let readyQueue: number[] = [];
const onSlide = useIsSlideActive();
const { next, prev } = useNav();
const motion = usePreferredReducedMotion();
const playing = ref(motion.value !== "reduce");

const runningThreads = computed(() =>
  running.value.filter((thread) => thread !== null),
);
const states = computed(() =>
  threads.map((_, index) =>
    runningThreads.value.includes(index)
      ? "running"
      : blocked.value[index] > 0
        ? "blocked"
        : "ready",
  ),
);

function dispatch() {
  running.value = Array.from(
    { length: cpuCount.value },
    () => readyQueue.shift() ?? null,
  );
}

function reset() {
  blocked.value = threads.map((thread) => thread.initialWait);
  readyQueue = threads.flatMap((thread, index) =>
    thread.initialWait ? [] : [index],
  );
  dispatch();
}

function switchCpus(count: 1 | 2) {
  if (count === cpuCount.value) return;
  cpuCount.value = count;
  reset();
}

function step() {
  // 先处理已等待的线程。刚阻塞的线程从下一步才开始扣减等待时间。
  blocked.value = blocked.value.map((remaining, index) => {
    if (remaining === 1) readyQueue.push(index);
    return Math.max(0, remaining - 1);
  });
  for (const thread of runningThreads.value) {
    const wait = threads[thread].wait;
    if (wait > 0) blocked.value[thread] = wait;
    else readyQueue.push(thread);
  }
  dispatch();
}

function routeStyle(thread: number) {
  const origin = ((thread + 0.5) * 100) / threads.length;
  return {
    left: Math.min(origin, 50) + "%",
    width: Math.abs(origin - 50) + "%",
  };
}

reset();

watch(motion, (value) => {
  if (value === "reduce") playing.value = false;
});

watch(
  [onSlide, playing, cpuCount],
  ([visible, autoplay], _, onCleanup) => {
    if (!visible || !autoplay) return;
    const timer = window.setInterval(step, 100);
    onCleanup(() => window.clearInterval(timer));
  },
  { immediate: true },
);
</script>

<template>
  <section class="thread-scheduling" aria-label="逻辑 CPU 线程调度示意">
    <header
      class="thread-scheduling-header"
      @keydown.right.stop.prevent="next()"
      @keydown.left.stop.prevent="prev()"
    >
      <strong>文档进程</strong>
      <div class="thread-controls">
        <div class="thread-mode" role="group" aria-label="逻辑 CPU 数量">
          <button
            type="button"
            :aria-pressed="cpuCount === 1"
            @click="switchCpus(1)"
          >
            1 个逻辑 CPU
          </button>
          <button
            type="button"
            :aria-pressed="cpuCount === 2"
            @click="switchCpus(2)"
          >
            2 个逻辑 CPU
          </button>
        </div>
        <button type="button" @click="playing = !playing">
          {{ playing ? "暂停" : "播放" }}
        </button>
      </div>
    </header>
    <div class="thread-cards" role="list" aria-label="进程中的线程">
      <div
        v-for="(thread, index) in threads"
        :key="thread.task"
        class="thread-card"
        role="listitem"
        :data-state="states[index]"
      >
        <b>T{{ index + 1 }}</b>
        <span>{{ thread.task }}</span>
        <span class="thread-state">{{ statusLabels[states[index]] }}</span>
      </div>
    </div>
    <div
      class="thread-routes"
      :class="{ 'has-running': runningThreads.length }"
      aria-hidden="true"
    >
      <div
        v-for="thread in runningThreads"
        :key="thread"
        class="thread-route"
        :class="{ 'from-right': thread >= threads.length / 2 }"
        :style="routeStyle(thread)"
      ></div>
    </div>
    <div class="thread-scheduler">操作系统调度器</div>
    <div
      class="thread-wire"
      :class="{ 'is-idle': !runningThreads.length }"
      aria-hidden="true"
    ></div>
    <div class="thread-cpus" :class="{ 'is-dual': cpuCount === 2 }">
      <div
        v-for="(thread, index) in running"
        :key="index"
        class="thread-cpu"
        :class="{ 'is-idle': thread === null }"
      >
        逻辑 CPU {{ index }}
        <b>{{ thread === null ? "空闲" : "运行 T" + (thread + 1) }}</b>
      </div>
    </div>
  </section>
</template>

<style scoped>
.thread-scheduling {
  --wire: var(--focus);
  padding: 18px 18px 20px;
  border: 1px solid color-mix(in oklab, var(--focus) 20%, var(--rule));
  border-radius: 16px;
  background: linear-gradient(145deg, oklch(25% 0.038 225 / .96), oklch(18% 0.028 240 / .96));
  box-shadow: 0 20px 48px oklch(5% 0.025 250 / .24), inset 0 1px oklch(95% 0.02 190 / .05);
  color: var(--ink);
}
.thread-scheduling-header {
  display: flex;
  align-items: center;
  justify-content: space-between;
  margin-bottom: 12px;
}
.thread-controls,
.thread-mode {
  display: flex;
  gap: 5px;
}
.thread-controls {
  gap: 12px;
}
.thread-scheduling-header button {
  padding: 3px 9px;
  border: 1px solid var(--rule);
  border-radius: 6px;
  background: var(--terminal);
  color: var(--quiet);
  font-size: 12px;
  transition: border-color .18s ease, background .18s ease, color .18s ease;
}
.thread-scheduling-header button:hover { border-color: var(--focus); color: var(--ink); }
.thread-scheduling-header button[aria-pressed="true"] {
  border-color: var(--focus);
  background: var(--focus);
  color: var(--terminal);
  box-shadow: 0 0 16px oklch(85% 0.135 175 / .12);
}
.thread-scheduling-header button:focus-visible {
  outline: 2px solid var(--wire);
  outline-offset: 2px;
}
.thread-cards {
  display: grid;
  grid-template-columns: repeat(4, minmax(0, 1fr));
  gap: 8px;
}
.thread-card {
  display: grid;
  justify-items: center;
  gap: 2px;
  padding: 8px 0;
  border: 1px solid var(--rule);
  border-radius: 8px;
  background: var(--terminal);
  box-shadow: inset 0 1px oklch(95% 0.02 190 / .035);
  font-size: 14px;
  transition: border-color .18s ease, background .18s ease, color .18s ease;
}
.thread-card b {
  font-family: var(--mono);
}
.thread-state {
  color: var(--quiet);
  font-size: 13px;
}
.thread-card[data-state="running"] {
  border-color: var(--wire);
  background: var(--focus-wash);
  color: var(--focus);
}
.thread-card[data-state="running"] .thread-state {
  color: var(--focus);
}
.thread-card[data-state="blocked"] {
  border-style: dashed;
  border-color: var(--wait);
  background: var(--wait-wash);
  color: var(--wait);
}
.thread-card[data-state="blocked"] .thread-state {
  color: inherit;
}
.thread-routes {
  position: relative;
  height: 40px;
}
.thread-route {
  position: absolute;
  top: 0;
  height: 25px;
  border-left: 2px solid var(--wire);
  border-bottom: 2px solid var(--wire);
}
.thread-route.from-right {
  border-left: 0;
  border-right: 2px solid var(--wire);
}
.thread-routes.has-running::after {
  content: "";
  position: absolute;
  inset: 23px auto 0 50%;
  width: 2px;
  background: var(--wire);
  translate: -1px 0;
}
.thread-scheduler {
  padding: 8px 0;
  border: 1px solid color-mix(in oklab, var(--focus) 40%, var(--rule));
  border-radius: 8px;
  background: linear-gradient(90deg, var(--focus-wash), oklch(25% 0.05 200 / .8), var(--focus-wash));
  color: var(--ink);
  text-align: center;
  font-size: 15px;
  font-weight: 700;
  letter-spacing: .02em;
}
.thread-wire {
  width: 2px;
  height: 10px;
  margin: auto;
  background: var(--wire);
}
.thread-wire.is-idle {
  visibility: hidden;
}
.thread-cpus {
  position: relative;
  display: grid;
  width: max-content;
  margin-inline: auto;
  padding-top: 10px;
}
.thread-cpus.is-dual {
  grid-template-columns: repeat(2, minmax(0, 1fr));
  width: 82%;
}
.thread-cpus.is-dual::before {
  content: "";
  position: absolute;
  inset: 0 25% auto;
  height: 2px;
  background: var(--wire);
}
.thread-cpu {
  position: relative;
  margin-inline: 6px;
  padding: 7px 10px;
  border: 1px solid var(--wire);
  border-radius: 8px;
  background: var(--terminal);
  text-align: center;
  font-size: 14px;
}
.thread-cpu::before {
  content: "";
  position: absolute;
  left: 50%;
  bottom: 100%;
  width: 2px;
  height: 11px;
  background: var(--wire);
  translate: -1px 0;
}
.thread-cpu.is-idle {
  border-color: var(--rule);
}
.thread-cpu.is-idle::before {
  background: var(--rule);
}
.thread-cpu b {
  margin-left: 5px;
  color: var(--focus);
}
</style>
