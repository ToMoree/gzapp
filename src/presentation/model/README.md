# Model

组织业务流程并与 `application` Service 协作，为 ViewModel 提供稳定的 C++ 状态和操作结果。

Model 可以读取 Service 返回的 `domain` 值类型，但不直接访问 Repository、`database/base`、
`QSqlQuery` 或 SQL。持久化失败时继续保留最后一次成功状态，禁止乐观发布未保存的新状态。
