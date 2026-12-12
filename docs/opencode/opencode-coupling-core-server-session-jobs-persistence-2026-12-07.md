# OpenCode: связность Core, Server, Session, Jobs и Persistence

**Дата исследования:** 2026-12-07  
**Исследуемая ревизия:** `736eee925684b26e042bfbd55df105dc49ea63d6`  
**Репозиторий:** https://github.com/anomalyco/opencode  
**Назначение:** оценить физическую отделимость исполнительного runtime OpenCode для возможного использования в ADR.

> Это архитектурный анализ исходного кода зафиксированной ревизии. Он не является результатом сборки отдельного подмножества, прототипа интеграции или полного аудита всех импортов и зависимостей.

## 1. Краткий вывод

OpenCode допускает embedding на уровне host/runtime: в `packages/server/src/routes.ts` предусмотрен `createEmbeddedRoutes()`, который строит серверные маршруты без собственного listener; жизненный цикл и контроль доступа в таком режиме остаются за embedder.

Однако это **не означает**, что Core, Session, Jobs и Persistence являются независимыми подсистемами, которые можно включать по отдельности без существенной адаптации.

В исследованной ревизии:

- Server composition root собирает большой граф Core-сервисов;
- Session execution тесно связывает Session Store, Inbox, Bus, Job, Instance и Runner;
- Job использует общую базу, Session-модель и Inbox/Outbox-механизмы;
- recovery опирается на Session, Execution, Store, Bus, Jobs и инструменты;
- Bus использует Database и знает о Session/Location;
- blob storage встроен в модель хранения Session-сообщений и Inbox, а не выступает самостоятельным универсальным Artifact Store.

**Предварительный архитектурный вывод:** OpenCode проще рассматривать как целостную исполнительную среду, которую можно host/embed целиком, чем как библиотеку из пяти независимо подключаемых подсистем. Выборочное повторное использование отдельных механизмов остаётся возможным, но часто потребует адаптации или извлечения логики из текущего runtime.

## 2. Server composition: embedding существует, но граф остаётся большим

### Наблюдения в коде

`packages/server/src/routes.ts`:

- формирует `applicationServiceNodes` — крупный список сервисов, включающий Database, KV, Bus, Job, Project, Worktree, Session, Instance, SessionTransfer, InstructionEntry, плагины, PermissionSaved, Credential, SessionRestart, Automation, BlobStore и другие;
- объединяет их через `LayerNode.group`;
- создаёт стандартные замены для Database, Bus, Config, MCP, файловых сервисов и прочих runtime-зависимостей;
- собирает граф через `AppNodeBuilder.build(applicationServices, [...standard, ...overrides])`;
- поверх собранных сервисов строит API handlers, middleware, authorization, location/session context и HTTP router.

`createEmbeddedRoutes()` вызывает ту же внутреннюю `makeRoutes()`, но без собственного listener и без встроенной Basic Auth: embedder отвечает за access control. Возможны замены сервисов через `overrides`.

`packages/server/src/process.ts` создаёт HTTP server, запускает application scope, строит routes и запускает фоновые сервисы. Восстановление и lifecycle привязаны к host startup.

### Что это означает

Есть два разных утверждения:

1. **OpenCode можно встроить как hosted runtime.** Это подтверждается явной embedded API.
2. **OpenCode можно разобрать на независимые подсистемы и подключать произвольно.** Это из наличия embedded API не следует.

Embedded entry point повторно использует общий composition graph. Он не является минимальным API для независимого запуска только Tool Runtime, только Jobs или только Session.

### Оценка

- Host-level embedding: **подтверждено исходным кодом**.
- Выборочная композиция сервисов: **частично предусмотрена механизмом overrides**, но совместимость конкретных подмножеств не доказана.
- Минимальный автономный Core без Server-графа: **не подтверждён**.
- Независимый Jobs/Session runtime без остального Core: **не подтверждён и по текущим зависимостям маловероятен без адаптации**.

