# SRS Index

This directory is the project's source of truth for product and engineering decisions.

## Reading Order

1. `product.md`
2. `requirements.md`
3. `user_flows.md`
4. `architecture.md`
5. `data_model.md`
6. `coding_rules.md`
7. `testing.md`
8. Relevant records in `decisions/`

## Document Status

| Document | Status |
| --- | --- |
| `product.md` | MVP definition accepted, v0.8 |
| `requirements.md` | MVP scope and step timing accepted, v0.7 |
| `user_flows.md` | MVP UX, timing and first-step jump accepted, v0.5 |
| `architecture.md` | App dependency assembly and first interactive QML pages implemented, v1.6 |
| `data_model.md` | Schema v2 and Step execution state persistence implemented, v0.6 |
| `coding_rules.md` | Accepted, database base hardening rules added, v0.3 |
| `testing.md` | App composition and QML smoke gate established, v1.6 |

## Maintenance Rules

- Product behavior must be represented by a requirement identifier.
- Requirements must be testable and include acceptance criteria.
- Important architecture decisions must be recorded in `decisions/`.
- Update document status when a document is reviewed or accepted.
