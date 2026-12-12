# OpenCode --- Общая архитектурная карта

**Исследование:** ADR / Engineer Skeleton\
**Дата:** 2026-12-07\
**Репозиторий:** `anomalyco/opencode`\
**Зафиксированная ревизия:** `736eee925684b26e042bfbd55df105dc49ea63d6`\
**Назначение:** пункт 1 --- общая архитектурная карта перед матрицей
интеграции.

> Карта отражает изученную ревизию, а не гарантированно актуальное
> состояние `dev`. Это карта ответственности и основных связей, не
> исчерпывающий граф импортов.

## 1. Главный вывод

OpenCode --- единый application runtime с несколькими клиентскими
оболочками и несколькими вариантами hosting/deployment.

Его нельзя корректно описать как «CLI + агент» или как «набор
MCP-инструментов».

-   **Core** содержит основную прикладную функциональность и
    исполнительную логику.
-   **Server** выступает composition root: собирает сервисы Core,
    связывает их с API и управляет runtime lifecycle.
-   **Protocol / Schema / Client** образуют типизированную границу между
    сервером и клиентами.
-   **CLI/TUI, Browser GUI, Desktop и SDK** предоставляют разные способы
    запуска и взаимодействия.
-   Один и тот же сервисный граф может работать как обычный Node HTTP
    server либо как embedded fetch handler в хост-среде.

Ключевое различие: **Core --- набор способностей; Server --- собранная и
работающая система, которая предоставляет эти способности через
runtime.**

## 2. Архитектурная карта

``` text
                 OWNER / EXTERNAL INTEGRATOR
                           |
          +----------------+-------------------+
          |                |                   |
       CLI + TUI       Browser GUI           SDK
          |                |                   |
          |             Desktop                 |
          |          (Electron shell)           |
          +----------------+-------------------+
                           |
                    typed Client API
                           |
                 Protocol + Schema
                           |
              HTTP API / event transport
                           |
                  SERVER / HOST RUNTIME
                 composition + lifecycle
                           |
                application service graph
                           |
                          CORE
       +-------------------+--------------------+
       |                   |                    |
  Intelligence         Execution            State & runtime
  and sessions         and tools            infrastructure
       |                   |                    |
   AI providers      MCP / plugins         DB / Bus / Jobs
   model loop        shell / PTY           blobs / recovery
   agents            subagents             workspace / FS
   context            permissions           automation
```

Схема намеренно показывает логические группы. Это не утверждение, что
каждая группа --- отдельный пакет или процесс.

## 3. Главные архитектурные блоки

### 3.1 Core --- прикладные способности

`packages/core` --- наиболее насыщенная функциональностью часть. По
manifest и изученным модулям в ней сосредоточены:

-   Session, messages, context assembly, model request и execution loop;
-   Agent profiles, subagents и background jobs;
-   Tool runtime, permissions, plugins, MCP;
-   Project, Worktree, workspace, filesystem, shell и PTY;
-   Database, event bus, persistence, blob store;
-   Session restart/recovery, inbox/outbox;
-   Automation, search, credentials, configuration и machine services.

Core использует `@opencode/ai` для AI/provider abstractions и зависит от
schema, plugin, util, Code Mode и ряда runtime libraries.

**Core не является отдельным автономным агентом или серверным
процессом.** Это прикладной слой, который запускается внутри хоста.

### 3.2 Server --- composition root и runtime host

`packages/server` зависит от Core и формирует приложение:

-   объявляет набор application service nodes;
-   собирает их в сервисный граф;
-   применяет runtime-specific replacements;
-   связывает typed API с конкретными Core services;
-   устанавливает authentication, authorization, location/session
    context и error middleware;
-   запускает и останавливает долгоживущие сервисы;
-   организует readiness и restart recovery.

`packages/server/src/routes.ts` --- ключевая точка композиции. В граф
включены, среди прочего, Database, KV, Bus, Job, Project, Worktree,
Session, Instance, MCP, SessionRestart, Automation, BlobStore,
Workspace, Environment, Machine и FileWatch services.

Порядок composition nodes учитывает зависимости при shutdown. Например,
PTY и daemon shell должны пережить остановку Session/Job, чтобы те могли
корректно завершить свои процессы.

### 3.3 Protocol, Schema и Client --- внешний контракт

