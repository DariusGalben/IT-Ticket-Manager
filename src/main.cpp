#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include "TicketManager.h"

bool readNumber(const std::string& prompt, int minimum, int maximum, int& value) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) return false;
        std::istringstream input(line);
        char extra;
        if ((input >> value) && !(input >> extra) &&
            value >= minimum && value <= maximum) return true;
        std::cout << "Enter a whole number between " << minimum
                  << " and " << maximum << ".\n";
    }
}

bool readText(const std::string& prompt, std::size_t limit, std::string& text) {
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, text)) return false;
        const auto first = text.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            std::cout << "This field cannot be empty.\n";
            continue;
        }
        const auto last = text.find_last_not_of(" \t\r\n");
        text = text.substr(first, last - first + 1);
        if (text.size() <= limit && text.find_first_of("\r\n") == std::string::npos) return true;
        std::cout << "Enter a single line, at most " << limit << " bytes.\n";
    }
}

bool readPriority(Priority& priority) {
    std::cout << "1. Low\n2. Medium\n3. High\n";
    int choice;
    if (!readNumber("Choose priority: ", 1, 3, choice)) return false;
    priority = static_cast<Priority>(choice);
    return true;
}

bool readStatus(Status& status) {
    std::cout << "1. Open\n2. In progress\n3. Resolved\n";
    int choice;
    if (!readNumber("Choose status: ", 1, 3, choice)) return false;
    status = static_cast<Status>(choice);
    return true;
}

void printTicket(const Ticket& ticket) {
    std::cout << "\nID: " << ticket.getId()
              << "\nTitle: " << ticket.getTitle()
              << "\nDescription: " << ticket.getDescription()
              << "\nPriority: " << ticket.getPriorityText()
              << "\nStatus: " << ticket.getStatusText() << '\n';
}

void printTickets(const std::vector<Ticket>& tickets) {
    if (tickets.empty()) {
        std::cout << "No matching tickets.\n";
        return;
    }
    std::cout << "Tickets found: " << tickets.size() << '\n';
    for (const Ticket& ticket : tickets) printTicket(ticket);
}

bool saveChanges(const TicketManager& manager, const std::string& path, bool& dirty) {
    try {
        manager.saveToFile(path);
        dirty = false;
        std::cout << "Saved to: " << path << '\n';
        return true;
    } catch (const std::exception& error) {
        std::cerr << "Save failed: " << error.what()
                  << "\nChanges are still in memory. Use option 7 to retry.\n";
        return false;
    }
}

bool createTicket(TicketManager& manager, bool& dirty) {
    std::string title, description;
    Priority priority;
    std::cout << "\nCREATE TICKET\n";
    if (!readText("Title: ", 120, title) ||
        !readText("Description: ", 2000, description) ||
        !readPriority(priority)) return false;
    const int id = manager.createTicket(title, description, priority);
    dirty = true;
    std::cout << "Ticket created with ID: " << id << '\n';
    return true;
}

bool viewTicket(const TicketManager& manager) {
    int id;
    if (!readNumber("Ticket ID: ", 1, std::numeric_limits<int>::max(), id)) return false;
    const Ticket* ticket = manager.findTicket(id);
    if (ticket != nullptr) printTicket(*ticket);
    else std::cout << "Ticket not found.\n";
    return true;
}

bool changeTicketStatus(TicketManager& manager, bool& dirty) {
    int id;
    if (!readNumber("Ticket ID: ", 1, std::numeric_limits<int>::max(), id)) return false;
    if (manager.findTicket(id) == nullptr) {
        std::cout << "Ticket not found.\n";
        return true;
    }
    Status status;
    if (!readStatus(status)) return false;
    manager.updateTicketStatus(id, status);
    dirty = true;
    std::cout << "Ticket status updated successfully.\n";
    return true;
}

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: ticket-manager [data-file]\n";
        return 1;
    }
    const std::string path = argc == 2 ? argv[1] : "data/tickets.txt";
    TicketManager manager;
    try {
        if (manager.loadFromFile(path)) {
            std::cout << "Loaded " << manager.getTickets().size() << " ticket(s).\n";
        } else {
            std::cout << "No saved data yet. Starting with an empty list.\n";
        }
    } catch (const std::exception& error) {
        std::cerr << "Cannot load data: " << error.what()
                  << "\nStartup stopped to protect the existing file.\n";
        return 1;
    }

    bool running = true;
    bool dirty = false;
    while (running) {
        std::cout << "\nIT TICKET MANAGER\n"
                  << "1. Create ticket\n"
                  << "2. List all tickets\n"
                  << "3. View ticket details\n"
                  << "4. Change ticket status\n"
                  << "5. Filter by status\n"
                  << "6. Filter by priority\n"
                  << "7. Save now\n"
                  << "0. Exit\n\n";
        int choice;
        if (!readNumber("Choose an option: ", 0, 7, choice)) break;
        try {
            switch (choice) {
                case 1:
                    running = createTicket(manager, dirty);
                    if (running) saveChanges(manager, path, dirty);
                    break;
                case 2:
                    printTickets(manager.getTickets());
                    break;
                case 3:
                    running = viewTicket(manager);
                    break;
                case 4:
                    running = changeTicketStatus(manager, dirty);
                    if (running && dirty) saveChanges(manager, path, dirty);
                    break;
                case 5: {
                    Status status;
                    running = readStatus(status);
                    if (running) printTickets(manager.filterByStatus(status));
                    break;
                }
                case 6: {
                    Priority priority;
                    running = readPriority(priority);
                    if (running) printTickets(manager.filterByPriority(priority));
                    break;
                }
                case 7:
                    saveChanges(manager, path, dirty);
                    break;
                case 0:
                    if (dirty && !saveChanges(manager, path, dirty)) {
                        int discard;
                        if (!readNumber("Discard unsaved changes? 1 = yes, 0 = return: ",
                                        0, 1, discard)) {
                            running = false;
                        } else {
                            running = discard == 0;
                        }
                    } else {
                        running = false;
                    }
                    break;
            }
        } catch (const std::exception& error) {
            std::cerr << "Error: " << error.what() << '\n';
        }
    }
    if (dirty) {
        std::cerr << "Exited with unsaved changes.\n";
        return 1;
    }
    std::cout << "Goodbye!\n";
    return 0;
}
