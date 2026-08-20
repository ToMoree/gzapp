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
| `product.md` | Interaction v0.2 product scope accepted, v1.1 |
| `requirements.md` | Interaction v0.2 product behavior accepted, v1.1 |
| `user_flows.md` | Multi-project and redesigned navigation flows accepted, v0.9 |
| `architecture.md` | Interaction v0.2 architecture migration accepted, v1.9 |
| `data_model.md` | Schema v3 multi-project migration implemented, v0.9 |
| `coding_rules.md` | Accepted, database base hardening rules added, v0.3 |
| `testing.md` | Interaction v0.2 implementation gates established, v1.9 |
| `commit_conventions.md` | Git commit log format adopted, v1.0 |
| `image_recognition_technical_plan.md` | Text OCR desktop PoC implementation started, v0.2 |
| `backlog_ideas.md` | Candidate ideas pending validation, v0.1 |

## Maintenance Rules

- Product behavior must be represented by a requirement identifier.
- Requirements must be testable and include acceptance criteria.
- Important architecture decisions must be recorded in `decisions/`.
- Update document status when a document is reviewed or accepted.
