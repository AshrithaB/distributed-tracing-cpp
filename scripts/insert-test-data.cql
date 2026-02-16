-- Test data for distributed tracing system
-- This script inserts sample traces for testing

USE tracing;

-- Clear existing test data (optional)
TRUNCATE spans;
TRUNCATE service_operations;

-- Trace 1: Frontend -> API -> Database (successful request)
-- Trace ID: 11111111222222223333333344444444

-- Root span: frontend HTTP request
-- Using current timestamp (will be ~now when inserted)
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0x11111111222222223333333344444444,  -- trace_id
  0x1111111111111111,                  -- span_id
  null,                                 -- no parent (root)
  'frontend',
  'GET /users',
  toUnixTimestamp(now()),               -- Current time in milliseconds
  250000,                               -- 250ms
  2,                                    -- SERVER
  1                                     -- OK
);

-- Child span: frontend -> api call
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0x11111111222222223333333344444444,
  0x2222222222222222,
  0x1111111111111111,                   -- parent: frontend span
  'frontend',
  'http.get api/users',
  toUnixTimestamp(now()) + 50,          -- 50ms after start
  180000,                               -- 180ms
  3,                                    -- CLIENT
  1                                     -- OK
);

-- Child span: api processes request
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0x11111111222222223333333344444444,
  0x3333333333333333,
  0x2222222222222222,                   -- parent: frontend client call
  'api',
  'GET /users',
  toUnixTimestamp(now()) + 55,
  170000,                               -- 170ms
  2,                                    -- SERVER
  1                                     -- OK
);

-- Child span: api -> database query
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0x11111111222222223333333344444444,
  0x4444444444444444,
  0x3333333333333333,                   -- parent: api span
  'database',
  'SELECT * FROM users',
  toUnixTimestamp(now()) + 80,
  120000,                               -- 120ms
  2,                                    -- SERVER
  1                                     -- OK
);

-- Trace 2: Frontend -> API (error case)
-- Trace ID: 55555555666666667777777788888888

-- Root span: frontend request that fails
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0x55555555666666667777777788888888,
  0x5555555555555555,
  null,
  'frontend',
  'POST /orders',
  toUnixTimestamp(now()) + 10000,                        -- 10 seconds later
  50000,                                -- 50ms (fast failure)
  2,                                    -- SERVER
  2                                     -- ERROR
);

-- Child span: frontend -> api call that fails
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0x55555555666666667777777788888888,
  0x6666666666666666,
  0x5555555555555555,
  'api',
  'POST /orders',
  toUnixTimestamp(now()) + 10010,
  35000,
  2,                                    -- SERVER
  2                                     -- ERROR
);

-- Trace 3: Payment Service (single span)
-- Trace ID: 99999999aaaaaaaabbbbbbbbcccccccc

INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0x99999999aaaaaaaabbbbbbbbcccccccc,
  0x9999999999999999,
  null,
  'payment-service',
  'process_payment',
  toUnixTimestamp(now()) + 20000,
  500000,                               -- 500ms
  1,                                    -- INTERNAL
  1                                     -- OK
);

-- Trace 4: Multiple services - complex trace
-- Trace ID: aaaaaaaa11111111bbbbbbbb22222222

-- Root: api gateway
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0xaaaaaaaa11111111bbbbbbbb22222222,
  0xaaaaaaaaaaaaaaaa,
  null,
  'api-gateway',
  'POST /checkout',
  toUnixTimestamp(now()) + 30000,
  800000,                               -- 800ms
  2,                                    -- SERVER
  1                                     -- OK
);

-- Child: order service
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0xaaaaaaaa11111111bbbbbbbb22222222,
  0xbbbbbbbbbbbbbbbb,
  0xaaaaaaaaaaaaaaaa,
  'order-service',
  'create_order',
  toUnixTimestamp(now()) + 30050,
  600000,
  2,                                    -- SERVER
  1                                     -- OK
);

-- Child: inventory check
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0xaaaaaaaa11111111bbbbbbbb22222222,
  0xcccccccccccccccc,
  0xbbbbbbbbbbbbbbbb,
  'inventory-service',
  'check_availability',
  toUnixTimestamp(now()) + 30100,
  200000,
  2,                                    -- SERVER
  1                                     -- OK
);

-- Child: payment processing
INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
VALUES (
  0xaaaaaaaa11111111bbbbbbbb22222222,
  0xdddddddddddddddd,
  0xbbbbbbbbbbbbbbbb,
  'payment-service',
  'charge_card',
  toUnixTimestamp(now()) + 30320,
  300000,
  2,                                    -- SERVER
  1                                     -- OK
);

-- Insert service operations metadata
INSERT INTO service_operations (service_name, operation_name) VALUES ('frontend', 'GET /users');
INSERT INTO service_operations (service_name, operation_name) VALUES ('frontend', 'POST /orders');
INSERT INTO service_operations (service_name, operation_name) VALUES ('frontend', 'http.get api/users');
INSERT INTO service_operations (service_name, operation_name) VALUES ('api', 'GET /users');
INSERT INTO service_operations (service_name, operation_name) VALUES ('api', 'POST /orders');
INSERT INTO service_operations (service_name, operation_name) VALUES ('database', 'SELECT * FROM users');
INSERT INTO service_operations (service_name, operation_name) VALUES ('payment-service', 'process_payment');
INSERT INTO service_operations (service_name, operation_name) VALUES ('payment-service', 'charge_card');
INSERT INTO service_operations (service_name, operation_name) VALUES ('api-gateway', 'POST /checkout');
INSERT INTO service_operations (service_name, operation_name) VALUES ('order-service', 'create_order');
INSERT INTO service_operations (service_name, operation_name) VALUES ('inventory-service', 'check_availability');

-- Verify data was inserted
SELECT COUNT(*) as total_spans FROM spans;
SELECT COUNT(*) as total_service_operations FROM service_operations;
SELECT DISTINCT service_name FROM service_operations;