-   `@opencode/schema` --- общие runtime schemas и типы.
-   `@opencode/protocol` --- API groups, event contracts и OpenAPI
    generation.
-   `@opencode/client` --- typed client implementations (Promise,
    Effect, Solid).

Server handlers не должны заново реализовывать бизнес-логику: они
преобразуют transport request в вызовы Core services и переводят ошибки
в protocol responses.

Это не просто типизация HTTP. Это явная граница между внешними
потребителями и прикладным runtime.

### 3.4 AI и интеллектуальный цикл

-   `@opencode/ai` содержит provider/model abstractions и
    provider-specific интеграции.
-   Основная логика подготовки контекста, вызова модели, обработки tool
    calls, subagents и фоновой работы расположена в Core.
-   `@opencode/codemode` предоставляет отдельный механизм confined code
    execution поверх schema-described tools.

Следовательно, интеллектуальный цикл не находится целиком в
`@opencode/ai`: AI package --- слой доступа к моделям, а управление
ходом работы и инструментами --- Core.

### 3.5 Интеграции и расширения

-   `@opencode/plugin` задаёт plugin contracts/runtime.
-   `@opencode/plugin-browser` --- browser integration.
-   MCP подключает внешние серверы и их capabilities.
-   Tool runtime нормализует способы вызова инструментов.
-   Shell, PTY, filesystem, workspace и environment services связывают
    интеллектуальный цикл с рабочей средой.

Интеграции являются частью прикладного runtime, а не отдельной системой
полномочий. Разрешение на действие остаётся отдельной permission/policy
responsibility.

## 4. Клиентские и hosting surfaces

  -----------------------------------------------------------------------
  Surface                             Роль
  ----------------------------------- -----------------------------------
  CLI                                 Командная точка входа; разрешает
                                      endpoint, запускает
                                      managed/standalone server или
                                      подключается к remote server

  TUI                                 Терминальный интерфейс

  Browser GUI (`app`)                 Веб-интерфейс, подключающийся к
                                      серверу через typed client

  Desktop                             Electron shell вокруг общей GUI и
                                      локального service lifecycle

  SDK                                 Программное создание и встраивание
                                      OpenCode runtime

  Server HTTP                         Обычный серверный процесс с
                                      listener, auth и управлением
                                      lifecycle

  Server Fetch                        Embedded web-standard
                                      `fetch(Request) -> Response`, без
                                      владения listener/process signals
  -----------------------------------------------------------------------

### Важная деталь: CLI не равен Server

Обычный интерактивный CLI разрешает один из вариантов: 1. заданный
пользователем remote endpoint; 2. private standalone server; 3. уже
работающий или вновь запущенный managed background server.

Затем CLI запускает TUI с endpoint и auth information. Таким образом,
локальный CLI обычно выступает клиентом серверного runtime, а не
запускает собственный отдельный экземпляр всей бизнес-логики в
UI-процессе.

При этом TUI имеет прямые зависимости и на некоторые Core/UI packages.
Поэтому не следует упрощать весь внутренний граф до строгого правила
«TUI знает только HTTP».

### Два способа host-ить один runtime

**Node HTTP process** - Server владеет listener; - управляет
readiness/shutdown; - создаёт application scope; - собирает service
graph; - запускает automation/search/recovery.

**Embedded fetch** - Server строит тот же route/service graph; -
возвращает web-standard fetch handler; - не открывает порт и не
устанавливает process signal handlers; - embedder владеет scope,
lifecycle и внешним access control.

SDK использует shared embedded-host path. Workerd/runtime-specific
implementations могут подменять конкретные service nodes через
composition replacements.

Это один из наиболее интересных архитектурных механизмов OpenCode:
**отделение прикладного runtime от способа его размещения**.

## 5. Основные направления зависимостей

Упрощённый граф, подтверждённый workspace manifests и inspected imports:

``` text
schema
  ^
  |
protocol
  ^
  |
client <---------------- app / TUI / SDK consumers
  ^
  |
server --------------------> core
                              | \
                              |  +----> ai
                              |  +----> plugin
                              |  +----> codemode
                              |  +----> schema / util
                              |
                              +----> persistence, execution,
                                     tools, sessions, recovery
```

Дополнительные наблюдения:

-   `server` прямо зависит от `core`, `protocol`, `schema`,
    `simulation`, `util`.
-   `core` зависит от `ai`, `codemode`, `plugin`, `plugin-browser`,
    `schema`, `util`.
