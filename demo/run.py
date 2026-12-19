"""Run the C example on the PC. Store the event file and the lab notes in SQLite."""
import csv
import sqlite3
import subprocess
from datetime import datetime, timezone
from pathlib import Path

demo = Path(__file__).resolve().parent
build = demo.parent / "build"
logs = build / "logs"
logs.mkdir(parents=True, exist_ok=True)

# One identifier per run, shared by every step of this run.
run_id = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
log = logs / (run_id + ".csv")
if log.exists():
    raise FileExistsError(f"Log already exists for {run_id}")
partial = log.with_suffix(".part")
with (demo / "commands.txt").open("rb") as commands:
    subprocess.run([str(build / "device_log"), str(partial)], stdin=commands, check=True)
partial.rename(log)  # Only completed C runs get a .csv extension.

db_path = build / "device.db"
db = sqlite3.connect(db_path)
try:
    db.executescript((demo / "schema.sql").read_text(encoding="utf-8"))
    with db:  # Commit both imports together, or roll back both on failure.
        with log.open(newline="", encoding="utf-8") as file:
            for row in csv.DictReader(file):
                db.execute(
                    """INSERT INTO device_events
                       (run_id, step, event_name, state_before, state_after, accepted)
                       VALUES (?, ?, ?, ?, ?, ?)""",
                    (run_id, int(row["step"]), row["event_name"], row["state_before"],
                     row["state_after"], int(row["accepted"])),
                )

        # The LED observations are manual and independent of each host run.
        with (demo / "led_observations.csv").open(newline="", encoding="utf-8") as file:
            for row in csv.DictReader(file):
                db.execute(
                    """INSERT INTO led_observations (test_id, firmware, expected, observed)
                       VALUES (?, ?, ?, ?)
                       ON CONFLICT(test_id) DO UPDATE SET
                         firmware = excluded.firmware, expected = excluded.expected,
                         observed = excluded.observed""",
                    (int(row["test_id"]), row["firmware"], row["expected"], row["observed"]),
                )
finally:
    db.close()

print("Run ID (UTC):", run_id)
print("CSV:", log)
print("Database:", db_path)
