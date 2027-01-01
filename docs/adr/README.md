# Architecture Decision Records

Numbering: 0001–0002 native; 0003–0011 ported from legacy; 0012+ accumulate natively (API encoding, money strings, template plumbing). 0003–0011 was
legacy coin-app project (each carries a "Ported from legacy ADR-XXX" note).

The **full legacy ADR history (0001–0013)** remains in
`~/projects/coin-app-legacy/docs/adr/` — consult it for the complete
decision timeline. Superseded/deferred legacy ADRs and their successors:

| Legacy ADR | Fate in this repo |
|---|---|
| 0001 crow framework | ported as [0011](0011-crow-as-web-framework.md) |
| 0002 config via env | ported as [0003](0003-config-via-environment-variables.md) |
| 0003 repository pattern | ported as [0004](0004-repository-pattern-for-db-access.md) |
| 0004 std::expected errors | ported as [0005](0005-std-expected-for-error-handling.md) |
| 0005 env isolation (podman) | superseded — embodied in requirements D5 + [0008](0008-container-lifecycle-via-quadlet.md) |
| 0006 test strategy | ported as [0006](0006-test-strategy-unit-integration-e2e.md) |
| 0007 env wrapper | ported as [0007](0007-test-environment-via-wrapper-script.md) |
| 0008 quadlet lifecycle | ported as [0008](0008-container-lifecycle-via-quadlet.md) |
| 0009 purchase price required | superseded — new schema models purchases as entities |
| 0010 prod deploy | ported as [0009](0009-prod-deployment-systemd-deploy-script.md) |
| 0011 PRG | deferred — import when HTML forms land |
| 0012 field contract | ported as [0010](0010-field-contract-and-error-taxonomy.md) |
| 0013 web decomposition | superseded by [0001](0001-composition-root-web-lib-from-day-one.md) |
