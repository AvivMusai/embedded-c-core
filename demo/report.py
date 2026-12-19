"""Run the SELECTs on the local database, or use the included example before the first run."""
import sqlite3
from pathlib import Path

demo = Path(__file__).resolve().parent
database = demo.parent / "build" / "device.db"
if not database.exists():
    database = demo.parent / "examples" / "device.db"

print("Reading", database.parent.name + "/" + database.name)
db = sqlite3.connect(database.as_uri() + "?mode=ro", uri=True)
try:
    query = ""
    for line in (demo / "queries.sql").read_text(encoding="utf-8").splitlines():
        query += line + "\n"
        if sqlite3.complete_statement(query):
            result = db.execute(query)
            print("\n" + query.strip().splitlines()[0].lstrip("- "))
            print(" | ".join(column[0] for column in result.description))
            for row in result:
                print(" | ".join(map(str, row)))
            query = ""
finally:
    db.close()
