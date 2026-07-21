#!/bin/bash
# Generates steady query-service API traffic so its metrics move.
# Run on the host: ./scripts/query-load.sh [interval-seconds]

INTERVAL="${1:-1}"
BASE="http://localhost:16686"
SERVICES=(frontend api database payment-service order-service)

while true; do
  SVC=${SERVICES[$((RANDOM % ${#SERVICES[@]}))]}
  case $((RANDOM % 4)) in
    0) curl -sf "$BASE/api/services" >/dev/null ;;
    1) curl -sf "$BASE/api/traces?service=$SVC" >/dev/null ;;
    2) curl -sf "$BASE/api/operations?service=$SVC" >/dev/null ;;
    3) TRACE=$(curl -sf "$BASE/api/traces?service=$SVC" |
         python3 -c "import sys,json;d=json.load(sys.stdin);ts=d.get('traces') or [];print(ts[0]['trace_id'] if ts else '')" 2>/dev/null)
       [ -n "$TRACE" ] && curl -sf "$BASE/api/traces/$TRACE" >/dev/null ;;
  esac
  sleep "$INTERVAL"
done