## 3. Session и Persistence

### Session Store

`packages/core/src/session/store.ts` реализует хранение и чтение Session, сообщений и связанных данных поверх общего Database service. Store использует Session SQL tables, историю сообщений, Inbox и blob hydration.

Это не просто репозиторий одного агрегата: Session Store обслуживает сообщения, контекст, медиа-ссылки, поиск, execution claims и связанные lifecycle-операции.

### Session Inbox

`packages/core/src/session/inbox.ts` использует Database и Bus. Admission входящего элемента оформляется через durable Session event. Inbox имеет собственную модель lifecycle, идемпотентное согласование по ID и контроль конфликтов. Промоция ожидающего ввода в видимое сообщение — отдельный шаг.

Следствие: Inbox не является независимой очередью, которую можно просто заменить внешней без изменения Session execution и event model.

### Blob storage

`packages/core/src/session/blob.ts` хранит байты по hash и связывает их с сообщениями/Inbox через blob references. При чтении refs гидратируются в содержимое; отсутствующий blob преобразуется в явное сообщение о недоступности.

Это полезный механизм хранения медиа Session, но не эквивалент универсальному Stored Object Storage ADR:
- область применения связана с Session messages и Inbox;
- ссылки и жизненный цикл привязаны к Session-модели;
- это не контракт общего хранилища инженерных объектов и версий;
- это не модель provenance/derivation.

### Database

`packages/core/src/database/database.ts` предоставляет общий SQLite service, миграции, bootstrap lock, настройки транзакций и режимы подключения, включая injected SQL client. Database является общей инфраструктурной зависимостью множества сервисов.

### Оценка

Persistence — не отдельный сменный адаптер только для Session. Это общий фундамент нескольких взаимосвязанных сервисов. Замена БД или выделение части таблиц требует анализа транзакционных границ, миграций, event projections, recovery и blob references.

## 4. Session Execution: центральная точка связности

`packages/core/src/session/execution.ts` показывает прямые зависимости от:

- Bus;
- CodeModeJob;
- Database;
- Job;
- Instance;
- SessionEvent;
- SessionInbox;
- SubagentReport;
- SessionRunCoordinator;
- SessionRunner;
- SessionStore;
- SessionSynthetic.

Сервис реализует resume, wake, interrupt, ожидание idle и управление активным исполнением. При старте исполнения durable claim записывается как write-ahead intent вместе с событием начала. Терминальные события освобождают claim; shutdown interruption сохраняет его для последующего восстановления.

Таким образом, Session execution — не просто цикл вызова модели. Он координирует долговременное состояние, активные process-local fibers, очередь входящих элементов, фоновые jobs, события и восстановление.

**Интеграционное следствие:** если ADR хочет использовать OpenCode execution как отдельную исполнительную подсистему, нужно принять либо адаптировать значительную часть его Session/Job/Bus/Persistence модели. Простая замена внутреннего Task на ADR Task не выглядит локальной операцией.

## 5. Jobs: process-local выполнение плюс долговременная запись

`packages/core/src/job.ts` сочетает:

- process-local registry активных jobs и их scopes;
- durable Job table;
- recovery descriptors;
- состояния выполнения и отмены;
- уведомления, привязанные к Session;
- subagent completion reports и outbox delivery.

Job зависит от Database и Bus, использует Session SQL tables и Session schema, а также типы сообщений Session. Фоновая запись сохраняется в контексте уведомления; доставка результата связана с Inbox родительской Session.

Это зрелый механизм фоновой работы, но не нейтральный общий Job engine, не знающий о Session.

### Оценка отделимости

- Использовать идеи durable job identity, recovery descriptor, distinction cancel vs shutdown interruption — реально.
- Взять Job service как есть без Session/Database/Bus — не подтверждено.
- Использовать Job как замену ADR Task Management — архитектурно неверно: Job описывает runtime background work OpenCode, а Task ADR — управляемую инженерную работу с полномочиями и собственным lifecycle.

