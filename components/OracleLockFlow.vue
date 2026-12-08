<script setup lang="ts">
import { computed } from 'vue'
import { useNav } from '@slidev/client'

const props = defineProps<{ step: number }>()

const records = [
  { ypos: 101, temperature: 820 },
  { ypos: 103, temperature: 840 },
]
const lanes = ['A', 'B'] as const
type Lane = typeof lanes[number]

// The demo lets both sessions lock their first YPOS before either goes on.
const schedule = [
  { lane: 'A', row: 0 },
  { lane: 'B', row: 1 },
  { lane: 'A', row: 1 },
  { lane: 'B', row: 0 },
] as const
const state = computed(() => {
  const owners: (Lane | undefined)[] = Array(records.length).fill(undefined)
  const temperatures = records.map(record => record.temperature)
  const requests = { A: -1, B: -1 }
  const waitsFor: Partial<Record<Lane, Lane>> = {}
  for (const { lane, row } of schedule.slice(0, props.step)) {
    requests[lane] = row
    const owner = owners[row]
    if (owner && owner !== lane) waitsFor[lane] = owner
    else {
      owners[row] = lane
      temperatures[row] += lane === 'A' ? 1 : -1
    }
  }
  return { owners, temperatures, requests, waitsFor }
})
const update = computed(() => schedule[Math.min(props.step, schedule.length) - 1])
const target = computed(() => update.value && records[update.value.row])
const deadlocked = computed(() => state.value.waitsFor.A === 'B' && state.value.waitsFor.B === 'A')
const { next, prev } = useNav()

function cell(lane: Lane, row: number) {
  const { owners, requests, waitsFor } = state.value
  if (owners[row] === lane) return '持锁'
  if (requests[lane] === row && waitsFor[lane]) return '等待 ' + waitsFor[lane]
  return ''
}
</script>

<template>
  <div class="oracle-demo">
    <section class="tracks" :class="{ deadlocked }" aria-label="按 YPOS 更新温度时的行锁">
      <strong>A ↓ 升序</strong><strong>{{ deadlocked ? '死锁快照' : '位置与温度' }}</strong><strong>B ↑ 降序</strong>
      <template v-for="(row, i) in records" :key="row.ypos">
        <div class="track-cell" :class="{ held: state.owners[i] === 'A', blocked: state.requests.A === i && state.waitsFor.A }">{{ cell('A', i) }}</div>
        <div class="track-cell resource">
          <strong>YPOS = {{ row.ypos }}</strong>
          <span>TC_UP1 {{ row.temperature }}<template v-if="state.owners[i]"> → {{ state.temperatures[i] }}</template></span>
        </div>
        <div class="track-cell" :class="{ held: state.owners[i] === 'B', blocked: state.requests.B === i && state.waitsFor.B }">{{ cell('B', i) }}</div>
      </template>
      <div v-for="lane in lanes" :key="lane" class="cursor"
        :class="{ right: lane === 'B', stopped: deadlocked }"
        :style="{ '--position': Math.max(0, state.requests[lane]), opacity: state.requests[lane] >= 0 ? 1 : 0 }"></div>
    </section>

    <section class="detail" aria-live="polite">
      <header><strong>{{ update ? '会话 ' + update.lane + ' · 第 ' + step + ' 步' : '按位置更新温度' }}</strong>
        <button type="button" @click.stop="next()" @keydown.right.stop.prevent="next()" @keydown.left.stop.prevent="prev()">{{ deadlocked ? '下一页' : '下一步' }}</button>
      </header>
      <pre><code><b>UPDATE</b> FCE.TRACK_MATERIAL1
<b>SET</b> TC_UP1 = NVL(TC_UP1, 0) {{ update?.lane === 'B' ? '-' : '+' }} 1
<b>WHERE</b> YPOS = {{ target?.ypos ?? ':ypos' }};</code></pre>
      <p v-if="deadlocked" class="alarm">
        <strong>死锁 · A 等 B，B 等 A</strong><br>
        <span class="auto-response">Oracle 检测到死锁后自动回滚一条语句并返回 <code>ORA-00060</code>。此前取得的锁可能仍保留。</span>
      </p>
      <p v-else-if="state.waitsFor.A">A 等 B 释放 YPOS = 103 的行锁，同时继续持有 YPOS = 101 的行锁。</p>
      <p v-else-if="step">已更新的位置继续持锁，温度变更尚未提交。</p>
      <p v-else>两个独立会话按相反顺序更新。每条 UPDATE 修改同一 YPOS 下的所有行。</p>
    </section>
  </div>
</template>

<style scoped>
.oracle-demo { display: grid; grid-template-columns: 1.12fr 1fr; gap: 24px; align-items: start; }
.tracks, .detail { background: var(--field); border: 1px solid var(--rule); border-radius: 12px; padding: 12px; }
.tracks {
  --row: 58px;
  position: relative; display: grid; grid-template-columns: repeat(3, 1fr);
  grid-template-rows: 30px; grid-auto-rows: var(--row); text-align: center;
}
.tracks > strong { color: var(--focus); font-size: 15px; }
.tracks > strong:nth-child(2) { color: var(--quiet); }
.track-cell { align-content: center; border-top: 1px solid var(--rule); font: 13px var(--mono); transition: background .3s; }
.resource { color: var(--ink); background: var(--terminal); }
.resource span { display: block; margin-top: 4px; color: var(--quiet); white-space: nowrap; }
.held { color: var(--focus); background: var(--focus-wash); }
.blocked { color: var(--wait); background: var(--wait-wash); font-weight: 700; }
.deadlocked .blocked { color: var(--red); background: var(--red-wash); outline: 2px solid var(--red); outline-offset: -2px; }
.cursor { position: absolute; left: 17px; top: calc(42px + (var(--row) - 9px) / 2); width: 9px; height: 9px; border-radius: 50%; background: var(--focus);
  transform: translateY(calc(var(--row) * var(--position))); transition: transform .65s ease-in-out, opacity .25s; }
.cursor.right { left: auto; right: 17px; background: var(--cyan); }
.cursor.stopped { background: var(--red); }
.deadlocked .cursor.stopped, .deadlocked .blocked { animation: lock-alert .45s ease-out 3 alternate; }
@keyframes lock-alert { to { box-shadow: inset 0 0 14px var(--red), 0 0 5px var(--red); } }
.detail header { display: flex; justify-content: space-between; align-items: center; gap: 8px; color: var(--focus); font-size: 14px; }
.detail button { padding: 4px 10px; border: 1px solid var(--rule); border-radius: 5px; color: var(--ink); cursor: pointer; }
.detail pre { margin: 10px 0; padding: 8px 12px; background: var(--terminal); font: 15px/1.6 var(--mono); }
.detail pre code { font: inherit; }
.detail pre b { color: var(--cyan); }
.detail p { margin: 0; font-size: 14px; }
.alarm strong { color: var(--red); }
.auto-response code { white-space: nowrap; }
@media (prefers-reduced-motion: no-preference) {
  .auto-response { animation: show-response .22s ease-out .35s both; }
}
@keyframes show-response { from { opacity: 0; } }
</style>
