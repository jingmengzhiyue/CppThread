<script setup lang="ts">
import { useNav } from '@slidev/client'

const props = defineProps<{ step: number }>()
const { next, prev } = useNav()

const operations = [
  { thread: 'A', action: '读', value: 'eax ← 42' },
  { thread: 'B', action: '读', value: 'eax ← 42' },
  { thread: 'A', action: '加', value: 'eax = 42 + 1' },
  { thread: 'B', action: '加', value: 'eax = 42 + 1' },
  { thread: 'A', action: '写', value: 'counter ← 43' },
  { thread: 'B', action: '写', value: 'counter ← 43' },
]

const firstWrite = 5
const lostUpdate = operations.length
</script>

<template>
  <section class="increment-flow" aria-label="两个线程的指令交错流程">
    <div
      class="shared-counter"
      :class="{ 'counter-written': props.step >= firstWrite, 'counter-lost': props.step >= lostUpdate }"
    >
      <span>共享 <code>counter</code></span>
      <div class="counter-controls">
        <strong aria-live="polite">{{ props.step < firstWrite ? 42 : 43 }}</strong>
        <button
          type="button"
          :disabled="props.step >= lostUpdate"
          @click.stop="next()"
          @keydown.right.stop.prevent="next()"
          @keydown.left.stop.prevent="prev()"
        >{{ props.step >= lostUpdate ? '已完成' : '下一步' }}</button>
      </div>
    </div>

    <div class="lane-headings">
      <span>线程 A · 本地 eax</span>
      <span>线程 B · 本地 eax</span>
    </div>

    <ol class="execution-flow" aria-label="从上到下依次执行">
      <li
        v-for="(operation, index) in operations"
        :key="index"
        :class="{
          'lane-b': operation.thread === 'B',
          revealed: props.step > index,
          current: Math.min(props.step, lostUpdate) === index + 1,
          lost: index + 1 === lostUpdate,
        }"
        :aria-hidden="props.step <= index ? 'true' : undefined"
        :aria-current="Math.min(props.step, lostUpdate) === index + 1 ? 'step' : undefined"
      >
        <span class="step-marker">{{ index + 1 }}</span>
        <div class="operation">
          <span class="sr-only">线程 {{ operation.thread }}</span>
          <b>{{ operation.action }}</b>
          <code>{{ operation.value }}</code>
        </div>
      </li>
    </ol>
  </section>
</template>

<style scoped>
.shared-counter {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 4px 12px;
  border: 1px solid var(--rule);
  border-radius: 8px;
  background: var(--terminal);
  transition: background-color .2s, border-color .2s;
}
.shared-counter span { font-size: 14px; }
.shared-counter strong { color: var(--ink); font: 700 24px/1.2 var(--mono); }
.counter-controls { display: flex; align-items: center; gap: 12px; }
.counter-controls button {
  padding: 3px 10px;
  border: 1px solid var(--rule);
  border-radius: 5px;
  color: var(--ink);
  font-size: 13px;
  cursor: pointer;
}
.counter-controls button:focus-visible { outline: 2px solid var(--focus); outline-offset: 2px; }
.counter-controls button:disabled { color: var(--quiet); cursor: default; }
.shared-counter.counter-written { border-color: var(--focus); background: var(--focus-wash); }
.shared-counter.counter-lost { border-color: var(--red); background: var(--red-wash); }
.shared-counter.counter-lost strong { color: var(--red); }

.lane-headings {
  display: flex;
  justify-content: space-between;
  margin-top: 7px;
  color: var(--focus);
  font-size: 13px;
  font-weight: 700;
}
.lane-headings span:last-child { color: var(--cyan); }

.execution-flow {
  --spine-width: 34px;
  position: relative;
  display: grid;
  gap: 3px;
  margin: 4px 0 0;
  padding: 0;
  list-style: none;
}
.execution-flow::before {
  position: absolute;
  inset: 0 auto 2px 50%;
  width: 1px;
  background: var(--rule);
  content: '';
}
.execution-flow li {
  --lane-color: var(--focus);
  --lane-wash: var(--focus-wash);
  --enter: 5px;
  z-index: 1;
  display: grid;
  grid-template-columns: minmax(0, 1fr) var(--spine-width) minmax(0, 1fr);
  align-items: center;
  min-height: 31px;
  margin: 0;
  opacity: 0;
  transition: opacity .22s ease-out;
}
.execution-flow li.revealed { opacity: 1; }
.execution-flow li.lane-b {
  --lane-color: var(--cyan);
  --enter: -5px;
}
.execution-flow li.lost {
  --lane-color: var(--red);
  --lane-wash: var(--red-wash);
}
.step-marker {
  position: relative;
  grid-area: 1 / 2;
  justify-self: center;
  width: 20px;
  height: 20px;
  border: 1px solid var(--rule);
  border-radius: 50%;
  background: var(--terminal);
  color: var(--ink);
  text-align: center;
  font: 600 11px/18px var(--mono);
  transition: border-color .2s, color .2s;
}
.step-marker::after {
  position: absolute;
  top: 50%;
  right: 100%;
  width: 8px;
  height: 1px;
  background: var(--rule);
  content: '';
}
.lane-b .step-marker::after { right: auto; left: 100%; }
.operation {
  display: flex;
  align-items: center;
  grid-area: 1 / 1;
  gap: 8px;
  padding: 3px 8px;
  border: 1px solid var(--rule);
  border-radius: 7px;
  background: var(--field);
  line-height: 1.45;
  translate: var(--enter) 0;
  transition: background-color .2s, border-color .2s, translate .22s ease-out;
}
.lane-b .operation { grid-column: 3; }
.revealed .operation { translate: 0 0; }
.operation b { color: var(--lane-color); font-size: 13px; }
.operation code { padding: 0; background: transparent; font: 14px var(--mono); white-space: nowrap; }
.current .operation { border-color: var(--lane-color); background: var(--lane-wash); }
.current .step-marker { border-color: var(--lane-color); color: var(--lane-color); }
.current .step-marker::after { background: var(--lane-color); }
</style>