## 6. Recovery: не отдельный модуль перезапуска

`packages/core/src/session/execution/restart.ts` прямо зависит от множества сервисов: Agent, BlobStore, Bus, Database, Environments, Instance, Job, Permission, Plugin, CodeMode, Session, SessionContext, Shell, Tools, VideoGeneration, SessionExecution, SessionHistory, SessionMessage, SessionStore, Inbox-related SQL и других.

Механизм:
- находит Session с неосвобождёнными execution claims;
- считает попытки восстановления до выполнения;
- ограничивает число попыток (по умолчанию 10);
- восстанавливает допустимые фоновые работы по типизированным recovery descriptors;
- обрабатывает orphaned child claims;
- учитывает, что повторное исполнение имеет at-least-once семантику и внешние side effects могут потребовать reconciliation.

Recovery явно предполагает гарантии managed-server lifecycle: предыдущий процесс должен быть подтверждённо завершён до sweep; произвольные серверы, разделяющие БД, не должны одновременно выполнять recovery sweep.

**Следствие:** recovery нельзя бездумно извлечь в отдельную библиотеку. Его корректность опирается на ownership process lifecycle, durable claims, Session execution, Job recovery и правила единственного активного host.

## 7. Event Bus: общая транзакционная ткань

`packages/core/src/bus.ts` предоставляет:
- live pub/sub;
- durable ordered per-aggregate log;
- replay/tailing;
- projector registration;
- commit callback, который выполняется в транзакции публикации durable event.

Bus зависит от Database, а в реализации также обращается к Session SQL и Location для маршрутизации событий. Важная настройка: сохранение event payloads опционально и по умолчанию выключено в исследованной конфигурации. Поэтому систему не следует называть полностью event-sourced.

Bus — не просто уведомления между несвязанными компонентами. Он участвует в согласовании транзакций, проекций, lifecycle и восстановления.

## 8. Карта существенных зависимостей

```text
Server composition root
  └── AppNodeBuilder / LayerNode group
      ├── Database
      ├── Bus ───────────────┐
      ├── Job                │
      ├── Session            │
      │   ├── Session Store ─┤
      │   ├── Inbox ─────────┤
      │   ├── Blob refs      │
      │   └── Execution      │
      │       ├── Runner     │
      │       ├── Job        │
      │       ├── Inbox      │
      │       ├── Store      │
      │       ├── Bus        │
      │       └── Coordinator│
      ├── Session Restart   │
      │   ├── Execution     │
      │   ├── Store         │
      │   ├── Job           │
      │   ├── Bus           │
      │   ├── Tools         │
      │   └── Session       │
      └── BlobStore         │
                            └── shared Database / event model
```

Схема намеренно показывает крупные зависимости, а не полный import graph.

## 9. Что реально отделимо

| Область | Что можно использовать | Что мешает взять целиком | Предварительный подход |
|---|---|---|---|
| Provider adapters | Адаптеры моделей, форматы запросов/ответов | Привязка к Core request/context conventions | Reuse с адаптацией |
| Tool runtime | Контракт tool, schemas, execution hooks | Permission, Session context, plugin lifecycle | Извлечь/адаптировать или host вместе с Core |
| MCP | Протокольную интеграцию и lifecycle соединений | Общая конфигурация, credentials, policy, Core services | Reuse после определения границы |
| Session/context | Механизмы сборки контекста и cache-aware prompt composition | Собственная модель Session, message history, DB, permissions | Reuse идей и отдельных алгоритмов |
| Jobs | Recovery descriptors, cancellation semantics, outbox patterns | Session-bound storage и notifications | Reuse механизмов; не переносить сервис без адаптации |
| Persistence | Migration/bootstrap, transaction/projector patterns | Общая схема и сильная связность сервисов | Изучить и перенести проверенные решения |
| Blob storage | Content hashing, reference accounting, hydration | Привязка к Session message/Inbox | Не считать заменой ADR Stored Object Storage |
| Server runtime | Embedded host и composition patterns | Большой service graph и lifecycle assumptions | Проверять как целый runtime, не как набор библиотек |
| Recovery | Durable claims, bounded retries, at-least-once handling | Зависимость от всего execution lifecycle | Переносить принципы; сервис — только вместе с зависимостями |

