# Validation record

Environment: Linux, g++ (Debian 14.2.0-19) 14.2.0.

CMake configure/build succeeded with warnings enabled. CTest passed both registered suites (C++ and CLI). The optional CLI suite covered restart persistence and save failure as well as menu input. GitHub-hosted CI and native Windows/macOS builds were not executed.

```text
[PASS] Automatic IDs, defaults and trimmed text
[PASS] Invalid data does not consume an ID
[PASS] Status updates, reopen and missing ID
[PASS] Filters include only matching tickets
[PASS] Save/load preserves quotes, UTF-8, states, priority and next ID
[PASS] Backup contains previous saved version
[PASS] Missing and empty collections
[PASS] Malformed file does not partially replace current data
[PASS] Invalid save destination does not destroy original data
[PASS] Missing primary file with backup requires recovery
[PASS] ID exhaustion fails without inserting a ticket
11 passed, 0 failed.
```
