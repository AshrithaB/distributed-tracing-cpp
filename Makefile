.PHONY: help up down fresh build test-data logs status clean health metrics dashboard span-load query-load

# Colors for output
GREEN  := \033[0;32m
YELLOW := \033[0;33m
RED    := \033[0;31m
NC     := \033[0m # No Color

help: ## Show this help message
	@echo "$(GREEN)Distributed Tracing System - Makefile Commands$(NC)"
	@echo ""
	@grep -E '^[a-zA-Z_-]+:.*?## .*$$' $(MAKEFILE_LIST) | sort | awk 'BEGIN {FS = ":.*?## "}; {printf "  $(YELLOW)%-15s$(NC) %s\n", $$1, $$2}'
	@echo ""

# ==============================================================================
# Development Workflow
# ==============================================================================

up: ## Start all services (Cassandra, Collector, Query Service, Web UI)
	@echo "$(GREEN)Starting all services...$(NC)"
	docker-compose up -d
	@echo "$(YELLOW)Waiting for services to be ready (60s)...$(NC)"
	@sleep 60
	@echo "$(GREEN)Services started!$(NC)"
	@echo ""
	@echo "$(GREEN)🚀 Web UI available at: http://localhost:3000$(NC)"
	@echo "$(YELLOW)📊 Query API available at: http://localhost:16686$(NC)"
	@echo "$(YELLOW)📈 Collector metrics at: http://localhost:9091/metrics$(NC)"
	@echo ""
	@$(MAKE) status

down: ## Stop all services
	@echo "$(YELLOW)Stopping all services...$(NC)"
	docker-compose down
	@docker-compose -f docker-compose.dev.yml down 2>/dev/null || true
	@echo "$(GREEN)Services stopped$(NC)"

fresh: down clean build ## Stop services, clean data, build, and start fresh
	@echo "$(GREEN)Starting fresh deployment...$(NC)"
	docker-compose up -d
	@echo "$(YELLOW)Waiting for services to be ready (60s)...$(NC)"
	@sleep 60
	@$(MAKE) verify-schema
	@$(MAKE) test-data
	@echo "$(GREEN)Fresh deployment complete with test data!$(NC)"
	@echo ""
	@echo "$(GREEN)🚀 Web UI available at: http://localhost:3000$(NC)"
	@echo "$(YELLOW)Try exploring the traces in the Web UI!$(NC)"
	@echo ""
	@$(MAKE) status

restart: ## Restart all services
	@echo "$(YELLOW)Restarting all services...$(NC)"
	docker-compose restart
	@sleep 10
	@$(MAKE) status

open: ## Open Web UI in browser
	@echo "$(GREEN)Opening Web UI in browser...$(NC)"
	@open http://localhost:3000 2>/dev/null || xdg-open http://localhost:3000 2>/dev/null || echo "$(YELLOW)Please open http://localhost:3000 in your browser$(NC)"

# ==============================================================================
# Building
# ==============================================================================

build: ## Build C++ services inside dev container
	@echo "$(GREEN)Building C++ services...$(NC)"
	./docker/build.sh
	@echo "$(GREEN)Build complete!$(NC)"

rebuild: clean build ## Clean and rebuild everything

# ==============================================================================
# Testing & Data
# ==============================================================================

test-data: ## Insert sample test data into Cassandra
	@echo "$(GREEN)Inserting test data...$(NC)"
	@docker-compose exec -T cassandra cqlsh < scripts/insert-test-data.cql
	@echo "$(GREEN)Test data inserted!$(NC)"
	@echo ""
	@echo "$(YELLOW)View traces in the Web UI:$(NC)"
	@echo "  🚀 http://localhost:3000"
	@echo ""
	@echo "$(YELLOW)Or try the API directly:$(NC)"
	@echo "  curl http://localhost:16686/api/services"
	@echo "  curl http://localhost:16686/api/traces?service=frontend"

generate-load: ## Generate load test traffic (requires running services)
	@echo "$(YELLOW)Generating load test traffic...$(NC)"
	@bash scripts/generate-load.sh

dashboard: ## Serve the metrics dashboard at http://localhost:8088
	@echo "$(GREEN)Starting metrics dashboard on http://localhost:8088$(NC)"
	@python3 dashboard/serve.py 8088

span-load: ## Continuously send random spans to the collector via gRPC
	@docker rm -f span-loadgen 2>/dev/null || true
	@docker run -d --name span-loadgen \
		--network distributed-tracing-cpp_tracing-network \
		--entrypoint sh \
		-v "$(PWD)/proto:/proto:ro" \
		-v "$(PWD)/scripts/span-load.sh:/span-load.sh:ro" \
		fullstorydev/grpcurl:latest-alpine /span-load.sh
	@echo "$(GREEN)Span load generator running (docker rm -f span-loadgen to stop)$(NC)"

query-load: ## Continuously hit the query-service REST API
	@bash scripts/query-load.sh

verify-schema: ## Verify Cassandra schema is applied
	@echo "$(GREEN)Verifying Cassandra schema...$(NC)"
	@docker-compose exec -T cassandra cqlsh -e "USE tracing; DESCRIBE TABLES;" || \
		(echo "$(RED)Schema not found, applying...$(NC)" && \
		 docker-compose exec -T cassandra cqlsh -f /docker-entrypoint-initdb.d/01-schema.cql)

# ==============================================================================
# Monitoring & Status
# ==============================================================================

status: ## Show status of all services
	@echo "$(GREEN)Service Status:$(NC)"
	@docker-compose ps
	@echo ""
	@echo "$(GREEN)Health Checks:$(NC)"
	@-curl -s http://localhost:9091/health 2>/dev/null | jq '.' && echo "  ✓ Collector: http://localhost:9091" || echo "  $(RED)✗ Collector not responding$(NC)"
	@-curl -s http://localhost:16686/health 2>/dev/null | jq '.' && echo "  ✓ Query Service: http://localhost:16686" || echo "  $(RED)✗ Query Service not responding$(NC)"
	@-curl -s -o /dev/null -w "%{http_code}" http://localhost:3000 2>/dev/null | grep -q "200" && echo "  ✓ Web UI: http://localhost:3000" || echo "  $(RED)✗ Web UI not responding$(NC)"
	@-docker-compose exec -T cassandra cqlsh -e "SELECT now() FROM system.local;" > /dev/null 2>&1 && echo "  ✓ Cassandra: localhost:9042" || echo "  $(RED)✗ Cassandra not responding$(NC)"

health: ## Check health of all services
	@echo "$(GREEN)Collector Health:$(NC)"
	@curl -s http://localhost:9091/health | jq '.'
	@echo ""
	@echo "$(GREEN)Query Service Health:$(NC)"
	@curl -s http://localhost:16686/health | jq '.'

metrics: ## Show Prometheus metrics from services
	@echo "$(GREEN)Collector Metrics:$(NC)"
	@curl -s http://localhost:9091/metrics | grep -E "^(collector_|# )" | head -20
	@echo ""
	@echo "$(GREEN)Query Service Metrics:$(NC)"
	@curl -s http://localhost:16686/metrics | grep -E "^(query_service_|# )" | head -20

logs: ## Show logs from all services
	docker-compose logs -f

logs-collector: ## Show collector logs
	docker-compose logs -f collector

logs-query: ## Show query service logs
	docker-compose logs -f query-service

logs-cassandra: ## Show Cassandra logs
	docker-compose logs -f cassandra

logs-ui: ## Show Web UI logs
	docker-compose logs -f web-ui

# ==============================================================================
# Cassandra Operations
# ==============================================================================

cqlsh: ## Open Cassandra CQL shell
	docker-compose exec cassandra cqlsh

cassandra-status: ## Show Cassandra cluster status
	docker-compose exec cassandra nodetool status

query-spans: ## Query spans from Cassandra
	@echo "$(GREEN)Recent spans in Cassandra:$(NC)"
	@docker-compose exec -T cassandra cqlsh -e "USE tracing; SELECT service_name, operation_name, start_time FROM spans LIMIT 10;"

query-services: ## Query service_operations table
	@echo "$(GREEN)Services in Cassandra:$(NC)"
	@docker-compose exec -T cassandra cqlsh -e "USE tracing; SELECT * FROM service_operations;"

# ==============================================================================
# API Testing
# ==============================================================================

test-api: ## Test all API endpoints
	@echo "$(GREEN)Testing API endpoints...$(NC)"
	@echo ""
	@echo "$(YELLOW)GET /api/services:$(NC)"
	@curl -s http://localhost:16686/api/services | jq '.'
	@echo ""
	@echo "$(YELLOW)GET /api/operations?service=frontend:$(NC)"
	@curl -s "http://localhost:16686/api/operations?service=frontend" | jq '.'
	@echo ""
	@echo "$(YELLOW)GET /api/traces?service=frontend:$(NC)"
	@curl -s "http://localhost:16686/api/traces?service=frontend" | jq '.'

test-trace: ## Test getting a specific trace (usage: make test-trace TRACE_ID=abc123...)
	@echo "$(GREEN)Getting trace $(TRACE_ID)...$(NC)"
	@curl -s "http://localhost:16686/api/traces/$(TRACE_ID)" | jq '.'

# ==============================================================================
# Cleanup
# ==============================================================================

clean: ## Remove build artifacts and volumes (WARNING: deletes all data)
	@echo "$(RED)Cleaning build artifacts and data...$(NC)"
	docker-compose down -v
	rm -rf build/
	@echo "$(GREEN)Cleanup complete$(NC)"

clean-data: ## Remove only Cassandra data volumes
	@echo "$(RED)Removing Cassandra data...$(NC)"
	docker-compose down -v
	@echo "$(GREEN)Data removed$(NC)"

# ==============================================================================
# Development
# ==============================================================================

shell: ## Open shell in dev container
	docker-compose run --rm dev-env bash

test: build ## Run unit tests
	@echo "$(GREEN)Running unit tests...$(NC)"
	./docker/test.sh

# ==============================================================================
# Quick Commands
# ==============================================================================

.DEFAULT_GOAL := help
