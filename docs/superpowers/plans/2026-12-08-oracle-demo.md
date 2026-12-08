# Oracle 双线程演示实现计划

1. [x] 核对 PCDP 的 ADO 接口和 AutoSQL 库的链接参数。以 x86、Debug 静态 CRT 为构建验收条件。
2. [x] 在 `demos/08_oracle/track_material.cpp` 实现反序、同序和只读检查。反序模式要求观察到 Oracle 的死锁错误，同序模式要求两个会话都遍历完整行集并回滚。
3. [x] 从 `make 08` 构建，通过 README 说明连接配置和两个运行命令。检查程序架构、参数处理、数据库连通性和只读查询。
