# Distributed Tracing System - Implementation Document

## Project Overview
A high-performance distributed tracing system in C++ for observing and debugging microservices at scale, similar to Jaeger/Zipkin.

**Tech Stack**: C++17, gRPC, Protocol Buffers, Cassandra, Docker

---

## Phase 1: Core Distributed Tracing System (MVP)

### 1.1 Trace Data Model

**Span Structure**:
```cpp
struct Span {
    string trace_id;           // Unique ID for entire request
    string span_id;            // Unique ID for this operation
    string parent_span_id;     // Parent span (empty for root)
    string service_name;       // Service that created span
    string operation_name;     // Operation being traced
    uint64_t start_time_us;    // Start timestamp (microseconds)
    uint64_t duration_us;      // Duration (microseconds)
    map<string, string> tags;  // Key-value metadata
    vector<Log> logs;          // Timestamped log entries
    SpanKind kind;             // CLIENT, SERVER, PRODUCER, CONSUMER
};
```

**TODO**:
- [ ] Define Protocol Buffer schema for Span, Trace, Log messages
- [ ] Implement Span builder class with fluent API
- [ ] Add trace context propagation headers (W3C format)
- [ ] Implement trace ID generation (128-bit random)

---

### 1.2 Instrumentation SDK

Client library for instrumenting C++ services.

**Core API**:
```cpp
// Create root span
auto span = tracer->StartSpan("operation_name");

// Create child span
auto child = tracer->StartSpan("child_op", span->context());

// Add metadata
span->SetTag("http.method", "GET");
span->SetTag("http.status_code", 200);
span->Log("Cache miss");

// Finish span (records duration, sends to collector)
span->Finish();
```

**Components**:
- **Tracer**: Main interface for creating spans
- **SpanContext**: Carries trace_id/span_id across process boundaries
- **Reporter**: Batches and sends spans to collector asynchronously
- **Sampler**: Decides which traces to record

**TODO**:
- [ ] Implement Tracer class with thread-local storage for active spans
- [ ] Build async Reporter with batching (send every 1s or 100 spans)
- [ ] Create fixed-rate Sampler (sample X% of traces)
- [ ] Add HTTP header injection/extraction for context propagation
- [ ] Write example instrumented service (HTTP server)
- [ ] Unit tests for SDK (Google Test)

---

### 1.3 Trace Collector Service

High-throughput gRPC server that receives spans from instrumented services.

**Architecture**:
```
[Instrumented Services] 
        ↓ gRPC
[Load Balancer]
        ↓
[Collector Instances] → [In-memory Buffer] → [Batch Writer] → [Cassandra]
```

**Features**:
- Multi-threaded gRPC server (thread pool)
- Lock-free ring buffer for incoming spans
- Background worker threads for batch writing
- Backpressure handling (drop spans when buffer full)

**TODO**:
- [ ] Define gRPC service proto (SubmitSpans RPC)
- [ ] Implement gRPC server with thread pool (10 threads)
- [ ] Create lock-free SPSC queue for buffering (boost::lockfree)
- [ ] Build batch writer (flush every 1000 spans or 5 seconds)
- [ ] Add span validation (required fields, timestamp sanity)
- [ ] Implement health check endpoint
- [ ] Add Prometheus metrics (spans_received, spans_dropped, buffer_size)
- [ ] Docker container for collector

---

### 1.4 Storage Backend

**Database**: Apache Cassandra (optimized for distributed writes, time-series queries)

**Schema**:
```cql
CREATE TABLE traces (
    trace_id text,
    span_id text,
    parent_span_id text,
    service_name text,
    operation_name text,
    start_time timestamp,
    duration_us bigint,
    tags map<text, text>,
    logs list<frozen<log_entry>>,
    kind text,
    PRIMARY KEY (trace_id, start_time, span_id)
) WITH CLUSTERING ORDER BY (start_time ASC);

CREATE INDEX ON traces (service_name);
CREATE INDEX ON traces (operation_name);
```

**Retention**: TTL of 7 days (configurable)

**TODO**:
- [ ] Set up Cassandra cluster (3-node for MVP)
- [ ] Create keyspace and table schemas
- [ ] Implement Cassandra client wrapper (DataStax C++ driver)
- [ ] Add connection pooling and retry logic
- [ ] Write batch insert logic (use prepared statements)
- [ ] Add TTL to automatically expire old traces
- [ ] Test write throughput (target: 10K spans/sec per node)

---

### 1.5 Query Service

REST API for retrieving and searching traces.

**Endpoints**:
```
GET  /api/traces/:trace_id          # Get full trace
GET  /api/traces?service=X&start=T  # Search traces
GET  /api/services                  # List all services
GET  /api/operations?service=X      # List operations for service
```

**Response Example**:
```json
{
  "trace_id": "abc123",
  "spans": [...],
  "services": ["frontend", "api", "db"],
  "duration_ms": 245,
  "span_count": 12
}
```

**TODO**:
- [ ] Implement REST server (use cpp-httplib or Pistache)
- [ ] Build query layer over Cassandra
- [ ] Add pagination for search results
- [ ] Implement trace reconstruction (assemble spans into tree)
- [ ] Add response caching (Redis for hot traces)
- [ ] Add request validation and error handling
- [ ] API documentation (OpenAPI/Swagger)

