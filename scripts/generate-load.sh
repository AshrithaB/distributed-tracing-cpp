#!/bin/bash
# Generate load test traffic for the distributed tracing system

set -e

GREEN='\033[0;32m'
YELLOW='\033[0;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}Generating load test data...${NC}"

# Configuration
NUM_TRACES=100
SERVICES=("frontend" "api" "database" "payment-service" "order-service" "inventory-service")
OPERATIONS=("GET /users" "POST /orders" "GET /products" "process_payment" "create_order" "check_inventory")

# Generate random hex string
random_hex() {
  local length=$1
  openssl rand -hex $((length / 2))
}

# Generate current timestamp in milliseconds
current_time_ms() {
  date +%s%3N
}

echo -e "${YELLOW}Generating $NUM_TRACES traces...${NC}"

for i in $(seq 1 $NUM_TRACES); do
  # Generate random trace ID (32 hex chars = 16 bytes)
  TRACE_ID=$(random_hex 32)

  # Random number of spans per trace (1-5)
  NUM_SPANS=$((RANDOM % 5 + 1))

  # Random service and operation
  SERVICE=${SERVICES[$((RANDOM % ${#SERVICES[@]}))]}
  OPERATION=${OPERATIONS[$((RANDOM % ${#OPERATIONS[@]}))]}

  # Random duration (10ms - 500ms)
  DURATION=$((RANDOM % 490000 + 10000))

  # Random status (90% OK, 10% ERROR)
  if [ $((RANDOM % 10)) -eq 0 ]; then
    STATUS=2  # ERROR
  else
    STATUS=1  # OK
  fi

  # Get current timestamp
  TIMESTAMP=$(current_time_ms)

  # Insert root span
  SPAN_ID=$(random_hex 16)

  docker-compose exec -T cassandra cqlsh -e "
    USE tracing;
    INSERT INTO spans (trace_id, span_id, parent_span_id, service_name, operation_name, start_time, duration_us, kind, status)
    VALUES (0x${TRACE_ID}, 0x${SPAN_ID}, null, '${SERVICE}', '${OPERATION}', ${TIMESTAMP}, ${DURATION}, 2, ${STATUS});

    INSERT INTO service_operations (service_name, operation_name)
    VALUES ('${SERVICE}', '${OPERATION}');
  " > /dev/null 2>&1

  # Show progress every 10 traces
  if [ $((i % 10)) -eq 0 ]; then
    echo -e "${YELLOW}Generated $i/$NUM_TRACES traces...${NC}"
  fi
done

echo -e "${GREEN}Load generation complete!${NC}"
echo ""
echo -e "${YELLOW}Verifying data:${NC}"
docker-compose exec -T cassandra cqlsh -e "USE tracing; SELECT COUNT(*) as total_spans FROM spans;"
echo ""
echo -e "${GREEN}Test the API:${NC}"
echo "  curl http://localhost:16686/api/services"
echo "  curl 'http://localhost:16686/api/traces?service=frontend'"
