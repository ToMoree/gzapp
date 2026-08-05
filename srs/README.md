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
| `product.md` | MVP definition accepted, v0.7 |
| `requirements.md` | MVP scope accepted, v0.6 |
| `user_flows.md` | MVP UX accepted, v0.4 |
| `architecture.md` | MVP source structure accepted, v0.6 |
| `data_model.md` | MVP SQLite schema and repository baseline implemented, v0.4 |
| `coding_rules.md` | Accepted, v0.2 |
| `testing.md` | App smoke, database integration and domain test gates accepted, v0.6 |

## Maintenance Rules

- Product behavior must be represented by a requirement identifier.
- Requirements must be testable and include acceptance criteria.
- Important architecture decisions must be recorded in `decisions/`.
- Update document status when a document is reviewed or accepted.
