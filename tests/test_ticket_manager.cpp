#include "TicketManager.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void expectFailure(const std::function<void()>& operation) {
    bool failed = false;
    try { operation(); }
    catch (const std::exception&) { failed = true; }
    require(failed, "Expected an exception");
}

void writeFile(const fs::path& path, const std::string& content) {
    std::ofstream output(path);
    output << content;
    output.close();
    require(static_cast<bool>(output), "Could not write test file");
}

int main() {
    const auto stamp = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    const fs::path directory = fs::temp_directory_path() /
                              ("it-ticket-tests-" + std::to_string(stamp));
    fs::create_directories(directory);
    int passed = 0, failed = 0;
    auto test = [&](const std::string& name, const std::function<void()>& body) {
        try {
            body();
            ++passed;
            std::cout << "[PASS] " << name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cerr << "[FAIL] " << name << ": " << error.what() << '\n';
        }
    };

    test("Automatic IDs, defaults and trimmed text", [] {
        TicketManager m;
        require(m.createTicket("  Internet  ", "  Offline  ") == 1, "First ID");
        require(m.createTicket("Printer", "Offline", Priority::High) == 2, "Second ID");
        require(m.findTicket(1)->getTitle() == "Internet", "Trim");
        require(m.findTicket(1)->getPriority() == Priority::Medium, "Default priority");
        require(m.findTicket(1)->getStatus() == Status::Open, "Default status");
    });
    test("Invalid data does not consume an ID", [] {
        TicketManager m;
        expectFailure([&] { m.createTicket(" \t ", "Text"); });
        expectFailure([&] { m.createTicket("Title", ""); });
        expectFailure([&] { m.createTicket("Title", "Text", static_cast<Priority>(9)); });
        expectFailure([&] { m.createTicket("Title\nNew line", "Text"); });
        expectFailure([&] { m.createTicket(std::string(121, 'x'), "Text"); });
        expectFailure([&] { m.createTicket("Title", std::string(2001, 'x')); });
        require(m.createTicket("Valid", "Text") == 1, "ID changed on failure");
    });
    test("Status updates, reopen and missing ID", [] {
        TicketManager m;
        m.createTicket("Internet", "Offline");
        require(m.updateTicketStatus(1, Status::InProgress), "Update");
        require(m.updateTicketStatus(1, Status::Resolved), "Resolve");
        require(m.updateTicketStatus(1, Status::Open), "Reopen");
        require(!m.updateTicketStatus(99, Status::Resolved), "Missing ID update");
        require(m.findTicket(99) == nullptr, "Missing ID lookup");
        expectFailure([&] { m.updateTicketStatus(1, static_cast<Status>(0)); });
        require(m.findTicket(1)->getStatus() == Status::Open, "Invalid update changed status");
    });
    test("Filters include only matching tickets", [] {
        TicketManager m;
        m.createTicket("A", "Details", Priority::High);
        m.createTicket("B", "Details", Priority::Low);
        m.createTicket("C", "Details", Priority::High);
        m.updateTicketStatus(2, Status::Resolved);
        require(m.filterByStatus(Status::Open).size() == 2, "Open count");
        require(m.filterByStatus(Status::Resolved).at(0).getId() == 2, "Resolved ticket");
        require(m.filterByPriority(Priority::High).size() == 2, "High priority count");
        require(m.filterByPriority(Priority::Medium).empty(), "Empty filter");
    });
    test("Save/load preserves quotes, UTF-8, states, priority and next ID", [&] {
        const auto path = (directory / "roundtrip.txt").string();
        TicketManager m;
        m.createTicket("Router \"A\"", "C:\\Users\\Darius; rețea, test", Priority::High);
        m.updateTicketStatus(1, Status::Resolved);
        m.saveToFile(path);
        TicketManager loaded;
        require(loaded.loadFromFile(path), "Load");
        const Ticket* t = loaded.findTicket(1);
        require(t && t->getTitle() == "Router \"A\"", "Quotes");
        require(t->getDescription() == "C:\\Users\\Darius; rețea, test", "Text roundtrip");
        require(t->getPriority() == Priority::High && t->getStatus() == Status::Resolved, "Enums");
        require(loaded.createTicket("Next", "Details") == 2, "Restored next ID");
    });
    test("Backup contains previous saved version", [&] {
        const auto path = (directory / "backup.txt").string();
        TicketManager m;
        m.createTicket("A", "Details");
        m.saveToFile(path);
        m.createTicket("B", "Details");
        m.saveToFile(path);
        TicketManager backup, latest;
        backup.loadFromFile(path + ".bak");
        latest.loadFromFile(path);
        require(backup.getTickets().size() == 1, "Previous snapshot");
        require(latest.getTickets().size() == 2, "Latest snapshot");
    });
    test("Missing and empty collections", [&] {
        TicketManager m;
        require(!m.loadFromFile((directory / "absent.txt").string()), "Missing file");
        const auto path = (directory / "empty.txt").string();
        m.saveToFile(path);
        m.createTicket("Old", "Details");
        m.loadFromFile(path);
        require(m.getTickets().empty(), "Empty snapshot");
        require(m.createTicket("New", "Details") == 1, "Empty snapshot ID");
    });
    test("Malformed file does not partially replace current data", [&] {
        const auto path = directory / "invalid.txt";
        const std::string valid = "1 2 1 \"Valid\" \"Details\"\n";
        const std::vector<std::string> badFiles = {
            "", "BAD 1 3\n", "IT_TICKET_MANAGER 2 3\n",
            "IT_TICKET_MANAGER 1 0\n", "IT_TICKET_MANAGER 1 3 extra\n",
            "IT_TICKET_MANAGER 1 3\n" + valid + valid,
            "IT_TICKET_MANAGER 1 3\n" + valid + "2 9 1 \"Bad\" \"Details\"\n",
            "IT_TICKET_MANAGER 1 3\n2 2 9 \"Bad\" \"Details\"\n",
            "IT_TICKET_MANAGER 1 2\n2 2 1 \"Bad\" \"Details\"\n",
            "IT_TICKET_MANAGER 1 3\n-1 2 1 \"Bad\" \"Details\"\n",
            "IT_TICKET_MANAGER 1 3\n1 2 1 \"\" \"Details\"\n",
            "IT_TICKET_MANAGER 1 3\n1 2 1 \"Title\" \"Unclosed\n",
            "IT_TICKET_MANAGER 1 3\n1 2 1 Title Details\n",
            "IT_TICKET_MANAGER 1 3\n1 2 1 \"Title\" \"Details\" garbage\n"
        };
        for (const std::string& data : badFiles) {
            TicketManager m;
            m.createTicket("Original", "Keep this");
            writeFile(path, data);
            expectFailure([&] { m.loadFromFile(path.string()); });
            require(m.getTickets().size() == 1 && m.findTicket(1)->getTitle() == "Original",
                    "Memory changed after load failure");
            require(m.createTicket("Next", "Details") == 2, "Next ID changed after load failure");
        }
    });
    test("Invalid save destination does not destroy original data", [&] {
        const auto path = directory / "blocked.txt";
        TicketManager m;
        m.createTicket("Original", "Details");
        m.saveToFile(path.string());
        fs::create_directory(path.string() + ".bak");
        m.createTicket("New", "Details");
        expectFailure([&] { m.saveToFile(path.string()); });
        TicketManager original;
        original.loadFromFile(path.string());
        require(original.getTickets().size() == 1, "Original lost after failed save");
        expectFailure([&] { m.saveToFile(directory.string()); });
        expectFailure([&] { m.saveToFile(""); });
    });
    test("Missing primary file with backup requires recovery", [&] {
        const auto path = (directory / "recovery.txt").string();
        writeFile(path + ".bak", "IT_TICKET_MANAGER 1 1\n");
        TicketManager m;
        expectFailure([&] { m.loadFromFile(path); });
    });
    test("ID exhaustion fails without inserting a ticket", [&] {
        const auto path = directory / "exhausted.txt";
        writeFile(path, "IT_TICKET_MANAGER 1 " + std::to_string(std::numeric_limits<int>::max()) + "\n");
        TicketManager m;
        m.loadFromFile(path.string());
        expectFailure([&] { m.createTicket("New", "Details"); });
        require(m.getTickets().empty(), "Ticket inserted with exhausted ID");
    });
    fs::remove_all(directory);
    std::cout << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
