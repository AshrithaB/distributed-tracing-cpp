# Quick Start Guide

Get the distributed tracing system running in 3 commands!

## Prerequisites

- Docker and Docker Compose installed
- Make (usually pre-installed on Linux/macOS)
- `jq` for JSON formatting (optional but recommended)

```bash
# Install jq on macOS
brew install jq

# Install jq on Ubuntu/Debian
sudo apt-get install jq
```

## 🚀 Start in 30 Seconds

```bash
# 1. Build the services
make build

# 2. Start everything (Cassandra, Collector, Query Service)
make up

# 3. Insert test data
make test-data
```

That's it! The system is now running with sample data.

## 🧪 Test the API

```bash
# List all services
curl http://localhost:16686/api/services | jq '.'

# Search traces for frontend service
curl 'http://localhost:16686/api/traces?service=frontend' | jq '.'

# Get specific trace
curl http://localhost:16686/api/traces/11111111222222223333333344444444 | jq '.'

# List operations for a service
curl 'http://localhost:16686/api/operations?service=frontend' | jq '.'
```

## 📊 Check Service Status

```bash
# See status of all services
make status

# Check health endpoints
make health

# View metrics
make metrics
```

## 📝 View Logs

```bash
# All services
make logs

# Specific service
make logs-collector
make logs-query
make logs-cassandra
```

## 🔄 Common Workflows

### Fresh Start (Clean + Rebuild)
```bash
make fresh
```

### Restart Services
```bash
make restart
```

### Stop Everything
```bash
make down
```

### Generate More Test Data
```bash
# Generate 100 random traces
make generate-load
```

### Run Unit Tests
```bash
make test
```

## 🔍 Query Cassandra Directly

```bash
# Open CQL shell
make cqlsh

# Inside cqlsh:
USE tracing;
SELECT * FROM spans LIMIT 10;
SELECT * FROM service_operations;
```

## 📡 Service Endpoints

| Service | Endpoint | Description |
|---------|----------|-------------|
| **Cassandra** | `localhost:9042` | Database |
| **Collector** | `localhost:14250` | gRPC span ingestion |
| **Collector** | `localhost:9090/health` | Health check |
| **Collector** | `localhost:9090/metrics` | Prometheus metrics |
| **Query Service** | `localhost:16686/api/...` | REST API |
| **Query Service** | `localhost:16686/health` | Health check |
| **Query Service** | `localhost:16686/metrics` | Prometheus metrics |

## 🛠️ Development

### Build and Run Tests
```bash
# Build
make build

# Run tests
make test

# Rebuild everything
make rebuild
```

### Interactive Development
```bash
# Open shell in dev container
make shell

# Inside container:
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug
cmake --build build
cd build && ctest -V
```

## 🐛 Troubleshooting

### Services won't start
```bash
# Check Docker is running
docker ps

# Rebuild containers
docker-compose build --no-cache

# Check logs
make logs
```

### Cassandra connection issues
```bash
# Verify Cassandra is healthy
docker-compose ps cassandra

# Check schema is applied
make verify-schema

# Reset Cassandra data
make clean-data
make up
```

### Build failures
```bash
# Clean and rebuild
make rebuild

# Check build logs
docker-compose logs builder
```

## 📚 Next Steps

- **Phase 7**: Web UI for trace visualization (coming soon)
- **Phase 8**: Example instrumented services and end-to-end tests

## 🆘 Get Help

```bash
# See all available commands
make help
```

## 🧹 Cleanup

```bash
# Stop services only
make down

# Remove all data and build artifacts
make clean
```

## Example Session

```bash
# Complete workflow from scratch
make build        # Build C++ services (3-5 minutes first time)
make up           # Start all services (wait ~60s)
make test-data    # Insert sample traces
make status       # Verify everything is running

# Test the API
curl http://localhost:16686/api/services | jq '.'
# Output: {"services": ["api", "frontend", "database", ...]}

curl 'http://localhost:16686/api/traces?service=frontend' | jq '.'
# Output: Full search results with trace summaries

# View logs
make logs-query

# When done
make down
```

Enjoy exploring distributed traces! 🎉
