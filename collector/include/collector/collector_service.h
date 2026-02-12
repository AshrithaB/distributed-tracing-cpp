#pragma once

#include "collector.grpc.pb.h"
#include "config.h"
#include "span_buffer.h"
#include "metrics.h"
#include <grpcpp/grpcpp.h>
#include <memory>
#include <atomic>

namespace tracing {
namespace collector {

// gRPC Collector Service implementation
class CollectorServiceImpl final : public proto::CollectorService::Service {
public:
    CollectorServiceImpl(
        std::shared_ptr<ConcurrentSpanBuffer> buffer,
        std::shared_ptr<Metrics> metrics,
        const CollectorConfig& config
    );

    // Handle span submission
    grpc::Status SubmitSpans(
        grpc::ServerContext* context,
        const proto::SubmitSpansRequest* request,
        proto::SubmitSpansResponse* response
    ) override;

    // Health check
    grpc::Status Health(
        grpc::ServerContext* context,
        const proto::HealthRequest* request,
        proto::HealthResponse* response
    ) override;

private:
    std::shared_ptr<ConcurrentSpanBuffer> buffer_;
    std::shared_ptr<Metrics> metrics_;
    CollectorConfig config_;
    std::chrono::steady_clock::time_point start_time_;
};

}  // namespace collector
}  // namespace tracing
