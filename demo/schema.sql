-- One row for each known event processed by the host state machine.
CREATE TABLE IF NOT EXISTS device_events (
    run_id       TEXT    NOT NULL,
    step         INTEGER NOT NULL CHECK (step > 0),
    event_name   TEXT    NOT NULL,
    state_before TEXT    NOT NULL,
    state_after  TEXT    NOT NULL,
    accepted     INTEGER NOT NULL CHECK (accepted IN (0, 1)),
    PRIMARY KEY (run_id, step),
    CHECK (accepted = 1 OR state_before = state_after)
);

-- Two manual observations from the lab notes, independent of all PC runs.
CREATE TABLE IF NOT EXISTS led_observations (
    test_id  INTEGER PRIMARY KEY,
    firmware TEXT NOT NULL,
    expected TEXT NOT NULL,
    observed TEXT NOT NULL
);
