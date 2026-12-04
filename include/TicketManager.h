#ifndef TICKET_MANAGER_H
#define TICKET_MANAGER_H

#include <string>
#include <vector>
#include "Ticket.h"

class TicketManager {
private:
    std::vector<Ticket> tickets;
    int nextId;

public:
    TicketManager();
    int createTicket(const std::string& title,
                     const std::string& description,
                     Priority priority = Priority::Medium);
    const std::vector<Ticket>& getTickets() const;
    const Ticket* findTicket(int id) const;
    bool updateTicketStatus(int id, Status newStatus);
    std::vector<Ticket> filterByStatus(Status status) const;
    std::vector<Ticket> filterByPriority(Priority priority) const;

    void saveToFile(const std::string& path) const;
    // false: file does not exist. Invalid/unreadable files throw an exception.
    bool loadFromFile(const std::string& path);
};

#endif
