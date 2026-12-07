<script setup lang="ts">
import { computed } from 'vue'
import { useNav } from '@slidev/client'

const props = defineProps<{ step: number }>()

const tables = [
  { name: 'demo_orders', label: '订单' },
  { name: 'demo_invoices', label: '发票' },
]
const records = tables.flatMap(table => [101, 102, 103].map(id => ({ ...table, id })))
const lanes = ['A', 'B'] as const
type Lane = typeof lanes[number]

// This schedule stops when both sessions have issued their first blocked UPDATE.
const schedule = records.slice(0, 4).flatMap((_, index) => [
  { lane: 'A' as const, row: index },
  { lane: 'B' as const, row: records.length - 1 - index },
])
const state = computed(() => {
  const owners: (Lane | undefined)[] = Array(records.length).fill(undefined)
  const requests = { A: -1, B: -1 }
  const waitsFor: Partial<Record<Lane, Lane>> = {}
  for (const { lane, row } of schedule.slice(0, props.step)) {
    requests[lane] = row
    const owner = owners[row]
    if (owner && owner !== lane) waitsFor[lane] = owner
    else owners[row] = lane
  }
  return { owners, requests, waitsFor }
})
const update = computed(() => schedule[Math.min(props.step, schedule.length) - 1])
const target = computed(() => update.value && records[update.value.row])
const deadlocked = computed(() => state.value.waitsFor.A === 'B' && state.value.waitsFor.B === 'A')
const handled = computed(() => props.step > schedule.length)
const { go, next, prev, currentSlideNo } = useNav()

function advance() {
  if (handled.value) return go(currentSlideNo.value, 0)
  return next()
}

function cell(lane: Lane, row: number) {
  const { owners, requests, waitsFor } = state.value
  if (owners[row] === lane) return '持锁'
  if (requests[lane] === row && waitsFor[lane]) return '等待 ' + waitsFor[lane]
  return ''
}
</script>

<template>
  <div class="oracle-demo">
    <section class="tracks" :class="{ deadlocked, alarming: deadlocked && !handled }" aria-label="订单和发票记录的加锁顺序">
      <strong>A ↓ 递增</strong><strong>{{ handled ? '死锁快照' : '目标记录' }}</strong><strong>B ↑ 递减</strong>
      <template v-for="(row, i) in records" :key="row.name + row.id">
        <div class="track-cell" :class="{ boundary: i === 3, held: state.owners[i] === 'A', blocked: state.requests.A === i && state.waitsFor.A }">{{ cell('A', i) }}</div>
        <div class="track-cell resource" :class="{ boundary: i === 3 }">{{ row.label }} {{ row.id }}</div>
        <div class="track-cell" :class="{ boundary: i === 3, held: state.owners[i] === 'B', blocked: state.requests.B === i && state.waitsFor.B }">{{ cell('B', i) }}</div>
      </template>
      <div v-for="lane in lanes" :key="lane" class="cursor"
        :class="{ right: lane === 'B', stopped: deadlocked }"
        :style="{ '--position': Math.max(0, state.requests[lane]), opacity: state.requests[lane] >= 0 ? 1 : 0 }"></div>
    </section>

    <section class="detail" aria-live="polite">
      <header><strong>{{ handled ? 'Oracle 自动处理' : update ? '会话 ' + update.lane + ' · 第 ' + step + ' 步' : '批量更新 · 关闭自动提交' }}</strong>
        <button type="button" @click.stop="advance" @keydown.right.stop.prevent="next()" @keydown.left.stop.prevent="prev()">{{ handled ? '回到开头' : '下一步' }}</button>
      </header>
      <pre><code><b>UPDATE</b> {{ target?.name ?? tables[0].name }}
<b>SET</b> revision = revision + 1
<b>WHERE</b> id = {{ target?.id ?? ':id' }};</code></pre>
      <p v-if="handled">Oracle 自动检测死锁，回滚其中一条语句并返回 <code>ORA-00060</code>。事务此前取得的锁可能仍保留。</p>
      <p v-else-if="deadlocked" class="alarm"><strong>死锁 · A 等 B，B 等 A</strong><br>A 等发票 101，B 等订单 103。</p>
      <p v-else-if="state.waitsFor.A">发票 101 由 B 持锁，A 等待时继续持有订单行锁。</p>
      <p v-else-if="step">两个事务尚未提交，已更新的记录继续持锁。</p>
      <p v-else>每个线程使用独立连接，在一个事务里逐行更新六条记录。</p>
    </section>
  </div>
</template>

<style scoped>
.oracle-demo { display: grid; grid-template-columns: 1.12fr 1fr; gap: 24px; align-items: start; }
.tracks, .detail { background: var(--field); border: 1px solid var(--rule); border-radius: 12px; padding: 12px; }
.tracks {
  --row: 29px;
  position: relative; display: grid; grid-template-columns: repeat(3, 1fr);
  grid-template-rows: 30px repeat(6, var(--row)); text-align: center;
}
.tracks > strong { color: var(--focus); font-size: 15px; }
.tracks > strong:nth-child(2) { color: var(--quiet); }
.track-cell { align-content: center; border-top: 1px solid var(--rule); font: 13px var(--mono); transition: background .3s; }
.track-cell.boundary { border-top: 2px solid var(--muted); }
.resource { color: var(--ink); background: var(--terminal); }
.held { color: var(--focus); background: var(--focus-wash); }
.blocked { color: var(--wait); background: var(--wait-wash); font-weight: 700; }
.deadlocked .blocked { color: var(--red); background: var(--red-wash); outline: 2px solid var(--red); outline-offset: -2px; }
.cursor { position: absolute; left: 17px; top: 51px; width: 9px; height: 9px; border-radius: 50%; background: var(--focus);
  transform: translateY(calc(var(--row) * var(--position))); transition: transform .65s ease-in-out, opacity .25s; }
.cursor.right { left: auto; right: 17px; background: var(--cyan); }
.cursor.stopped { background: var(--red); }
.alarming .cursor.stopped, .alarming .blocked { animation: lock-alert .45s ease-out 3 alternate; }
@keyframes lock-alert { to { box-shadow: inset 0 0 14px var(--red), 0 0 5px var(--red); } }
.detail header { display: flex; justify-content: space-between; align-items: center; gap: 8px; color: var(--focus); font-size: 14px; }
.detail button { padding: 4px 10px; border: 1px solid var(--rule); border-radius: 5px; color: var(--ink); cursor: pointer; }
.detail pre { margin: 10px 0; padding: 8px 12px; background: var(--terminal); font: 15px/1.6 var(--mono); }
.detail pre code { font: inherit; }
.detail pre b { color: var(--cyan); }
.detail p { margin: 0; font-size: 14px; }
.alarm strong { color: var(--red); }
</style>
