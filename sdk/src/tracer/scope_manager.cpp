#include "tracer/scope_manager.h"

#include "tracer/span.h"

namespace tracing {

thread_local std::vector<Span*> ScopeManager::active_spans_;

void ScopeManager::Activate(Span* span) {
  if (span) {
    active_spans_.push_back(span);
  }
}

void ScopeManager::Deactivate(Span* span) {
  if (span && !active_spans_.empty() && active_spans_.back() == span) {
    active_spans_.pop_back();
  }
}

Span* ScopeManager::Active() {
  return active_spans_.empty() ? nullptr : active_spans_.back();
}

}  // namespace tracing
