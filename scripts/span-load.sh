#!/bin/sh
# Runs inside a grpcurl:latest-alpine container on the tracing network.
# Continuously submits small random span batches to the collector via gRPC
# so collector metrics (received/accepted/written) move in real time.

set -u

SERVICES="frontend api database payment-service order-service inventory-service"
OPERATIONS="GET_/users POST_/orders GET_/products process_payment create_order check_inventory"

rand() { # rand <max> -> 0..max-1
  echo $(( $(od -An -N2 -tu2 /dev/urandom | tr -d ' ') % $1 ))
}

pick() { # pick "<space list>"
  set -- $1
  n=$(rand $#)
  shift "$n"
  echo "$1"
}

b64() { # b64 <nbytes>
  head -c "$1" /dev/urandom | base64
}

while true; do
  BATCH=$(( $(rand 4) + 1 ))
  SPANS=""
  TRACE_ID=$(b64 16)
  TS=$(date -u +%Y-%m-%dT%H:%M:%SZ)
  i=0
  while [ "$i" -lt "$BATCH" ]; do
    SVC=$(pick "$SERVICES")
    OP=$(pick "$OPERATIONS" | tr '_' ' ')
    DUR=$(( ( $(rand 200) + 1 ) * 1000 ))
    SPAN="{\"trace_id\":\"$TRACE_ID\",\"span_id\":\"$(b64 8)\",\"service_name\":\"$SVC\",\"operation_name\":\"$OP\",\"start_time\":\"$TS\",\"duration_us\":\"$DUR\",\"kind\":\"SPAN_KIND_SERVER\",\"status\":\"STATUS_CODE_OK\"}"
    [ -n "$SPANS" ] && SPANS="$SPANS,"
    SPANS="$SPANS$SPAN"
    i=$(( i + 1 ))
  done
  grpcurl -plaintext -import-path /proto -proto collector.proto \
    -d "{\"spans\":[$SPANS]}" \
    tracing-collector:14250 tracing.proto.CollectorService/SubmitSpans >/dev/null 2>&1
  sleep 1
done
