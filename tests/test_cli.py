"""Optional end-to-end checks; Python standard library only."""
from pathlib import Path
import subprocess
import sys
import tempfile

executable = str(Path(sys.argv[1]).resolve())

def check(condition, message):
    if not condition:
        raise RuntimeError(message)

def run(path, inputs):
    return subprocess.run([executable, str(path)], input=inputs,
                          text=True, capture_output=True, timeout=10)

with tempfile.TemporaryDirectory(prefix='ticket-cli-') as folder:
    data = Path(folder) / 'nested' / 'tickets.txt'
    session = run(data, 'abc\n2abc\n1.5\n8\n2\n1\n\nInternet\nOffline\n3\n'
                        '1\nPrinter\nQueue blocked\n1\n4\n1\n2\n3\n1\n'
                        '5\n2\n6\n3\n3\n99\n4\n99\n7\n0\n')
    check(session.returncode == 0, session.stderr)
    check(session.stdout.count('Enter a whole number between 0 and 7.') == 4,
          'Invalid menu entries were accepted')
    check('This field cannot be empty.' in session.stdout, 'Empty title accepted')
    check('Ticket created with ID: 2' in session.stdout, 'Second ticket missing')
    check('Status: In progress' in session.stdout, 'State update missing')
    check('Tickets found: 1' in session.stdout, 'Filter output missing')
    check(session.stdout.count('Ticket not found.') == 2, 'Missing-ID handling')
    check(data.exists(), 'No saved data')
    restarted = run(data, '2\n1\nThird\nDetails\n2\n0\n')
    check(restarted.returncode == 0, restarted.stderr)
    check('Loaded 2 ticket(s).' in restarted.stdout, 'Restart did not restore data')
    check('Ticket created with ID: 3' in restarted.stdout, 'ID was reused')
    before = data.read_bytes()
    cancelled = run(data, '1\nIncomplete ticket\n')
    check(cancelled.returncode == 0, 'EOF did not terminate')
    check(data.read_bytes() == before, 'Incomplete ticket was saved')
    data.write_text('broken data\n', encoding='utf-8')
    broken = run(data, '0\n')
    check(broken.returncode != 0, 'Corrupt file accepted')
    check(data.read_text() == 'broken data\n', 'Corrupt original was overwritten')

    blocked = Path(folder) / 'blocked.txt'
    Path(str(blocked) + '.tmp').mkdir()
    failure = run(blocked, '1\nA\nB\n2\n0\n1\n')
    check(failure.returncode == 1, 'Unsaved exit must be nonzero')
    check('Save failed:' in failure.stderr, 'Save failure not reported')
    check('Discard unsaved changes?' in failure.stdout, 'No exit confirmation')
    check(not blocked.exists(), 'Failed save unexpectedly produced a file')

print('CLI checks passed: invalid input, ticket operations, filters, persistence, EOF, corrupt data and save failure.')
