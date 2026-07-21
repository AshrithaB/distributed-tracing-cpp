# Quick Start

**Prerequisites**: Docker Desktop running. Nothing else.

## One-time setup (first boot only)

```bash
make build          # compile C++ services in container (3-5 min first time)
make up             # start the stack
make verify-schema  # apply Cassandra schema
docker-compose restart collector query-service   # pick up the schema
make test-data      # optional: sample traces for the Web UI
```

Not needed again — the Cassandra data volume keeps the schema across restarts.

## Turn on

```bash
make up             # start Cassandra + Collector + Query Service + Web UI
make span-load      # background span traffic to the collector
make query-load &   # background query API traffic
make dashboard      # metrics dashboard (foreground, Ctrl+C to stop)
```

| URL | What |
|-----|------|
| http://localhost:8088 | Metrics dashboard |
| http://localhost:3000 | Web UI (trace search + timeline) |
| http://localhost:16686/api/services | Query REST API |
| http://localhost:9091/metrics | Collector metrics |

## Turn off

```bash
# Ctrl+C stops the dashboard, then:
kill %1                     # stop query-load
docker rm -f span-loadgen   # stop span-load
make down                   # stop services (data kept)
```

Full wipe (data + build artifacts): `make clean` — needs one-time setup again afterwards.

Everything else (dev shell, tests, logs, troubleshooting): see [README.md](README.md).
