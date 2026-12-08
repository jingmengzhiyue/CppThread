<template>
  <figure class="kernel-example">
    <div class="matrix-example" role="img" aria-label="A 的第一行为 1、2，B 的第二列为 6、8，对应 C 的第一行第二列为 22">
      <div class="matrix"><b>A</b><div class="matrix-cells"><span class="selected">1</span><span class="selected">2</span><span>3</span><span>4</span></div></div>
      <span>×</span>
      <div class="matrix"><b>B</b><div class="matrix-cells"><span>5</span><span class="selected">6</span><span>7</span><span class="selected">8</span></div></div>
      <span>=</span>
      <div class="matrix"><b>C</b><div class="matrix-cells"><span>19</span><span class="answer">22</span><span>43</span><span>50</span></div></div>
    </div>
    <figcaption><code>C[0, 1] = 1 × 6 + 2 × 8 = 22</code></figcaption>
  </figure>
</template>
