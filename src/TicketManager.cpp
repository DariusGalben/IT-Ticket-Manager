#include "TicketManager.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace fs = std::filesystem;

TicketManager::TicketManager() : nextId(1) {}

int TicketManager::createTicket(const std::string& title,
                                const std::string& description,
                                Priority priority) {
    if (nextId == std::numeric_limits<int>::max()) {
        throw std::overflow_error("No more ticket IDs are available.");
    }
    Ticket ticket(nextId, title, description, priority);
    tickets.push_back(ticket);
    nextId++;
    return ticket.getId();
}

const std::vector<Ticket>& TicketManager::getTickets() const { return tickets; }

const Ticket* TicketManager::findTicket(int id) const {
    for (const Ticket& ticket : tickets) {
        if (ticket.getId() == id) return &ticket;
    }
    return nullptr;
}

bool TicketManager::updateTicketStatus(int id, Status newStatus) {
    for (Ticket& ticket : tickets) {
        if (ticket.getId() == id) {
            ticket.setStatus(newStatus);
            return true;
        }
    }
    return false;
}

std::vector<Ticket> TicketManager::filterByStatus(Status status) const {
    std::vector<Ticket> result;
    for (const Ticket& ticket : tickets) {
        if (ticket.getStatus() == status) result.push_back(ticket);
    }
    return result;
}

std::vector<Ticket> TicketManager::filterByPriority(Priority priority) const {
    std::vector<Ticket> result;
    for (const Ticket& ticket : tickets) {
        if (ticket.getPriority() == priority) result.push_back(ticket);
    }
    return result;
}

void TicketManager::saveToFile(const std::string& path) const {
    if (path.empty()) throw std::runtime_error("The data path cannot be empty.");
    fs::path target(path);
    fs::path temporary(path + ".tmp");
    fs::path backup(path + ".bak");
    if (!target.parent_path().empty()) {
        fs::create_directories(target.parent_path());
    }
    if (fs::exists(target) && !fs::is_regular_file(target)) {
        throw std::runtime_error("Data path is not a regular file.");
    }
    if (fs::exists(temporary) && !fs::is_regular_file(temporary)) {
        throw std::runtime_error("Temporary path is not a regular file.");
    }

    // Write the complete new snapshot before moving the existing data file.
    std::ofstream output(temporary, std::ios::trunc);
    if (!output) throw std::runtime_error("Cannot open temporary data file.");
    output << "IT_TICKET_MANAGER 1 " << nextId << '\n';
    for (const Ticket& ticket : tickets) {
        output << ticket.getId() << ' '
               << static_cast<int>(ticket.getPriority()) << ' '
               << static_cast<int>(ticket.getStatus()) << ' '
               << std::quoted(ticket.getTitle()) << ' '
               << std::quoted(ticket.getDescription()) << '\n';
    }
    output.close();
    if (!output) throw std::runtime_error("Writing data failed. Previous data was not replaced.");

    const bool hadOriginal = fs::exists(target);
    if (hadOriginal) {
        if (fs::exists(backup)) {
            if (!fs::is_regular_file(backup)) {
                throw std::runtime_error("Backup path is not a regular file.");
            }
            fs::remove(backup);
        }
        fs::rename(target, backup);
    }
    try {
        fs::rename(temporary, target);
    } catch (...) {
        if (hadOriginal) {
            std::error_code error;
            fs::rename(backup, target, error);
            if (error) {
                throw std::runtime_error("Save failed. Recover previous data from: " + backup.string());
            }
        }
        throw std::runtime_error("Cannot replace data file; previous data was preserved.");
    }
}

bool TicketManager::loadFromFile(const std::string& path) {
    if (path.empty()) throw std::runtime_error("The data path cannot be empty.");
    if (!fs::exists(path)) {
        // A missing primary file with a backup may mean an interrupted save.
        if (fs::exists(path + ".bak")) {
            throw std::runtime_error("Primary data file is missing. Restore the .bak file first.");
        }
        return false;
    }
    if (!fs::is_regular_file(path)) {
        throw std::runtime_error("Data path is not a regular file.");
    }
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open data file.");
    std::string line, signature;
    int version = 0, loadedNextId = 0;
    char extra;
    if (!std::getline(input, line)) throw std::runtime_error("Empty data file.");
    std::istringstream header(line);
    if (!(header >> signature >> version >> loadedNextId) ||
        signature != "IT_TICKET_MANAGER" || version != 1 ||
        loadedNextId <= 0 || (header >> extra)) {
        throw std::runtime_error("Invalid data file header.");
    }

    // Parse into a separate collection; invalid input never partially replaces memory.
    std::vector<Ticket> loaded;
    std::set<int> ids;
    int largestId = 0;
    int lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
        std::istringstream row(line);
        int id = 0, priority = 0, status = 0;
        std::string title, description;
        const std::string error = "Invalid ticket at line " + std::to_string(lineNumber) + ".";
        if (!(row >> id >> priority >> status)) throw std::runtime_error(error);
        row >> std::ws;
        if (row.peek() != '"' || !(row >> std::quoted(title))) throw std::runtime_error(error);
        row >> std::ws;
        if (row.peek() != '"' || !(row >> std::quoted(description)) || (row >> extra)) {
            throw std::runtime_error(error);
        }
        if (id <= 0 || id >= loadedNextId || priority < 1 || priority > 3 ||
            status < 1 || status > 3 || !ids.insert(id).second) {
            throw std::runtime_error(error);
        }
        Ticket ticket(id, title, description, static_cast<Priority>(priority));
        ticket.setStatus(static_cast<Status>(status));
        loaded.push_back(ticket);
        if (id > largestId) largestId = id;
    }
    if (input.bad() || (input.fail() && !input.eof())) {
        throw std::runtime_error("Reading data failed.");
    }
    if (loadedNextId <= largestId) throw std::runtime_error("Invalid next ticket ID.");
    tickets = std::move(loaded);
    nextId = loadedNextId;
    return true;
}
