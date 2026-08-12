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
8. `commit_conventions.md`
9. Relevant records in `decisions/`

## Feature Technical Plans

- `image_recognition_technical_plan.md`：图片 OCR、摄像头辅助识别与符号图识别的端侧技术路线、开源选型和实施门禁。

## Pending Ideas

- `backlog_ideas.md`：记录尚未完成必要性、范围和方案论证的产品想法；其中内容不是已接受需求，
  不直接进入实现计划。

## Document Status

| Document | Status |
| --- | --- |
| `product.md` | MVP creation and execution UX accepted, v1.0 |
| `requirements.md` | Creation, formatting and forward-jump behavior accepted, v0.9 |
| `user_flows.md` | Creation, formatting and repeatable forward-jump flow accepted, v0.7 |
| `architecture.md` | Page navigation and C++ jump capability boundary implemented, v1.8 |
| `data_model.md` | Schema v2 and generalized forward-jump state documented, v0.7 |
| `coding_rules.md` | Accepted, database base hardening rules added, v0.3 |
| `testing.md` | Creation UI, formatting and forward-jump gates established, v1.8 |
| `commit_conventions.md` | Git commit log format adopted, v1.0 |
| `image_recognition_technical_plan.md` | Text OCR desktop PoC implementation started, v0.2 |
| `backlog_ideas.md` | Candidate ideas pending validation, v0.1 |

## Maintenance Rules

- Product behavior must be represented by a requirement identifier.
- Requirements must be testable and include acceptance criteria.
- Important architecture decisions must be recorded in `decisions/`.
- Update document status when a document is reviewed or accepted.
