# Test Scripts

This directory contains scripts for testing and load generation.

## Scripts

### insert-test-data.cql
Inserts sample test data into Cassandra for testing the query API.

**Data includes:**
- 4 complete traces with multiple spans
- Mix of successful and error traces
- Multiple services (frontend, api, database, payment-service, etc.)
- Parent-child span relationships

**Usage:**
```bash
make test-data
# OR
docker-compose exec -T cassandra cqlsh < scripts/insert-test-data.cql
```

### generate-load.sh
Generates random load test data.

**Usage:**
```bash
make generate-load
# OR
./scripts/generate-load.sh
```

**Configuration:**
- Default: 100 traces
- Random services and operations
- Random durations (10ms - 500ms)
- 90% success, 10% errors

## Test Data Details

### Trace 1: Frontend → API → Database (Success)
- Trace ID: `11111111222222223333333344444444`
- 4 spans showing full request flow
- Services: frontend, api, database
- Total duration: 250ms

### Trace 2: Frontend → API (Error)
- Trace ID: `55555555666666667777777788888888`
- 2 spans showing failed request
- Error status on both spans
- Total duration: 50ms

### Trace 3: Payment Service (Single Span)
- Trace ID: `99999999aaaaaaaabbbbbbbbcccccccc`
- 1 internal span
- Service: payment-service
- Duration: 500ms

### Trace 4: Complex Multi-Service
- Trace ID: `aaaaaaaa11111111bbbbbbbb22222222`
- 4 spans: api-gateway → order-service → (inventory-service + payment-service)
- Total duration: 800ms
