CREATE TABLE demo_orders (
    id NUMBER PRIMARY KEY,
    revision NUMBER NOT NULL
);

INSERT INTO demo_orders VALUES (101, 0);
INSERT INTO demo_orders VALUES (102, 0);
INSERT INTO demo_orders VALUES (103, 0);

CREATE TABLE demo_invoices (
    id NUMBER PRIMARY KEY,
    revision NUMBER NOT NULL
);

INSERT INTO demo_invoices VALUES (101, 0);
INSERT INTO demo_invoices VALUES (102, 0);
INSERT INTO demo_invoices VALUES (103, 0);

COMMIT;
