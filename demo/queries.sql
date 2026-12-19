-- 1. Read the latest run in execution order.
SELECT step, event_name, state_before, state_after, accepted
FROM device_events
WHERE run_id = (SELECT MAX(run_id) FROM device_events)
ORDER BY step;

-- 2. For each state, which events were rejected in that run?
SELECT state_before, event_name, COUNT(*) AS rejections
FROM device_events
WHERE run_id = (SELECT MAX(run_id) FROM device_events)
  AND accepted = 0
GROUP BY state_before, event_name
ORDER BY rejections DESC, state_before, event_name;

-- 3. Compare all saved runs, including those without any rejections.
SELECT run_id, COUNT(*) AS attempts, SUM(accepted) AS accepted_count,
       COUNT(*) - SUM(accepted) AS rejected_count
FROM device_events
GROUP BY run_id
ORDER BY run_id DESC;

-- 4. Compare the expected behaviour with the two manual observations.
SELECT test_id, firmware, expected, observed,
       CASE WHEN expected = observed THEN 'PASS' ELSE 'REVIEW' END AS result
FROM led_observations
ORDER BY test_id;
