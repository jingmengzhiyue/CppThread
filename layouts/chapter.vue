<script setup lang="ts">
defineProps<{ frontmatter: { chapter: number } }>()

const topics = ['线程与性能', '数据竞争', '线程死锁', 'Oracle 行锁', 'CUDA 编程']
</script>

<template>
  <section
    class="slidev-layout chapter-page"
    :data-chapter="String(frontmatter.chapter).padStart(2, '0')"
  >
    <div class="chapter-content">
      <div class="chapter-index">第 {{ frontmatter.chapter }} 章</div>
      <slot />
    </div>
    <ol class="chapter-route" aria-label="章节进度">
      <li v-for="(topic, index) in topics" :key="topic"
          :aria-current="frontmatter.chapter === index + 1 ? 'step' : undefined">
        {{ topic }}
      </li>
    </ol>
  </section>
</template>
