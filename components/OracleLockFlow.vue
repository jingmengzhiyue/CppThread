<script setup lang="ts">
import { computed, ref, watch } from 'vue'
import { useIsSlideActive, useNav } from '@slidev/client'

const props = defineProps<{ step: number }>()

const updates = [
  { session: 'A', row: 1 },
  { session: 'B', row: 2 },
  { session: 'A', row: 2 },
  { session: 'B', row: 1 },
]

const update = computed(() => updates[Math.min(props.step, updates.length) - 1])
const waiting = computed(() => props.step >= 3)
const deadlocked = computed(() => props.step >= updates.length)
const active = useIsSlideActive()
const { go, next, prev, currentSlideNo } = useNav()
const playing = ref(false)

async function togglePlayback() {
  if (!playing.value && (!props.step || deadlocked.value))
    await go(currentSlideNo.value, 1)
  playing.value = !playing.value
}

watch([playing, active, () => props.step], ([play, visible, step], _, cleanup) => {
  if (!visible || step >= updates.length) playing.value = false
  if (!play || !visible || step >= updates.length) return
  const timer = setTimeout(() => {
    go(currentSlideNo.value, step + 1)
    if (step + 1 === updates.length) playing.value = false
  }, 1800)
  cleanup(() => clearTimeout(timer))
})
</script>

<template>
  <div class="oracle-flow">
    <div class="order-map" aria-label="两个事务按相反的 id 顺序更新相同行">
      <div v-for="(session, index) in ['A', 'B']" :key="session" class="order-lane"
        :class="{ descending: index, executing: update?.session === session }">
        <strong>{{ session }} · {{ index ? '递减' : '递增' }}</strong>
        <span>行 1</span>
        <div class="order-path" :key="step" :class="{ moving: !step || update?.session === session }">
          <i aria-hidden="true"></i>
        </div>
        <span>行 2</span>
      </div>
      <button type="button" @click.stop="togglePlayback"
        @keydown.right.stop.prevent="playing = false; next()"
        @keydown.left.stop.prevent="playing = false; prev()">
        {{ playing ? '暂停演示' : deadlocked ? '重播动画' : '播放动画' }}
      </button>
    </div>
    <section class="oracle-sql" aria-label="当前执行的 SQL">
      <div class="sql-heading">
        <span>更新语句</span>
        <strong>{{ update ? `会话 ${update.session} · 第 ${Math.min(step, updates.length)} 步` : '关闭自动提交' }}</strong>
      </div>
      <pre><code><span class="keyword">UPDATE</span> slidev_deadlock_demo
<span class="keyword">SET</span> value = value + 1
<span :key="step" class="row-filter" :class="{ selected: update }"><span class="keyword">WHERE</span> id = <b>{{ update?.row ?? ':id' }}</b>;</span></code></pre>
      <p><code>SET</code> 把值加 1，<code>WHERE</code> 指定要更新的行。</p>
    </section>

    <section
      class="lock-flow"
      :class="{ deadlocked }"
      aria-label="两个会话持有的行锁与相互等待的方向"
      aria-live="polite"
    >
      <div class="lock-graph">
        <div class="session-lock" :class="{ held: step >= 1 }">
          <h2>会话 A</h2>
          <span>{{ step >= 1 ? '持有行 1' : '尚未持锁' }}</span>
        </div>

        <div class="session-dependencies">
          <div class="wait-arrow" :class="{ shown: waiting }" :aria-hidden="!waiting">
            <span>等行 2</span>
            <span aria-hidden="true" class="shaft"></span>
          </div>
          <div class="wait-arrow reverse" :class="{ shown: deadlocked }" :aria-hidden="!deadlocked">
            <span>等行 1</span>
            <span aria-hidden="true" class="shaft"></span>
          </div>
        </div>

        <div class="session-lock" :class="{ held: step >= 2 }">
          <h2>会话 B</h2>
          <span>{{ step >= 2 ? '持有行 2' : '尚未持锁' }}</span>
        </div>
      </div>

      <div class="flow-status" :class="{ waiting }">
        <template v-if="deadlocked">
          <strong>形成等待环</strong><code>ORA-00060</code>
          <span>Oracle 回滚其中一条语句。</span>
        </template>
        <span v-else-if="waiting">A 保留行 1 的锁，等 B 释放行 2。</span>
        <span v-else-if="step === 2">双方各持一把行锁，下一条 UPDATE 都要访问对方持有的行。</span>
        <span v-else-if="step === 1">A 已更新行 1，事务尚未提交。</span>
        <span v-else>两个事务将更新相同的两行。</span>
      </div>
    </section>
  </div>
</template>

