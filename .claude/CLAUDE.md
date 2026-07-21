# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

High-performance distributed tracing system for C++ microservices, similar to Jaeger/Zipkin. Architecture consists of:
- **SDK**: Client library for instrumenting services (tracer, reporter, sampler)
- **Collector**: gRPC service that ingests spans and writes to Cassandra
- **Query Service**: REST API for retrieving traces from Cassandra
- **Web UI**: React frontend for trace visualization (future)

## Build System

This project uses **Docker-based development** - all C++ compilation happens inside containers. No local C++ toolchain needed.

### Common Commands

```bash
# Build everything (runs cmake + make inside container)
./docker/build.sh

# Run all tests
./docker/test.sh

# Interactive development shell (preferred for iterative work)
docker-compose -f docker-compose.dev.yml run --rm dev-env bash
# Inside container:
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
cd build && ctest -V --output-on-failure

# Start Cassandra for local testing
docker-compose -f docker-compose.dev.yml up -d cassandra-dev
```

### Manual CMake Builds (inside dev container)

```bash
# Configure (Debug or Release)
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug

# Build all targets
cmake --build build -j$(nproc)

# Build specific target
cmake --build build --target collector -j$(nproc)

# Run specific test
cd build && ctest -R reporter_test -V --output-on-failure

# Run tests with parallel execution
cd build && ctest -j$(nproc) --output-on-failure
```

## Architecture Deep Dive

### Component Relationships

```
Services (instrumented with SDK)
  ↓ (spans via SDK reporter)
Collector (gRPC service)
  ↓ (batch writes)
Cassandra (spans table, indexed by trace_id + start_time)
  ↑ (queries)
Query Service (REST API)
  ↑ (HTTP)
Web UI
```

### SDK Structure (sdk/)

The SDK is a **static library** (`tracer_sdk`) with three main subsystems:

**Tracer** (`include/tracer/`, `src/tracer/`)
- `Tracer`: Main entry point, creates spans
- `Span`: Represents a single operation, supports tags/logs/status
- `TraceId`: 128-bit trace identifier
- `SpanContext`: Carries trace_id, span_id, parent_span_id for propagation
- `ScopeManager`: Thread-local active span management
- `Propagation`: Context injection/extraction for distributed traces

**Reporter** (`include/reporter/`, `src/reporter/`)
- `Reporter`: Abstract interface for span reporting
- `InMemoryReporter`: Stores spans in memory (testing)
- `AsyncReporter`: Batches spans and sends to collector via gRPC (production)

**Sampler** (`include/sampler/`, `src/sampler/`)
- `Sampler`: Decides whether to sample a trace
- `ConstSampler`: Always sample or never sample
- `ProbabilisticSampler`: Sample X% of traces
- `RateLimitingSampler`: Sample max N traces/sec

### Collector (collector/)

gRPC service that receives spans from instrumented services:
- `CollectorServiceImpl`: gRPC service implementation (proto: `collector.proto`)
- `SpanBuffer`: Thread-safe queue for incoming spans
- `BatchWriter`: Batches spans for efficient Cassandra writes
- `CassandraWriter`: Writes to `tracing.spans` table
- `Config`: Reads `config.yaml` for Cassandra connection, batch size, etc.

**Cassandra Schema** (`collector/schema.cql`):
- Primary key: `(trace_id, start_time, span_id)` - all spans in a trace colocated
- 7-day TTL for automatic retention
- Indexes on `service_name` and `operation_name`

### Query Service (query-service/)

REST API for trace retrieval:
- `CassandraReader`: Queries Cassandra `tracing.spans` table
- `TraceBuilder`: Reconstructs trace tree from flat span list
- `JsonSerializer`: Converts spans/traces to JSON for REST responses
- `QueryHandlers`: HTTP request handlers (no web framework, raw HTTP parsing)
- `Pagination`: Handles cursor-based pagination for large result sets

Endpoints (future):
- `GET /api/traces?service=X&operation=Y` - find traces
- `GET /api/traces/{trace_id}` - get specific trace
- `GET /api/services` - list all services

