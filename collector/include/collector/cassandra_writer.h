#pragma once

#include "span.pb.h"
#include "config.h"
#include <cassandra.h>
#include <memory>
#include <string>
#include <vector>

namespace tracing {
namespace collector {

// Cassandra writer for persisting spans
class CassandraWriter {
public:
    explicit CassandraWriter(const CollectorConfig& config);
    ~CassandraWriter();

    // Initialize connection to Cassandra
    bool Initialize();

    // Write a batch of spans to Cassandra
    bool WriteBatch(const std::vector<proto::Span>& spans);

    // Close connection
    void Close();

    // Check if connected
    bool IsConnected() const { return connected_; }

private:
    CollectorConfig config_;
    CassCluster* cluster_{nullptr};
    CassSession* session_{nullptr};
    const CassPrepared* prepared_statement_{nullptr};
    bool connected_{false};

    // Prepare statements
    bool PrepareStatements();

    // Convert proto timestamp to CassStatement
    void BindTimestamp(CassStatement* statement, size_t index,
                      const google::protobuf::Timestamp& timestamp);
};

}  // namespace collector
}  // namespace tracing
