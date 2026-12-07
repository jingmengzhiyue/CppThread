# Slidev 设计审查

当前目录没有 Git 元数据，编辑前读取了源文件并保存基线。检查范围包括 slides.md 的全部 22 页、章节布局、CSS、Shiki、默认主题与 UnoCSS、内嵌 Vue 循环、两张 Mermaid 图、构建脚本、分步动画及演讲备注。本项目没有分拆 Markdown、独立 UnoCSS 配置、组件目录、图片资源、部署配置或 KaTeX 公式。CUDA 坐标是原生等宽文本。

PPT Master 6.10.1 的完整性脚本通过。参考其 Swiss Minimal、Editorial、Technical Deep Dive、页面节奏和视觉审查规范，将版式与审查方法应用到现有 Slidev。渲染使用 Chromium。没有执行 PPTX 生成流程，也没有使用付费 API。

## 渲染前后对照

[优化前总览](build/qa/master-before/overview.png) · [优化后总览](build/qa/master-after/overview.png)

截图均为 1280 × 720，全部可见步骤展开。以下逐页链接指向原始 PNG。

| 页 | 基线发现 | 优化和复查 | 截图 |
| --- | --- | --- | --- |
| 1 · 封面 | 矩阵与正文间的联系主要依赖图例 | 给图加上输出对象标题，深色配色同时编码上下两半 | [前](build/qa/master-before/slide-1.png) · [后](build/qa/master-after/slide-1.png) |
| 2 · 线程与并行性能 | 大幅留白只交代当前标题 | 增加五章索引并强调当前章 | [前](build/qa/master-before/slide-2.png) · [后](build/qa/master-after/slide-2.png) |
| 3 · 启动线程 | 右侧两步和补充说明权重接近 | 用两条阅读轴组织启动与等待，增大代码字号 | [前](build/qa/master-before/slide-3.png) · [后](build/qa/master-after/slide-3.png) |
| 4 · 按行分工 | 上半区和下半区接近普通文本 | 两组平直的色面对应两个输出区间，代码仍可逐步追踪 | [前](build/qa/master-before/slide-4.png) · [后](build/qa/master-after/slide-4.png) |
| 5 · CPU 实测 | 量值与右侧栏线先后关系不清 | 由共同零点比较条长，区分测量数字与本次加速比 | [前](build/qa/master-before/slide-5.png) · [后](build/qa/master-after/slide-5.png) |
| 6 · 数据竞争开场 | 章节间转换缺少位置反馈 | 索引从线程与性能推进到数据竞争 | [前](build/qa/master-before/slide-6.png) · [后](build/qa/master-after/slide-6.png) |
| 7 · 竞争结果 | 两个结果与解释堆在同一列 | 加一条分组线，预期值与实测异常量分开 | [前](build/qa/master-before/slide-7.png) · [后](build/qa/master-after/slide-7.png) |
| 8 · 汇编 | 读加写解释堆在两段代码下方 | 按源码、汇编、注解三列排布，指令与解释同高 | [前](build/qa/master-before/slide-8.png) · [后](build/qa/master-after/slide-8.png) |
| 9 · 线程交错 | 共享值列与线程操作列相近 | 独立底色和等宽数字让读者纵向追踪共享值 | [前](build/qa/master-before/slide-9.png) · [后](build/qa/master-after/slide-9.png) |
| 10 · 互斥修复 | 结果跟随常规代码布局，正常结束没有对照焦点 | 校验结果先出现于左侧，右侧保留原代码 | [前](build/qa/master-before/slide-10.png) · [后](build/qa/master-after/slide-10.png) |
| 11 · 线程死锁开场 | 短标题以下缺少章节位置 | 当前索引指出从共享写入切换到循环等待 | [前](build/qa/master-before/slide-11.png) · [后](build/qa/master-after/slide-11.png) |
| 12 · ABBA | 读者需要在两段等重说明间寻找阻塞条件 | 分开屏障条件和第二次加锁的阻塞说明 | [前](build/qa/master-before/slide-12.png) · [后](build/qa/master-after/slide-12.png) |
| 13 · 等待环 | 解释在远离等待图的位置 | 双向等待箭头和解释同轴并置 | [前](build/qa/master-before/slide-13.png) · [后](build/qa/master-after/slide-13.png) |
| 14 · 一把大锁 | 运行结果与串行化代价连在一起 | 单独用数字行展示双结果，代码仍保留对应高亮 | [前](build/qa/master-before/slide-14.png) · [后](build/qa/master-after/slide-14.png) |
| 15 · Oracle 开场 | 与 C++ 死锁的边界只由标题传达 | 章节索引让场景转换可见 | [前](build/qa/master-before/slide-15.png) · [后](build/qa/master-after/slide-15.png) |
| 16 · Oracle 逐步更新 | 状态列分配偏窄 | 扩大状态列，突出最终错误码 | [前](build/qa/master-before/slide-16.png) · [后](build/qa/master-after/slide-16.png) |
| 17 · Oracle 事务边界 | 两个处理方向区分较弱 | 异常恢复用朱红，预防顺序用松绿 | [前](build/qa/master-before/slide-17.png) · [后](build/qa/master-after/slide-17.png) |
| 18 · CUDA 开场 | 章节页看不出是否已到最后一章 | 索引标出第五章，保留计时讲解导语 | [前](build/qa/master-before/slide-18.png) · [后](build/qa/master-after/slide-18.png) |
| 19 · GPU 核函数 | C[row, col] 只有文字锚点 | 可编辑网格直观指出行列及对应输出格 | [前](build/qa/master-before/slide-19.png) · [后](build/qa/master-after/slide-19.png) |
| 20 · GPU 计时 | 流程与两段口径在截图上边界相近 | 保留上传、计算、下载顺序，横线分开计时结论 | [前](build/qa/master-before/slide-20.png) · [后](build/qa/master-after/slide-20.png) |
| 21 · 总结 | 问题和回答的层级对比略弱 | 用选择性松绿强调问题，回答沿统一阅读轴 | [前](build/qa/master-before/slide-21.png) · [后](build/qa/master-after/slide-21.png) |
| 22 · 参考资料 | 两类别的行距和相互间距偏紧 | 给来源列表较大的列间距和逐项行距 | [前](build/qa/master-before/slide-22.png) · [后](build/qa/master-after/slide-22.png) |

