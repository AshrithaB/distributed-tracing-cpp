#ifndef TRACER_SCOPE_MANAGER_H
#define TRACER_SCOPE_MANAGER_H

#include <vector>

namespace tracing {

class Span;

// ScopeManager manages the thread-local active span stack
class ScopeManager {
 public:
  ScopeManager() = default;
  ~ScopeManager() = default;

  // Activate a span (push to stack)
  void Activate(Span* span);

  // Deactivate a span (pop from stack)
  void Deactivate(Span* span);

  // Get the currently active span
  Span* Active();

 private:
  // Thread-local stack of active spans
  static thread_local std::vector<Span*> active_spans_;
};

}  // namespace tracing

#endif  // TRACER_SCOPE_MANAGER_H
