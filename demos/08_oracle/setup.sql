CREATE TABLE slidev_deadlock_demo (
    id NUMBER PRIMARY KEY,
    value NUMBER NOT NULL
);

INSERT INTO slidev_deadlock_demo VALUES (1, 0);
INSERT INTO slidev_deadlock_demo VALUES (2, 0);
COMMIT;
