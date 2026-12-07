-- 第 1 步。会话 A 先执行这一条，保持事务打开。
UPDATE slidev_deadlock_demo SET value = value + 1 WHERE id = 1;

-- 第 3 步。等会话 B 执行完第 2 步后执行，A 会等待。
UPDATE slidev_deadlock_demo SET value = value + 1 WHERE id = 2;

-- 演示结束时单独执行。
ROLLBACK;

-- 修复第 1 步。A 先更新第 1 行，再切到 B 执行修复第 2 步。
UPDATE slidev_deadlock_demo SET value = value + 1 WHERE id = 1;

-- 修复第 3 步。B 等待期间，A 更新第 2 行并提交。
UPDATE slidev_deadlock_demo SET value = value + 1 WHERE id = 2;
COMMIT;
