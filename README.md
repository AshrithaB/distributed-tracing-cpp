# Distributed Tracing System

High-performance distributed tracing system for microservices in C++ (similar to Jaeger/Zipkin).

## Overview

This system enables observability and debugging of microservices at scale by capturing, storing, and visualizing distributed traces. It provides:

- **High throughput**: 10K spans/sec per collector instance
- **Low latency**: <100ms query latency (p95)
- **Data retention**: 7-day TTL with Cassandra
- **Complete instrumentation**: C++ SDK for service instrumentation
- **Visual analysis**: React-based web UI with timeline visualization

## Architecture

```
┌─────────────┐
│   Service   │──┐
│   (SDK)     │  │
└─────────────┘  │
                 │ gRPC
┌─────────────┐  │    ┌──────────────┐      ┌────────────┐
│   Service   │──┼───▶│  Collector   │─────▶│ Cassandra  │
│   (SDK)     │  │    │   (gRPC)     │      │  Cluster   │
└─────────────┘  │    └──────────────┘      └────────────┘
                 │                                 │
┌─────────────┐  │                                 │
│   Service   │──┘                                 │
│   (SDK)     │                                    │
└─────────────┘                                    │
                                                   │
                 ┌──────────────┐                 │
                 │    Query     │◀────────────────┘
                 │   Service    │
                 │  (REST API)  │
                 └──────────────┘
                        │
                        ▼
                 ┌──────────────┐
                 │   Web UI     │
                 │  (React)     │
                 └──────────────┘
```

## Tech Stack

- **Language**: C++17
- **Communication**: gRPC, Protocol Buffers
- **Storage**: Apache Cassandra
- **Frontend**: React, TypeScript, Recharts, Tailwind CSS
- **Containerization**: Docker, Docker Compose

## Quick Start

**Prerequisites**: Docker and Docker Compose only (no C++ toolchain needed!)

```bash
# Start full stack (when implemented)
docker-compose up -d

# Wait for services to be healthy
docker-compose ps

# Generate sample traffic (when implemented)
curl http://localhost:8081/users

# View traces in web UI
open http://localhost:3000
```

## Development (Docker-Based - No Local Installation Needed!)

**All development happens inside Docker containers.** Source code is mounted as volumes for hot-reloading.

### Build Development Environment

```bash
# Build the development container (includes all C++ tools and dependencies)
docker-compose -f docker-compose.dev.yml build dev-env
```

### Interactive Development

```bash
# Enter development shell
docker-compose -f docker-compose.dev.yml run --rm dev-env bash

# Inside the container, you have access to:
# - Full C++ toolchain (g++, cmake, make)
# - All dependencies (gRPC, Protobuf, Cassandra driver, Boost)
# - Source code at /workspace (mounted from host)

# Configure CMake
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug

# Build
cmake --build build -j$(nproc)

# Run tests
cd build && ctest -V --output-on-failure
```

### Using Helper Scripts

```bash
# Build C++ code (runs inside container)
./docker/build.sh

# Run tests (runs inside container)
./docker/test.sh
```

### Hot-Reloading Workflow

1. **Edit source files** on your host machine using your favorite editor
2. **Changes are immediately visible** inside the container (via volume mount)
3. **Re-run build** inside the container: `./docker/build.sh`
4. **No need to restart** the container or rebuild the image

### Local Cassandra for Testing

```bash
# Start Cassandra in development mode
docker-compose -f docker-compose.dev.yml up -d cassandra-dev

# Check Cassandra health
docker-compose -f docker-compose.dev.yml exec cassandra-dev cqlsh -e "describe keyspaces"
```

## Project Structure

```
distributed-tracing-cpp/
├── proto/              # Protocol Buffer definitions
├── sdk/                # Instrumentation SDK
│   ├── include/        # Public headers
│   └── src/            # Implementation
├── collector/          # Collector service (gRPC ingest)
├── query-service/      # Query service (REST API)
├── web-ui/             # React frontend
├── examples/           # Example instrumented services
├── tests/              # Tests
│   ├── unit/           # Unit tests
│   └── integration/    # Integration tests
├── docker/             # Docker configurations
├── cmake/              # CMake modules
└── docs/               # Documentation
```

## Implementation Progress

See [PROGRESS.md](PROGRESS.md) for detailed implementation status and phase tracking.

## Performance Targets

- **Throughput**: 10,000 spans/second per collector instance
- **Query Latency**: <100ms (p95) for trace retrieval
- **Retention**: 7 days with automatic TTL
- **High Availability**: 3-node Cassandra cluster

## Documentation

- [Architecture](docs/ARCHITECTURE.md) - System design and components
- [API Documentation](query-service/API.md) - REST API reference
- [Deployment](docs/DEPLOYMENT.md) - Production deployment guide
- [Development](docs/DEVELOPMENT.md) - Development workflow and best practices

## License

MIT License

## Contributing

Contributions welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

## Support

For issues and questions:
- GitHub Issues: [Create an issue](https://github.com/your-org/distributed-tracing-cpp/issues)
- Documentation: [docs/](docs/)
