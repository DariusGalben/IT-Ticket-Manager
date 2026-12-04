#include "Ticket.h"
#include <stdexcept>

namespace {
// Trim outer spaces; reject empty or multiline fields.
std::string checkedText(const std::string& text, std::size_t limit) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        throw std::invalid_argument("Title and description cannot be empty.");
    }
    if (text.find_first_of("\r\n") != std::string::npos) {
        throw std::invalid_argument("Use a single line for each field.");
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    std::string result = text.substr(first, last - first + 1);
    if (result.size() > limit) {
        throw std::invalid_argument("Text is too long (title: 120 bytes, description: 2000 bytes).");
    }
    return result;
}
}

Ticket::Ticket(int id, const std::string& title,
               const std::string& description, Priority priority)
    : id(id), title(checkedText(title, 120)),
      description(checkedText(description, 2000)),
      status(Status::Open), priority(priority) {
    if (id <= 0) {
        throw std::invalid_argument("Ticket ID must be positive.");
    }
    if (priority != Priority::Low && priority != Priority::Medium &&
        priority != Priority::High) {
        throw std::invalid_argument("Invalid priority.");
    }
}

int Ticket::getId() const { return id; }
std::string Ticket::getTitle() const { return title; }
std::string Ticket::getDescription() const { return description; }
Status Ticket::getStatus() const { return status; }
Priority Ticket::getPriority() const { return priority; }

std::string Ticket::getStatusText() const {
    switch (status) {
        case Status::Open: return "Open";
        case Status::InProgress: return "In progress";
        case Status::Resolved: return "Resolved";
    }
    return "Unknown";
}

std::string Ticket::getPriorityText() const {
    switch (priority) {
        case Priority::Low: return "Low";
        case Priority::Medium: return "Medium";
        case Priority::High: return "High";
    }
    return "Unknown";
}

void Ticket::setStatus(Status newStatus) {
    if (newStatus != Status::Open && newStatus != Status::InProgress &&
        newStatus != Status::Resolved) {
        throw std::invalid_argument("Invalid status.");
    }
    status = newStatus;
}