---

### 1.6 Web UI

Simple React-based UI for visualizing traces.

**Features**:
- **Trace Search**: Filter by service, time range, duration
- **Trace Timeline**: Gantt chart showing span hierarchy
- **Service Graph**: Dependency visualization
- **Span Details**: Tags, logs, timing breakdown

**TODO**:
- [ ] Set up React app (Vite + TypeScript)
- [ ] Build trace search page with filters
- [ ] Implement Gantt chart for trace timeline (use D3.js or Recharts)
- [ ] Create service dependency graph (force-directed layout)
- [ ] Add span detail modal (show tags, logs, errors)
- [ ] Connect to Query Service API
- [ ] Dockerize UI (nginx serving static files)

---

### 1.7 System Integration & Testing

**Testing Strategy**:
- Unit tests: SDK, collector components (>80% coverage)
- Integration tests: End-to-end trace flow
- Load tests: Simulate 50K spans/sec

**Deployment**:
```
docker-compose.yml:
  - collector (3 instances behind load balancer)
  - cassandra (3-node cluster)
  - query-service
  - web-ui
  - test-service (instrumented example app)
```

**TODO**:
- [ ] Write Docker Compose configuration
- [ ] Create example instrumented microservices (2-3 services calling each other)
- [ ] Run end-to-end test: generate traces, verify storage, query, visualize
- [ ] Benchmark collector throughput (use ghz for gRPC load testing)
- [ ] Document setup instructions (README.md)
- [ ] Add monitoring: collector metrics, Cassandra health
- [ ] Performance tuning: batch sizes, thread pool sizing

---

## Phase 2: Metrics Aggregation (Future)

**Components**:
- Metrics collection agent (scrape or push model)
- Time-series storage (InfluxDB or extend Cassandra schema)
- Aggregation engine (real-time rollups: 1min, 5min, 1hr)
- Query API for metrics (PromQL-like language)
- Dashboard integration (Grafana compatibility)

**TODO** (high-level):
- [ ] Design metrics data model (Counter, Gauge, Histogram)
- [ ] Implement metrics collector service
- [ ] Add time-series database integration
- [ ] Build aggregation pipeline
- [ ] Create metrics query API

---

## Phase 3: Advanced Features (Future)

**Performance**:
- Tail-based sampling (sample after trace completion)
- Zero-copy networking with io_uring
- Lock-free data structures throughout

**Intelligence**:
- Anomaly detection on latency (statistical + ML)
- Critical path analysis in traces
- Auto-detection of service dependencies

**Reliability**:
- Multi-region deployment
- Circuit breakers for storage
- Adaptive sampling based on system load

**TODO** (high-level):
- [ ] Implement tail-based sampling
- [ ] Add anomaly detection engine
- [ ] Build service dependency auto-discovery
- [ ] Multi-tenancy support
- [ ] Advanced performance optimizations

---

## Success Metrics

**MVP Goals**:
- ✅ Handle 10K spans/sec sustained load
- ✅ Query trace by ID in <100ms (p95)
- ✅ Store 7 days of trace data
- ✅ Support 3-5 instrumented microservices
- ✅ <1% trace data loss under normal load

**Demo Scenarios**:
1. Instrument 3 microservices (frontend → API → database)
2. Generate realistic traffic (mixed slow/fast requests, errors)
3. Show trace visualization of slow request
4. Demonstrate service dependency graph
5. Query traces by service/operation

---

## Project Timeline

**Week 1-2**: Data model, SDK, basic collector
**Week 3-4**: Cassandra integration, batch writing
**Week 5**: Query service, API development
**Week 6**: Web UI, trace visualization
**Week 7**: Integration testing, Docker Compose setup
**Week 8**: Performance testing, optimization, documentation

---

## Repository Structure

```
distributed-tracing/
├── proto/              # Protocol Buffer definitions
├── sdk/                # C++ instrumentation library
│   ├── tracer/
│   ├── reporter/
│   └── sampler/
├── collector/          # Trace collector service
│   ├── server/
│   ├── buffer/
│   └── storage/
├── query-service/      # REST API for queries
├── web-ui/             # React frontend
├── examples/           # Example instrumented services
├── tests/              # Integration and load tests
├── docker/             # Docker configurations
└── docs/               # Architecture, API docs
```

---

## Getting Started

```bash
# Clone repository
git clone <repo-url>

# Build all components
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j8

# Start infrastructure
docker-compose up -d cassandra

# Run collector
./collector --config=config.yaml

# Run query service
./query-service --port=8080

# Run example services
./examples/service-a
./examples/service-b

# Open UI
open http://localhost:3000
```

---

## Resources

- [OpenTelemetry Specification](https://opentelemetry.io/docs/specs/otel/)
- [Jaeger Architecture](https://www.jaegertracing.io/docs/architecture/)
- [Cassandra Data Modeling](https://cassandra.apache.org/doc/latest/data_modeling/)
- [gRPC C++ Guide](https://grpc.io/docs/languages/cpp/)