## 10. Значение для архитектуры ADR

У ADR уже установлены иные архитектурные основания:
- Orchestrator — интеллектуальная координирующая роль, а не серверный runtime;
- Task и Task Management владеют lifecycle инженерной работы;
- полномочия и принятие решений остаются в authority model ADR;
- независимая проверка QC не подменяется интеграцией результата исполнителем;
- Stored Object Storage отделён от Task Repository и не должен превращаться в Session-specific blob store.

Следовательно, OpenCode нельзя принимать в качестве архитектурного основания ADR без риска подменить эти границы его собственной моделью Session, permissions, jobs и server lifecycle.

Вместе с тем использование OpenCode как исполнительной среды не обязано нарушать архитектуру ADR, если ADR сохраняет внешний контроль над:
- созданием и жизненным циклом инженерных Task;
- назначением/делегированием работы;
- authority и approval;
- независимой проверкой;
- принятием результата Owner.

Это пока условие для проверки, а не подтверждённая интеграционная конструкция.

## 11. Обновлённый промежуточный вердикт

### Подтверждено
1. OpenCode имеет embedded server entry point без собственного listener.
2. Embedded entry point строит тот же крупный service graph.
3. Session, Execution, Jobs, Bus, Database и Recovery взаимосвязаны.
4. Blob storage в исследованной области ориентирован на Session media, а не на универсальные инженерные объекты.
5. Recovery опирается на ownership и lifecycle managed server.

### Не подтверждено
1. Что можно собрать минимальный OpenCode runtime из нескольких сервисов без существенных изменений.
2. Что Jobs можно использовать независимо от Session.
3. Что можно заменить OpenCode persistence на ADR persistence локально.
4. Что OpenCode Core можно принять как библиотеку без принятия значительной части его внутренних моделей.
5. Что стоимость сопровождения отдельного fork/адаптации будет ниже собственной реализации ADR.

### Текущая рекомендация
**Не принимать OpenCode целиком как фундамент ADR на основании зрелости его кода.** Продолжить оценку двух реалистичных путей:

- **Path A — Embedded execution subsystem:** host OpenCode как отдельный runtime, связанный с ADR через узкую внешнюю границу. ADR остаётся владельцем Task, authority, QC и принятия результатов.
- **Path B — Selective reuse:** использовать конкретные адаптеры, протокольные и execution-механизмы, перенося или адаптируя их в ADR без зависимости от полной модели OpenCode.

Сравнение этих путей требует следующего шага: определить внешний контракт между ADR и OpenCode и проверить, какие операции/состояния неизбежно пересекают границу. До этого нельзя честно оценить стоимость интеграции.

## 12. Источники кода

Все источники ниже относятся к одной зафиксированной ревизии:

`https://github.com/anomalyco/opencode/tree/736eee925684b26e042bfbd55df105dc49ea63d6`

Ключевые файлы:
- `packages/server/src/routes.ts`
- `packages/server/src/process.ts`
- `packages/core/src/session/store.ts`
- `packages/core/src/session/inbox.ts`
- `packages/core/src/session/blob.ts`
- `packages/core/src/session/execution.ts`
- `packages/core/src/session/execution/restart.ts`
- `packages/core/src/job.ts`
- `packages/core/src/database/database.ts`
- `packages/core/src/bus.ts`
- `packages/core/package.json`
- `packages/server/package.json`

В исследованной ревизии `@opencode/core` и `@opencode/server` объявляют MIT в своих package manifests. Это не заменяет аудит лицензий всех транзитивных и optional dependencies, bundling, runtime assets и внешних компонентов.
