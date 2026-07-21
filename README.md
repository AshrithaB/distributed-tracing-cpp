# Distributed Tracing System

High-performance distributed tracing system for microservices in C++ (similar to Jaeger/Zipkin).

- **High throughput**: 10K spans/sec per collector instance (target)
- **Low latency**: <100ms query latency p95 (target)
- **Data retention**: 7-day TTL with Cassandra
- **C++ SDK** for service instrumentation
- **React web UI** with timeline visualization + live metrics dashboard

## Architecture

```
┌─────────────┐
│   Service   │──┐
│   (SDK)     │  │
└─────────────┘  │ gRPC
                 │    ┌──────────────┐      ┌────────────┐
┌─────────────┐  │    │  Collector   │─────▶│ Cassandra  │
│   Service   │──┼───▶│   (gRPC)     │      │  Cluster   │
│   (SDK)     │  │    └──────┬───────┘      └─────┬──────┘
└─────────────┘  │           │ /metrics           │
                 │           ▼                    │
┌─────────────┐  │    ┌──────────────┐     ┌──────────────┐
│   Service   │──┘    │   Metrics    │     │    Query     │
│   (SDK)     │       │  Dashboard   │◀────│   Service    │
└─────────────┘       │   (:8088)    │ /metrics (REST API)│
                      └──────────────┘     └──────┬───────┘
                                                  │
                                           ┌──────▼───────┐
                                           │   Web UI     │
                                           │React (:3000) │
                                           └──────────────┘
```

**Tech stack**: C++17 · gRPC + Protocol Buffers · Apache Cassandra · React/TypeScript · Docker Compose

## Quick Start

See [QUICKSTART.md](QUICKSTART.md) — start/stop in a handful of `make` commands. No local C++ toolchain needed; everything builds inside Docker.

## Service Endpoints

| Service | Endpoint | Notes |
|---------|----------|-------|
| Web UI | http://localhost:3000 | Trace search + Gantt timeline |
| Metrics dashboard | http://localhost:8088 | `make dashboard` to start |
| Query Service | http://localhost:16686/api/... | REST API, `/health`, `/metrics` |
| Collector | localhost:14250 | gRPC span ingest |
| Collector HTTP | http://localhost:9091 | `/health`, `/metrics` — host port remapped from 9090 via docker-compose.override.yml (9090 often taken by a local Prometheus) |
| Cassandra | localhost:9042 | `make cqlsh` for CQL shell |

## Common Commands

```bash
make help           # all targets

# Build & run
make build          # compile C++ services (in container)
make up / make down # start / stop the stack
make fresh          # clean + rebuild + start
make status         # container status
make health         # hit all health endpoints

# Data & traffic
make test-data      # insert sample traces
make span-load      # continuous gRPC span traffic (docker rm -f span-loadgen to stop)
make query-load     # continuous REST API traffic
make generate-load  # one-shot: 100 random traces straight into Cassandra

# Observability
make dashboard      # metrics dashboard on :8088
make metrics        # dump raw Prometheus metrics
make logs           # all logs (logs-collector, logs-query, logs-cassandra, logs-ui)

# Development
make test           # run unit tests (50 tests)
make shell          # interactive dev container
make cqlsh          # Cassandra CQL shell
```

### Dev workflow

Source is volume-mounted into containers — edit on host, rebuild inside:

```bash
docker-compose -f docker-compose.dev.yml run --rm dev-env bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
cd build && ctest -V --output-on-failure
```

Or use the helpers: `./docker/build.sh`, `./docker/test.sh`.

## API Examples

```bash
curl http://localhost:16686/api/services
curl 'http://localhost:16686/api/traces?service=frontend'
curl http://localhost:16686/api/traces/<32-hex-trace-id>
curl 'http://localhost:16686/api/operations?service=frontend'
```

## Troubleshooting

- **Services unhealthy after first boot**: Cassandra schema isn't auto-applied (stock image ignores `/docker-entrypoint-initdb.d`). Run `make verify-schema`, then `docker-compose restart collector query-service`.
- **Collector fails to start, "port is already allocated"**: host 9090 conflict — docker-compose.override.yml remaps to 9091; make sure the override file is present.
- **Collector can't reach Cassandra**: YAML config parsing is stubbed; the collector uses `CASSANDRA_HOSTS` / `CASSANDRA_PORT` env vars (set in the override file) instead.
- **Build failures**: `make rebuild`, or check `docker-compose logs builder`.

## Project Structure

```
proto/           Protocol Buffer definitions
sdk/             Instrumentation SDK (tracer, reporter, sampler)
collector/       gRPC ingest service + Cassandra schema
query-service/   REST API
web-ui/          React frontend
dashboard/       Metrics dashboard (single page + proxy server)
scripts/         Test data + load generators
tests/           Unit + integration tests
docker/          Dockerfiles + build helpers
```

## Progress

See [PROGRESS.md](PROGRESS.md). 7 of 8 phases complete; remaining: example instrumented services, integration tests, load testing, docs.

## License

MIT
