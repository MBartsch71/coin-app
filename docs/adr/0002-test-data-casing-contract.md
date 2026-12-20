# ADR-0002: Test-data casing contract — TEST_ prefix strictly uppercase

- Status: accepted
- Date: 2026-12-19
- Deciders: Matthias (with Hermes as mentor/reviewer)

## Context

During slice 1, a single lowercase character (`Test_gold` vs `TEST_Gold` in the seed INSERT) caused a compound failure: the assertion searched for the all-caps string and failed, *and* the cleanup's `DELETE ... WHERE name LIKE 'TEST_%'` (case-sensitive in PostgreSQL) could not match the wrongly-cased row — so every test run left one more litter row behind. Underway the schema's `UNIQUE(owner, name)` constraint then started rejecting re-inserts, surfacing as confusing duplicate-key errors. One typo produced three different failure modes and manual database forensics.

Fixture cleanup by prefix-matching only works when every participant agrees byte-for-byte on the prefix.

## Decision

**All test/fixture data uses the `TEST_` prefix written strictly uppercase; names compared in assertions are written out literally and identically in seed, assertion, and cleanup.** Where a test seeds data inline (no shared fixture helper yet), the same rule applies — casing is part of the fixture contract, not a stylistic detail.

When the first shared fixture helper is extracted (planned once a second test needs seeding), it owns the prefix constant and the cleanup statements; tests stop hand-writing DELETEs.

## Consequences

### Positive
- Cleanup reliably matches what tests create — no litter accumulation in the disposable test DB.
- One casing rule is trivially checkable in review (and grep-able).
- The schema's unique constraints caught the symptom early; combining contract + constraint makes drift loud instead of silent.

### Negative / Risks
- None beyond discipline; the rule exists to make a class of typo loud rather than silent.

## Alternatives considered

- Case-insensitive cleanup (`ILIKE`) — rejected: it would silently swallow *legitimately* non-test rows that happen to match and hides casing bugs instead of exposing them.
- Randomized unique suffixes per test run (e.g. `TEST_<pid>`) — deferred: robust but noisier; reconsider if parallel test execution ever becomes a goal.
- Cleanup by explicit id list (track ids inserted, delete exactly those) — robust; adopt inside the future fixture helper if prefix cleanup ever proves fragile.

## References

- Slice 1 debug session, 2026-12-19 (the incident this ADR records)
- Legacy fixture convention `tests/coin_fixtures.hpp` (`TEST_%`, clean before and after)