<style scoped>
.oracle-flow {
  display: grid;
  grid-template-columns: minmax(0, .9fr) minmax(0, 1.1fr);
  align-items: start;
  gap: 12px 24px;
}
.order-map {
  grid-column: 1 / -1;
  display: grid;
  grid-template-columns: 1fr auto;
  align-items: center;
  gap: 4px 28px;
}
.order-lane {
  grid-column: 1;
  display: grid;
  grid-template-columns: 85px auto 1fr auto;
  align-items: center;
  gap: 12px;
  color: var(--focus);
  font-size: 15px;
}
.order-lane.descending { color: var(--cyan); }
.order-lane.executing strong { text-decoration: underline; text-underline-offset: 4px; }
.order-path { position: relative; height: 2px; background: currentColor; }
.order-path::after {
  content: ''; position: absolute; right: 0; top: -3px; width: 8px; height: 8px;
  border-right: 2px solid; border-top: 2px solid; transform: rotate(45deg);
}
.descending .order-path { transform: scaleX(-1); }
.order-path i { display: none; }
@media (prefers-reduced-motion: no-preference) {
  .order-path.moving i {
    display: block; position: absolute; top: -4px; width: 10px; height: 10px;
    border-radius: 50%; background: currentColor; box-shadow: 0 0 8px currentColor;
    animation: travel-order 1.65s ease-in-out infinite;
  }
}
@keyframes travel-order {
  0% { left: 0; opacity: 0; }
  12%, 85% { opacity: 1; }
  100% { left: calc(100% - 10px); opacity: 0; }
}
.order-map button {
  grid-column: 2; grid-row: 1 / 3; padding: 5px 12px; border: 1px solid var(--rule);
  border-radius: 6px; color: var(--ink); background: var(--field); cursor: pointer;
}
.order-lane.executing .order-path.moving i { animation-iteration-count: 1; }
.oracle-sql, .lock-flow {
  padding: 15px;
  border: 1px solid var(--rule);
  border-radius: var(--radius);
  background: var(--field);
}
.sql-heading {
  display: flex;
  justify-content: space-between;
  gap: 8px;
  color: var(--quiet);
  font-size: 14px;
}
.sql-heading strong { color: var(--focus); }
.oracle-sql pre {
  margin: 10px 0;
  padding: 11px 13px;
  border-radius: 8px;
  background: var(--terminal);
  color: var(--ink);
  font: 15px/1.75 var(--mono);
}
.oracle-sql pre code { font: inherit; }
.keyword { color: var(--cyan); }
.row-filter { display: block; }
.row-filter b { color: var(--wait); }
.row-filter.selected {
  padding-left: 7px;
  border-left: 2px solid var(--focus);
  background: var(--focus-wash);
  animation: reveal-row .22s ease-out;
}
@keyframes reveal-row {
  from { opacity: .55; translate: 4px 0; }
}
.oracle-sql p { margin: 0; font-size: 14px; color: var(--quiet); }

.lock-graph {
  display: grid;
  grid-template-columns: 1fr 1.2fr 1fr;
  align-items: center;
  gap: 8px;
}
.session-lock {
  padding: 12px 6px;
  border: 1px solid var(--rule);
  border-radius: 8px;
  background: var(--terminal);
  text-align: center;
  color: var(--quiet);
  font-size: 14px;
  transition: border-color .22s, background-color .22s, color .22s;
}
.session-lock h2 { margin: 0 0 5px; font-size: 17px; }
.session-lock.held {
  border-color: var(--focus);
  background: var(--focus-wash);
  color: var(--ink);
}
.session-dependencies { display: grid; gap: 9px; }
.wait-arrow {
  display: grid;
  gap: 3px;
  opacity: 0;
  color: var(--wait);
  text-align: center;
  font-size: 13px;
  line-height: 1.2;
  transition: opacity .22s, color .22s;
}
.wait-arrow.shown { opacity: 1; }
.deadlocked .wait-arrow { color: var(--red); }
.shaft {
  position: relative;
  height: 1px;
  margin: 0 3px 4px;
  background: currentColor;
  transform: scaleX(.1);
  transform-origin: left;
  transition: transform .24s ease-out;
}
.reverse .shaft { transform-origin: right; }
.shown .shaft { transform: scaleX(1); }
.shaft::after {
  position: absolute;
  top: -3px;
  right: 0;
  width: 7px;
  height: 7px;
  border-top: 1px solid;
  border-right: 1px solid;
  transform: rotate(45deg);
  content: '';
}
.reverse .shaft::after { right: auto; left: 0; transform: rotate(-135deg); }

.flow-status {
  display: flex;
  flex-wrap: wrap;
  align-content: start;
  align-items: baseline;
  gap: 4px 9px;
  min-height: 52px;
  margin-top: 12px;
  color: var(--quiet);
  font-size: 14px;
}
.flow-status.waiting { color: var(--wait); }
.deadlocked .flow-status { color: var(--red); }
.lock-flow.deadlocked .flow-status code { color: var(--red); }
.deadlocked .flow-status span { width: 100%; color: var(--quiet); }
</style>
