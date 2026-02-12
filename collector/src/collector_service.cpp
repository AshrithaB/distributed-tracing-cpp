#include "collector/collector_service.h"
#include <sstream>

namespace tracing {
namespace collector {

CollectorServiceImpl::CollectorServiceImpl(
    std::shared_ptr<ConcurrentSpanBuffer> buffer,
    std::shared_ptr<Metrics> metrics,
    const CollectorConfig& config
) : buffer_(buffer),
    metrics_(metrics),
    config_(config),
    start_time_(std::chrono::steady_clock::now()) {
}

grpc::Status CollectorServiceImpl::SubmitSpans(
    grpc::ServerContext* context,
    const proto::SubmitSpansRequest* request,
    proto::SubmitSpansResponse* response
) {
    const auto& spans = request->spans();
    size_t span_count = spans.size();

    metrics_->IncrementSpansReceived(span_count);

    if (span_count == 0) {
        response->set_accepted(0);
        response->set_rejected(0);
        response->set_message("No spans provided");
        return grpc::Status::OK;
    }

    // Convert to vector and push to buffer
    std::vector<proto::Span> span_vec(spans.begin(), spans.end());
    size_t accepted = buffer_->Push(span_vec);
    size_t rejected = span_count - accepted;

    metrics_->IncrementSpansAccepted(accepted);
    metrics_->IncrementSpansDropped(rejected);
    metrics_->SetBufferSize(buffer_->Size());

    response->set_accepted(accepted);
    response->set_rejected(rejected);

    if (rejected > 0) {
        response->set_message("Buffer full, some spans dropped");
    } else {
        response->set_message("OK");
    }

    return grpc::Status::OK;
}

grpc::Status CollectorServiceImpl::Health(
    grpc::ServerContext* context,
    const proto::HealthRequest* request,
    proto::HealthResponse* response
) {
    response->set_status("healthy");
    response->set_version(config_.version);

    // Calculate uptime
    auto now = std::chrono::steady_clock::now();
    auto uptime_seconds = std::chrono::duration_cast<std::chrono::seconds>(
        now - start_time_
    ).count();

    std::ostringstream oss;
    oss << uptime_seconds << "s";
    response->set_uptime(oss.str());

    return grpc::Status::OK;
}

}  // namespace collector
}  // namespace tracing
