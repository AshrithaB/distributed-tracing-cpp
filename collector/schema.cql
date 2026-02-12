-- Cassandra schema for distributed tracing

-- Create keyspace
CREATE KEYSPACE IF NOT EXISTS tracing
WITH replication = {
  'class': 'SimpleStrategy',
  'replication_factor': 1
};

USE tracing;

-- Spans table
-- Primary key: (trace_id, start_time, span_id)
-- - trace_id: Partition key (all spans in a trace go to same partition)
-- - start_time: Clustering key for ordering by time
-- - span_id: Clustering key to ensure uniqueness
CREATE TABLE IF NOT EXISTS spans (
    trace_id blob,
    span_id blob,
    parent_span_id blob,
    service_name text,
    operation_name text,
    start_time bigint,
    duration_us bigint,
    kind int,
    status int,
    PRIMARY KEY (trace_id, start_time, span_id)
) WITH CLUSTERING ORDER BY (start_time ASC, span_id ASC)
  AND compaction = {'class': 'TimeWindowCompactionStrategy'}
  AND default_time_to_live = 604800;  -- 7 days TTL

-- Index on service_name for queries like "find all spans for service X"
CREATE INDEX IF NOT EXISTS spans_service_name_idx ON spans (service_name);

-- Index on operation_name for queries like "find all spans for operation Y"
CREATE INDEX IF NOT EXISTS spans_operation_name_idx ON spans (operation_name);

-- Service operations table (for query service metadata)
-- Stores which operations exist for each service
CREATE TABLE IF NOT EXISTS service_operations (
    service_name text,
    operation_name text,
    PRIMARY KEY (service_name, operation_name)
);

-- Span tags table (optional, for filtering by tags)
-- Note: This is a denormalized table for efficient tag queries
-- CREATE TABLE IF NOT EXISTS span_tags (
--     tag_key text,
--     tag_value text,
--     trace_id blob,
--     span_id blob,
--     PRIMARY KEY ((tag_key, tag_value), trace_id, span_id)
-- );