### Protocol Buffers (proto/)

**Data Model**:
- `span.proto`: Core span structure (trace_id, span_id, parent_span_id, tags, logs, timestamps)
- `common.proto`: Shared types (KeyValue, LogEntry)
- `collector.proto`: gRPC service definition for span ingestion
- `query.proto`: Messages for query service (future gRPC API)

**Important**: Proto files generate C++ code in `build/proto/` during CMake configuration. All services link against `tracing_proto` library.

## Testing

### Unit Tests (tests/unit/)

- Use Google Test framework
- Each SDK component has dedicated test file (e.g., `tracer_test.cpp`, `sampler_test.cpp`)
- Mock reporters for testing tracer without network I/O
- Run specific test: `cd build && ctest -R tracer_test -V`

### Integration Tests (tests/integration/)

Currently empty - future end-to-end tests with real Cassandra.

## Key Implementation Patterns

### Trace Propagation
- W3C Trace Context format: `traceparent: 00-{trace_id}-{span_id}-{flags}`
- Inject context into outbound HTTP/gRPC requests
- Extract context from inbound requests to maintain parent-child relationships

### Thread Safety
- `ScopeManager` uses `thread_local` for active span per thread
- `SpanBuffer` uses mutex for concurrent span submissions
- `AsyncReporter` has background thread for batch flushing

### Memory Management
- Spans use shared_ptr for automatic cleanup
- Reporters are passed as shared_ptr to Tracer
- Avoid raw pointers in public APIs

### Build Targets
- `tracing_proto`: Protobuf generated code (library)
- `tracer_sdk`: SDK static library
- `collector`: Collector service executable
- `query-service`: Query service executable
- Unit test executables: `tracer_test`, `span_test`, etc.

## Dependencies

Managed in Docker image (`docker/dev.Dockerfile`):
- **gRPC + Protobuf**: For RPC and serialization
- **Cassandra C/C++ Driver**: For database access
- **Boost**: Used for system utilities
- **Google Test**: For unit testing

When adding new dependencies, update `docker/dev.Dockerfile` and rebuild dev container.

## CMake Structure

- Root `CMakeLists.txt`: Sets C++17, finds dependencies, includes subdirectories
- `proto/CMakeLists.txt`: Generates C++ from .proto files
- `sdk/CMakeLists.txt`: Builds `tracer_sdk` static library
- `collector/CMakeLists.txt`: Builds `collector` executable
- `query-service/CMakeLists.txt`: Builds `query-service` executable
- `tests/unit/CMakeLists.txt`: Builds test executables

## Current Implementation Status

Recent commits show phased development:
- ✅ Phase 1: Foundation & Build System
- ✅ Phase 2: Data Model & Protocol Buffers
- ✅ Phase 3: SDK Core (Tracer & Span)
- ✅ Phase 4: SDK Reporter & Sampling
- ✅ Phase 5: Collector Service
- 🚧 Phase 6: Query Service (in progress - `query-service/` is untracked)

## Working with this Codebase

### Adding New SDK Features
1. Add public header to `sdk/include/{tracer|reporter|sampler}/`
2. Add implementation to `sdk/src/{component}/`
3. Update `SDK_SOURCES` in `sdk/CMakeLists.txt`
4. Add unit test to `tests/unit/`
5. Rebuild: `./docker/build.sh`

### Modifying Protocol Buffers
1. Edit `.proto` files in `proto/`
2. CMake automatically regenerates C++ code on next build
3. Update dependent code in SDK/Collector/Query Service

### Testing Cassandra Integration
1. Start Cassandra: `docker-compose -f docker-compose.dev.yml up -d cassandra-dev`
2. Apply schema: `docker-compose -f docker-compose.dev.yml exec cassandra-dev cqlsh -f /schema/schema.cql`
3. Run collector with `config.yaml` pointing to Cassandra container

### Debugging
- Use `CMAKE_BUILD_TYPE=Debug` for debug symbols
- Run executables directly in container: `./build/collector` or `./build/query-service`
- Use gdb inside dev container: `gdb ./build/collector`