-   `protocol` зависит от `schema`, а не от Core.
-   `client` зависит от `protocol` и `schema`.
-   `cli` зависит от `server`, `client`, `tui`, `plugin`, `schema`,
    `util`.
-   `sdk` зависит от `server`, `core`, `client`, `plugin`, `schema`,
    `util`.

Это прагматичная структура, а не textbook onion architecture. В
частности, CLI зависит от Server, чтобы запускать локальный runtime; SDK
напрямую связывает server/core/client для embedding.

## 6. Жизненный цикл обычного интерактивного запроса

``` text
Owner submits prompt
        |
        v
TUI / Browser GUI
        |
        v
Typed client request
        |
        v
Server middleware
  authentication / authorization
  location / session context
  schema / error handling
        |
        v
Server handler
        |
        v
Core Session / execution services
        |
        +--> context and instruction assembly
        +--> model/provider request
        +--> tool / MCP / plugin execution
        +--> subagents / background jobs
        +--> durable state and events
        |
        v
API response + event stream
        |
        v
Client updates UI
```

Это не означает, что каждый пользовательский ввод обязан сразу запускать
полный модельный цикл. API включает разные операции: создание/чтение
сессии, сообщения, очередь входящих сообщений, отмену, управление
состоянием и другие действия.

## 7. Что в этой карте важно для дальнейшего анализа ADR

Пока это наблюдения, не рекомендации к принятию.

1.  **Core можно рассматривать отдельно от оболочек.** Встраивание
    runtime не обязательно означает встраивание GUI или CLI.
2.  **Server --- не просто REST API.** Это composition root, lifecycle
    host и точка сборки прикладных сервисов.
3.  **Protocol boundary --- самостоятельная ценность.** Клиенты не
    должны напрямую мутировать внутреннее состояние Core.
4.  **Embedding --- реальная поддерживаемая форма размещения.** Это не
    обязательно означает запуск отдельного процесса OpenCode.
5.  **Core велик и связан.** Извлечение отдельных возможностей может
    быть сложнее, чем следует из названий пакетов.
6.  **OpenCode имеет свою модель работы.** Session, execution turn,
    background job и permission policy сформированы под его продуктовую
    задачу.
7.  **Внешний runtime не равен интеллектуальному Оркестратору ADR.**
    Серверная композиция и инженерное принятие решений --- разные виды
    ответственности.

## 8. Что не следует заключать из этой карты

-   Нельзя заключать, что OpenCode можно безопасно включить в ADR как
    библиотеку без адаптации.
-   Нельзя считать весь Core независимым от server-hosted lifecycle.
-   Нельзя считать, что отдельный пакет автоматически имеет стабильный
    внешний контракт.
-   Нельзя считать, что HTTP API покрывает все внутренние возможности
    Core.
-   Нельзя отождествлять Session OpenCode с Task ADR.
-   Нельзя отождествлять Server OpenCode с Orchestrator ADR.
-   Нельзя считать наличие permission policy эквивалентом authority
    model ADR.
-   Нельзя считать наличие tool-result handling эквивалентом независимой
    Quality Control ADR.

Эти вопросы относятся к следующему этапу --- матрице интеграции и оценке
зрелости/связанности конкретных подсистем.

## 9. Источники

Все ссылки зафиксированы на исследованной ревизии:

-   [Workspace root
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/package.json)
-   [Core
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/core/package.json)
-   [AI
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/ai/package.json)
-   [Server
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/server/package.json)
-   [CLI
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/cli/package.json)
-   [SDK
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/sdk/package.json)
-   [Protocol
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/protocol/package.json)
-   [Client
    manifest](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/client/package.json)
-   [Service composition and API
    assembly](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/server/src/routes.ts)
-   [Server process
    lifecycle](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/server/src/process.ts)
-   [Embedded fetch
    host](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/server/src/fetch.ts)
-   [CLI entry
    point](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/cli/src/index.ts)
-   [CLI server connection
    resolver](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/cli/src/services/server-connection.ts)
-   [SDK embedded
    creation](https://github.com/anomalyco/opencode/blob/736eee925684b26e042bfbd55df105dc49ea63d6/packages/sdk/src/opencode.ts)

------------------------------------------------------------------------

**Status:** Пункт 1 --- общая архитектурная карта подготовлена. Матрица
интеграции ещё не начата. ADR не изменялась.
