#pragma once

#include <string>
#include <vector>

namespace hatogin::world {

struct DomainEvent {
    std::string source;
    std::string type;
    std::string payload;
};

class EventBus {
  public:
    void emit(DomainEvent event) {
        events_.push_back(std::move(event));
    }

    [[nodiscard]] const std::vector<DomainEvent>& events() const noexcept {
        return events_;
    }

    void clear() noexcept {
        events_.clear();
    }

  private:
    std::vector<DomainEvent> events_;
};

} // namespace hatogin::world
