#ifndef TRACER_TRACER_CONFIG_H
#define TRACER_TRACER_CONFIG_H

#include <chrono>
#include <memory>
#include <string>

namespace tracing {

// Forward declarations
class Reporter;
class Sampler;

// Configuration for the tracer
struct TracerConfig {
  // Service name for all spans created by this tracer
  std::string service_name = "unknown-service";

  // Collector endpoint (will be used in Phase 4)
  std::string collector_endpoint = "localhost:14250";

  // Maximum queue size for async reporter (Phase 4)
  size_t max_queue_size = 10000;

  // Batch size for span submission (Phase 4)
  size_t batch_size = 100;

  // Flush interval for async reporter (Phase 4)
  std::chrono::seconds flush_interval{1};

  // Sampling rate (0.0 - 1.0) - Phase 4
  double sampling_rate = 1.0;

  // Enable/disable tracing
  bool enabled = true;

  // Reporter for sending finished spans (Phase 4)
  std::shared_ptr<Reporter> reporter;

  // Sampler for sampling decisions (Phase 4)
  std::shared_ptr<Sampler> sampler;
};

}  // namespace tracing

#endif  // TRACER_TRACER_CONFIG_H
