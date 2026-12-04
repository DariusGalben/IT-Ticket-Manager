# IT Ticket Manager

A C++17 console application for tracking IT support requests. Create tickets, assign priorities, update their status, find requests by ID, and filter the queue. Changes are saved automatically and restored on the next launch.

This is a personal learning and portfolio project by Darius Galben, developed around object-oriented C++, standard-library containers, file handling, input validation, and automated tests.

## Features

- Automatically assigned positive ticket IDs.
- Title, description, priority (Low / Medium / High), and status (Open / In progress / Resolved).
- Create and list tickets; view a single ticket by ID.
- Update status, including reopening resolved requests.
- Filter by status or priority.
- Automatic saving after successful changes, plus a manual save option.
- Versioned text storage with quoted strings, including spaces, quotes, and backslashes.
- Previous-snapshot `.bak` file; staged writes through a `.tmp` file.
- Invalid input is rejected with a readable message. Invalid data files stop startup instead of being overwritten.
- C++ tests and optional Python CLI integration tests.
- GitHub Actions configuration for building and testing after publication.

## Requirements

- A compiler with C++17 and `std::filesystem` support (GCC 9+ recommended for these commands).
- CMake 3.20+ for the CMake workflow.
- Python 3 is optional: it enables the CLI integration test. The app itself requires no Python or third-party libraries.

Commands below target Linux or WSL. Run them from the project root.

## Build and run with CMake

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/ticket-manager
```

On Ubuntu/WSL, install missing build tools with:

```bash
sudo apt update
sudo apt install build-essential cmake
```

## Build directly with g++

```bash
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp src/Ticket.cpp src/TicketManager.cpp -o build/ticket-manager
./build/ticket-manager
```

The default data path is `data/tickets.txt`, relative to the **current working directory**. Always launching from the project root keeps the same data location. You may instead provide an explicit path:

```bash
./build/ticket-manager /absolute/path/to/tickets.txt
```

## Usage

```text
IT TICKET MANAGER
1. Create ticket
2. List all tickets
3. View ticket details
4. Change ticket status
5. Filter by status
6. Filter by priority
7. Save now
0. Exit
```

1. Select **1**, enter a title and description, and choose a priority.
2. Select **2** to view the queue, or **3** to inspect one ID.
3. Select **4**, enter the ID, and choose the new status.
4. Use **5** or **6** to display a filtered list.
5. Select **0** to exit. Normal changes have already been saved.

If a save fails, changes remain in memory. Option **7** retries the save. Exiting with unsaved changes requests confirmation; if the input stream closes, the program reports unsaved changes and exits with a nonzero status.

Example ticket output:

```text
ID: 1
Title: Internet connection unavailable
Description: The office computer cannot access the network.
Priority: High
Status: In progress
```

A recorded demonstration is available in [docs/demo-session.txt](docs/demo-session.txt).

## Try the included sample

Use a separate data file to avoid replacing your own tickets:

```bash
mkdir -p data
cp examples/tickets-demo.txt data/demo.txt
./build/ticket-manager data/demo.txt
```

The sample contains three fictional tickets. Only use the copy command when `data/demo.txt` can be overwritten.

## Tests

```bash
ctest --test-dir build --output-on-failure
```

CMake always registers the C++ test executable when `BUILD_TESTING` is enabled (the default). If Python 3 is found during configuration, it also registers the CLI test.

The C++ suite has 11 named scenarios covering IDs and defaults, invalid data, status updates, filters, round-trip storage, backups, empty collections, malformed input, failed saves, recovery conditions, and ID exhaustion. The malformed-file scenario checks multiple invalid forms.

The CLI suite checks invalid numeric input, empty titles, creation, details, status updates, filters, restart persistence, incomplete input, corrupted storage, and a failed save.

Without CMake:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude tests/test_ticket_manager.cpp src/Ticket.cpp src/TicketManager.cpp -o build/ticket-tests
./build/ticket-tests
python3 tests/test_cli.py ./build/ticket-manager
```

The tests create temporary data and do not read or modify your application's tickets.

## Code organization

| File | Responsibility |
| --- | --- |
| `include/Ticket.h`, `src/Ticket.cpp` | One ticket, field validation, enum values, status changes |
| `include/TicketManager.h`, `src/TicketManager.cpp` | Collection, ID allocation, queries, updates, persistence |
| `src/main.cpp` | Menu, input parsing, display, autosave orchestration |
| `tests/test_ticket_manager.cpp` | C++ behavior tests |
| `tests/test_cli.py` | Optional end-to-end CLI checks |
| `CMakeLists.txt` | Build and test configuration |
| `.github/workflows/ci.yml` | GitHub build/test workflow |

## Data format and recovery

The first line contains a signature, format version and next available ID:

```text
IT_TICKET_MANAGER 1 4
1 3 2 "Internet issue" "The office computer is offline."
```

Each record is `ID PRIORITY STATUS "TITLE" "DESCRIPTION"`. Priorities are 1=Low, 2=Medium, 3=High. Statuses are 1=Open, 2=In progress, 3=Resolved. `std::quoted` handles escaping; this is a custom text format, not CSV or JSON.

Loading validates the entire file before replacing the in-memory collection. Duplicate IDs, invalid enums, malformed records and inconsistent next-ID values are rejected.

Saving first writes and closes a complete `.tmp` file, then moves the existing primary file to `.bak`, then installs the new file. Ordinary installation failures attempt to restore the previous file. A missing primary file with a backup stops startup so the application cannot silently create an empty replacement.

For recovery, close the app, preserve the current files, inspect the backup and restore it as the primary file. For example, after checking that the backup is the desired version:

```bash
# Preserve an existing primary file before replacing it:
cp data/tickets.txt data/tickets-before-recovery.txt
# If the primary file is absent, skip the preceding command.
cp data/tickets.txt.bak data/tickets.txt
```

The backup is the **previous saved snapshot**, not the latest unsaved changes. This is not a transactional database or a guarantee against power loss; files are not explicitly fsynced. Do not run multiple instances against the same data path.

## Scope and limitations

- Local, single-user CLI application; no accounts, server, GUI, or multi-user locking.
- No ticket deletion, assignment to technicians, timestamps, or priority editing in this version.
- Any defined status may be selected; resolved tickets can be reopened.
- Single-line titles (120 bytes) and descriptions (2000 bytes). UTF-8 characters may occupy multiple bytes.
- Search and filtering use linear scans. Filters return copies for a simple ownership model.
- `findTicket()` returns a non-owning pointer. Use it immediately; adding tickets or loading data can invalidate it.
- Local runtime files are ignored by Git. The repository includes only fictional sample data.
- Tested on Linux with GCC; native Windows/macOS builds have not been verified here.

## Learning notes

See [docs/EXPLICATII_RO.md](docs/EXPLICATII_RO.md) for a Romanian explanation of the implementation, and [GHID_PORNIRE_RO.md](GHID_PORNIRE_RO.md) for replacing the earlier local version and preparing publication.
