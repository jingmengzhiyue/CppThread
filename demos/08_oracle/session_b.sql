-- 第 2 步。会话 B 执行，保持事务打开。
UPDATE slidev_deadlock_demo SET value = value + 1 WHERE id = 2;

-- 第 4 步。等会话 A 开始等待后执行，形成循环等待。
UPDATE slidev_deadlock_demo SET value = value + 1 WHERE id = 1;

-- 演示结束时单独执行。
ROLLBACK;

-- 修复第 2 步。A 持有第 1 行时执行这条，B 会等待。
UPDATE slidev_deadlock_demo SET value = value + 1 WHERE id = 1;

-- 修复第 4 步。A 提交后，上一条 UPDATE 完成。B 再更新第 2 行并回滚。
UPDATE slidev_deadlock_demo SET value = value + 1 WHERE id = 2;
ROLLBACK;
