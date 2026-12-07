-- 关闭自动提交。按两个脚本的步骤编号，逐条选中执行。

-- 第 2 步。
UPDATE demo_invoices SET revision = revision + 1 WHERE id = 103;

-- 第 4 步。
UPDATE demo_invoices SET revision = revision + 1 WHERE id = 102;

-- 第 6 步。
UPDATE demo_invoices SET revision = revision + 1 WHERE id = 101;

-- 第 8 步。
UPDATE demo_orders SET revision = revision + 1 WHERE id = 103;

-- 先回滚报错会话，等待另一侧解除阻塞后再回滚另一侧。
ROLLBACK;

-- 修复演示：A 先执行第一条，B 再执行第一条并等待。
-- A 继续并提交后，B 再继续，最后回滚 B。
UPDATE demo_orders SET revision = revision + 1 WHERE id = 101;
UPDATE demo_orders SET revision = revision + 1 WHERE id = 102;
UPDATE demo_orders SET revision = revision + 1 WHERE id = 103;
UPDATE demo_invoices SET revision = revision + 1 WHERE id = 101;
UPDATE demo_invoices SET revision = revision + 1 WHERE id = 102;
UPDATE demo_invoices SET revision = revision + 1 WHERE id = 103;
ROLLBACK;