第一轮截图发现汇编说明和指令行没有对齐，CUDA 网格中交点被行列色抹平。第二轮修改行高与网格优先级后重新渲染全部页面，复查这两处并拉直代码框的边角。调整过的四页源码在不横向溢出的前提下增大到 15 px。

## 加权评分

以下为基于同尺寸浏览器截图、源文件对照和播放验证的设计自评，满分 10。扣分来自仍需承担的内容密度、技术验证范围和维护成本。

| 维度 | 权重 | 优化前 | 优化后 | 依据和扣分 |
| --- | ---: | ---: | ---: | --- |
| 专业视觉设计水平 | 20% | 8.3 | 9.2 | 代码密集页仍需保留大面积语法内容 |
| 去 AI 味程度 | 20% | 8.7 | 9.4 | 章节索引重复是导航手段，连续观看仍会感到版式复现 |
| 信息表达效率 | 15% | 8.3 | 9.1 | CUDA 计时的主机与设备差异仍需要口头讲解 |
| 页面构图与视觉层次 | 15% | 8.1 | 9.1 | 完整代码在矩阵与核函数页限制了字号上调空间 |
| 整体视觉一致性 | 10% | 8.8 | 9.3 | Shiki 自带语法色与正文语义色并存 |
| 技术内容准确性 | 10% | 9.6 | 9.6 | 逐字核对代码和备注。Oracle 与 CUDA 环境未做实机复测 |
| Slidev 工程可维护性 | 5% | 8.8 | 9.1 | 按页的 CSS 变体需在改动内容后复查 |
| 动画与交互体验 | 5% | 9.0 | 9.2 | 完整验证 Chromium 键盘播放，跨浏览器实机未测 |
| **加权总分** | 100% | **8.59** | **9.26** | 页面密度与实机环境仍有验证边界 |

## 修改文件与可复查证据

- [slides.md](slides.md) 组织页面角色、矩阵示意、对照与表格。
- [layouts/chapter.vue](layouts/chapter.vue) 五章共用进度索引。
- [styles/index.css](styles/index.css) 字体层级、空间、语义颜色及各类页面构图。
- [DESIGN.md](DESIGN.md) 约定后续主题和页面维护方式。
- [DESIGN_REVIEW.md](DESIGN_REVIEW.md) 本次审查和评分。

保留 9 个 C++ / 汇编代码段、16 条演讲备注、5 个文献链接、两张 Mermaid 图的 4 条连接、全部基准数字与原有点击步骤。文字颜色组合测得对比度在 5.63:1 至 14.39:1 之间。完整渲染检查正文、图表、代码与章节布局。项目构建通过，构建输出位于 dist。浏览器和投影设备实际使用的字体可能受系统字体回退影响。

最终运行验证在开发服务器完成 22 页截图，在构建预览完成 41 次逐步播放、跨页与回退、五章当前项、汇编行高亮、演讲者备注以及减少动态效果。Chromium 未报告运行时异常。截图检查未发现文本、代码或布局超出 1280 × 720 演示画幅。
