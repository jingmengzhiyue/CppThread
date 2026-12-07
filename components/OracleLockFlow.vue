<script setup lang="ts">
import { computed, ref, watch } from 'vue'
import { useIsSlideActive, useNav } from '@slidev/client'

const props = defineProps<{ step: number }>()

const tables = [
  { name: 'demo_orders', label: '订单' },
  { name: 'demo_invoices', label: '发票' },
]
const records = tables.flatMap(table => [101, 102, 103].map(id => ({ ...table, id })))
const lockStep = records.length + 2
const solutionStep = lockStep + 1
const solution = computed(() => props.step >= solutionStep)
const deadlocked = computed(() => props.step === lockStep)
const session = computed(() => props.step % 2 ? 'A' : 'B')

// A visits the list from the top. B visits the same list from the bottom.
function position(lane: string) {
  return lane === 'A'
    ? Math.ceil(props.step / 2) - 1
    : records.length - Math.floor(props.step / 2)
}

const target = computed(() => records[solution.value ? 0 : position(session.value)])
function cell(lane: string, index: number) {
  if (solution.value) return index === 0 ? (lane === 'A' ? '持锁' : '等待 A') : ''
  const cursor = position(lane)
  if (lane === 'A' ? index > cursor : index < cursor) return ''
  const blocked = lane === 'A' ? index >= records.length / 2 : index < records.length / 2
  if (blocked) return deadlocked.value ? '死锁 · 停住' : '等待对方'
  return '持锁'
}
const active = useIsSlideActive()
const { go, next, prev, currentSlideNo } = useNav()
const playing = ref(false)

async function togglePlayback() {
  if (!playing.value && (!props.step || solution.value))
    await go(currentSlideNo.value, 1)
  playing.value = !playing.value
}

watch([playing, active, () => props.step], ([play, visible, step], _, cleanup) => {
  if (!visible || step >= solutionStep) playing.value = false
  if (!play || !visible || step >= solutionStep) return
  const timer = setTimeout(() => {
    go(currentSlideNo.value, step + 1)
    if (step + 1 === solutionStep) playing.value = false
  }, step === lockStep ? 3800 : 1600)
  cleanup(() => clearTimeout(timer))
})
</script>

<template>
  <div class="oracle-demo">
    <section class="tracks" :class="{ deadlocked }" aria-label="订单和发票记录的加锁顺序">
      <strong>A ↓ 递增</strong><strong>目标记录</strong><strong>{{ solution ? 'B ↓ 递增' : 'B ↑ 递减' }}</strong>
      <template v-for="(row, i) in records" :key="row.name + row.id">
        <div v-for="lane in ['A', 'row', 'B']" :key="lane"
          :class="['track-cell', { boundary: i === 3, resource: lane === 'row',
            held: lane !== 'row' && cell(lane, i) === '持锁',
            blocked: lane !== 'row' && cell(lane, i) && cell(lane, i) !== '持锁' }]">
          {{ lane === 'row' ? row.label + ' ' + row.id : cell(lane, i) }}
        </div>
      </template>
      <div v-for="lane in ['A', 'B']" :key="lane" class="cursor"
        :class="{ right: lane === 'B', stopped: deadlocked }"
        :style="{ '--position': solution ? 0 : position(lane), opacity: step >= (lane === 'A' ? 1 : 2) ? 1 : 0 }"></div>
    </section>

    <section class="detail" aria-live="polite">
      <header><strong>{{ solution ? '修复 · 统一顺序' : step ? '会话 ' + session + ' · 第 ' + step + ' 步' : '批量更新 · 关闭自动提交' }}</strong>
        <button type="button" @click.stop="togglePlayback" @keydown.right.stop.prevent="playing = false; next()" @keydown.left.stop.prevent="playing = false; prev()">{{ playing ? '暂停' : solution ? '重播' : '播放动画' }}</button>
      </header>
      <pre><code><b>UPDATE</b> {{ target?.name ?? tables[0].name }}
<b>SET</b> revision = revision + 1
<b>WHERE</b> id = {{ target?.id ?? ':id' }};</code></pre>
      <p v-if="solution">两条路径都先更新订单，再更新发票，各表内按 id 递增。B 在第一行等待，A 可继续更新并提交。</p>
      <p v-else-if="deadlocked" class="alarm"><strong>双向等待 · ORA-00060</strong><br>Oracle 回滚其中一条语句。演示中先回滚报错事务，再回滚解除阻塞的一侧。</p>
      <p v-else-if="step === lockStep - 1">A 等 B 释放发票 101，同时仍持有三条订单记录的锁。</p>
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
.cursor.stopped { background: var(--red); animation: lock-alert .55s ease-out 3 alternate; }
@keyframes lock-alert { to { box-shadow: 0 0 0 5px var(--red-wash); } }
.detail header { display: flex; justify-content: space-between; align-items: center; gap: 8px; color: var(--focus); font-size: 14px; }
.detail button { padding: 4px 10px; border: 1px solid var(--rule); border-radius: 5px; color: var(--ink); cursor: pointer; }
.detail pre { margin: 10px 0; padding: 8px 12px; background: var(--terminal); font: 15px/1.6 var(--mono); }
.detail pre code { font: inherit; }
.detail pre b { color: var(--cyan); }
.detail p { margin: 0; font-size: 14px; }
.alarm strong { color: var(--red); }
</style>
