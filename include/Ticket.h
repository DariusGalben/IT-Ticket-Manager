#ifndef TICKET_H
#define TICKET_H

#include <string>

enum class Status { Open = 1, InProgress = 2, Resolved = 3 };
enum class Priority { Low = 1, Medium = 2, High = 3 };

class Ticket {
private:
    int id;
    std::string title;
    std::string description;
    Status status;
    Priority priority;

public:
    Ticket(int id, const std::string& title,
           const std::string& description,
           Priority priority = Priority::Medium);

    int getId() const;
    std::string getTitle() const;
    std::string getDescription() const;
    Status getStatus() const;
    Priority getPriority() const;
    std::string getStatusText() const;
    std::string getPriorityText() const;
    void setStatus(Status newStatus);
};

#endif
