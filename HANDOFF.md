# HANDOFF — ADR-CONTRACT-003 (Task Management Interface Contract)

**Для:** модель Qwen, продолжающая инженерную работу над ADR.
**От:** текущий агент (сессия по уточнению ADR-CONTRACT-003).
**Дата:** 2026-12-07.
**Статус задачи на момент передачи:** черновик контракта готов, закоммичен, статус `Owner Review`, ждёт проверки Owner.

> Этот пакет самодостаточен. Не полагайся на любой внешний или «прежний» контекст — читай факты ниже и проверяй их в репозитории сам.
> Если что-то в этом файле противоречит фактическому состоянию репозитория — **факты репозитория выше этого текста**. Уточни у Owner, не додумывай.

---

## 1. Mission

Текущая инженерная задача — **уточнение и доведение до согласованного вида интерфейсного контракта `ADR-CONTRACT-003`** (Task Management Interface Contract).

**Конкретный ожидаемый результат текущей итерации:** контракт `ADR-CONTRACT-003` является внутренне согласованным черновиком со статусом `Owner Review`, все найденных на этой итерации неточности исправлены и закоммичены. Дальнейшее движение контракта (`Review` → `Approved`) и начало реализации **не относятся к инженерным обязанностям агента** — это решения Owner.

Если Owner даст новую задачу, она будет лежать вне текущей итерации; не расширяй scope сам.

---

## 2. Current state (что сделано, проверено, осталось)

### Сделано и закоммичено (ветка `review`, `origin/review` = `4b03ea7`)
Контракт `docs/contracts/ADR-contract-003.md` (v0.1, Interface Contract Version 0.1, **Статус: `Owner Review`**) проходит серию уточнений на основе замечаний Owner:

- `9e7498f` — applied Owner refinements (status → `Owner Review`, §5.1/§7.5 tightening).
- `a6c59fd` — fix §10 category count (4→3) и §7.5 idempotency example.
- `515d891` — reclassify Domain rule violation: вынесен из «error categories» в «causes of normal results» (§6.2).
- `313f3d7` — enumerate all operation inputs in §13 (`id`/`description`/`proposedNextStatus`) и уточнить передачу копий; уточнить §7.5.
- `4b03ea7` — limit §13 borrow/retain к `caller-owned data` (убрано «anything across a call» и «no resource outlives the call»).

**Последний коммит: `4b03ea7`** — `ADR-CONTRACT-003: limit §13 borrow/retain to caller-owned data`. Ветка `review` в опережении 6 коммитов относительно `main` (`0b8a8d7`).

### Проверено этим агентом (факты, а не утверждения)
- Полный текст `ADR-CONTRACT-003.md` на HEAD прочитан.
- `git status`: только `?? docs/opencode/` (неотслешиваемая директория исследований OpenCode, не относится к задаче).
- `origin/review` локально совпадает с `review` (`4b03ea7`) — пуш выполнен.
- Статус-заголовок на HEAD = `Owner Review` (проверено в `git show 4b03ea7:...`).

### Осталось / не завершено агентом
- **Агент не должен** продвигать статус в `Review`/`Approved` и не должен начинать реализацию — это прерогативa Owner + gating-условие §12.1.
- Ждёт **проверки и approval Owner**. Если вернутся новые замечания — продолжить уточнение теми же методами (минимальные правки, без расширения scope).

---

## 3. Authoritative sources (точные пути, статус, что прочитано)

**Приоритет (от высшего к низшему):** ADR-STD-001 > Level 1/2/3/4 > контракты (ADR-CONTRACT-001/002/003) > supporting docs. Контракт не может переопределять стандарт или архитектурные уровни.

| Документ | Путь | Статус | Прочитан | Роль для задачи |
|---|---|---|---|---|
| **ADR-STD-001** (Interface Contract Standard) | `docs/standards/interface-contract-standard.md` | **Approved** | частично (референсы) | Управляющий стандарт: §3 (spec-before-impl), §3.3, §3.4, §3.5 (determinism), §3.6, §5 (verification), §6 (lifecycle), §7, §9 (tiers), §10.1 (authority). |
| **ADR-CONTRACT-003** (рабочий) | `docs/contracts/ADR-contract-003.md` | `Owner Review` | **полностью (HEAD)** | Сама задача. |
| **ADR-CONTRACT-001** (Task Repository) | `docs/contracts/task-repository-contract.md` | **Approved** | частично (референсы) | Нижний уровень: §3.4 (limits 4096 B / 1 MiB), §5, §6, §8, §10.1 (`adr_repo_api`). |
| **Level 3** | `docs/architecture/adr-level-3-implementation-architecture.md` | `Draft for Owner Review` | частично | §6.2.4 (элемент «Task Management»), §8.3 (boundary), §11 (deferred). |
| **Level 2** | `docs/architecture/adr-level-2-functional-decomposition-manifest.md` | **Approved** | нет | Ответственности Orchestrator / Quality Control; не трогать. |
| **Level 1** | `docs/architecture/ADR-functional-decomposition-level-1-2026-12-05.md` | **не Approved** (в тексте самого документа) | нет | Functional architecture; не трогать. |
| **Level 4** | `docs/architecture/adr-level-4-detailed-design.md` | `Draft for Owner Review` | частично | §6 (sufficiency gated on Level 3); сюда отложено внутреннее дизайн-проектирование Task Management. |
| Implementation inventory | `docs/implementation/implementation-inventory.md` | — | нет | Инвентаризация компонентов/CMake; референс для §2.4. |
| Component boundaries | `docs/architecture/component-boundaries.md` | — | нет | Референс для §2.4 / `adr_repo_api`. |
| ADR-CONTRACT-002 (Stored Object Storage) | `docs/contracts/ADR-contract-002.md` | `Draft for Owner Review` | нет | Соседний контракт; не менять. |
| Open arch questions | `docs/open-arch-questions/ADR-provenance.md`, `docs/open-arch-questions/ADR-open-questions.txt` | — | нет | Открытые арх. вопросы; не менять. |
| OpenCode research | `docs/opencode/*` | неотслеживается (git) | нет | Исследования; отдельная ветка работы, не часть задачи. |

> **Необходимо прочитать перед продолжением (если не читал):** полный `ADR-STD-001` (§3, §5, §6, §9, §10.1) и текущий `ADR-CONTRACT-001`. Без этого не принимай решения по согласованности. **Переход к Level 4 (обязательно, не по handoff):** если задачи переходит на Level 4 — прочитай из репозитория сам, целиком: `docs/architecture/adr-level-4-detailed-design.md`, `docs/implementation/implementation-inventory.md`, `docs/architecture/component-boundaries.md` (и затронутые Level 3/4); не опирайся на сводку в этом файле. На текущей итерации они не нужны, но на Level 4 их полное чтение — precondition.

---

## 4. Decisions (принятые Owner решения — отделены от гипотез)

### Принятые и закоммиченные решения по ADR-CONTRACT-003
1. **Статус продвиган с `Draft for Owner Review` на `Owner Review`** (коммит `9e7498f`). ⚠️ Историческая оговорка: первоначальный коммит `af872e2` ("contract 003 draft") был запушен, **но не содержал** этих уточнений (статус в нём всё ещё был `Draft for Owner Review`); уточнения вышли отдельным коммитом `9e7498f`. **Урок: не доверяй сообщению коммита или handoff — проверяй фактический контент файла на HEAD.**
2. **§6: три раздельных измерения** — `operation results` (§6.1), `causes of normal results` (§6.2), `error categories` (§6.3). Нарушение правил Domain — **не ошибка**, а **причина нормального результата** `NotPermitted` (вынесено из §6.3 в §6.2). Ошибки (исключения) — только 3 категории: invalid input, infrastructure/operational (`StorageError`), unexpected programming errors.
3. **§10** — «the three categories (§6)».
4. **§7.5** — `Transition` идемпотентен по *эффекту на состояние*; повторные same-state вызовы возвращают `Applied` (no-op), а не `NotPermitted`.
5. **§13 inputs** — `Create`/`Get`/`Transition` принимают входы по значению: `id` (все), `description` (`Create`), `proposedNextStatus` (`Transition`); **ни одна операция не принимает `Task` от вызывающего**; возвращают копии `Task` по значению.
6. **§13 borrow/retain** — Task Management **не удерживает** переданные вызывающим входные данные между вызовами, **но вправе удерживать собственное состояние и долгоживущие внутренние ресурсы**. «No caller-owned resource is retained or transferred.»

### Принятые архитектурные ограничения (обязательные)
- **Tier 2 — рабочая (provisional) классификация**, требующая подтверждения Owner (§0). Не выдавать за утверждённую.
- **§12.1 gating (жёсткое условие):** контракт **не может** быть продвиган в `Review`/`Approved`, и реализация **не может** начинаться, пока на Level 4 не установлен конкретная компонентная граница Task Management (namespace/type/dependencies) и не записана в component inventory (ADR-STD-001 §2).
- **Запрещено:** расширять scope; добавлять архитектурные элементы/ответственности; давать Task Management право инженерных решений или raw `save`/`persist` без Domain-проверки; менять Level 1/2/3/4, ADR-STD-001, ADR-CONTRACT-001/002 без разрешения.
- **Разделение ролей (архитектурное, §2.2) ≠ обязательное разделение на софт-компоненты.** Вопрос софт-компонентной границы — решение Level 4.

### Гипотезы / не принятые предложения (НЕ решать самостоятельно)
- Конкретный namespace/type/топология внутренней структуры Task Management — **гипотеза Level 4**, не зафиксирована.
- Инъекционные/управляемые часы для §7.3 — **отложенный дизайн-вопрос Level 4**, не решён.

---

## 5. Open issues (нерешённые; с местом и ожидаемым решением, если согласовано)

1. **Tier 2 working classification — нуждается в подтверждении Owner** (§0). *Не дефект; решение Owner (ADR-STD-001 §10.1).* Ожидаемое: Owner подтверждает Tier 2 или даёт направление.
2. **§12.1 gating — компонентная граница на Level 4** ещё не установлена. *Не дефект; это precondition для продвижения контракта и начала реализации.* Ожидаемое: до `Review`/`Approved` и реализации — сначала Level 4 (отложено, см. §12).
3. **§7.3 — механизм инъекции часов Domain** — открытый дизайн-вопрос, отложен на Level 4. *Не дефект.* Ожидаемое: решается на Level 4 без ослабления требования детерминизма.
4. **Историческая аномалия в истории коммитов (разрешена, но как предостережение):** `af872e2` был запушен без реальных уточнений Owner; расхождение выявлено и закрыт коммитом `9e7498f`. **Риск для продолжения:** не принимать handoff/commit-message за факт — всегда сверять фактический контент на HEAD.

_Дефектов, требующих исправления в текущей итерации, агент не обнаружил; контракт внутренне согласован._

---

## 6. Next action (единственный следующий шаг, с которого начать)

**Не начинай изменения сразу.** Первым делом:

1. **Сверь фактическое состояние с этим пакетом** (read-only):
   - `git log --oneline -6 review`; подтверди HEAD = `4b03ea7`, `origin/review` совпадает.
   - Прочитай `docs/contracts/ADR-contract-003.md` на HEAD целиком.
   - Провери статус-заголовок = `Owner Review`; `git status -s` (только `?? docs/opencode/`).
2. **Подтверди у Owner содержательное принятие (content acceptance)** текущей редакции контракта для следующего архитектурного шага — или пришли новые замечания. Это решение раздельно с формальным утверждением контракта по ADR-STD-001 (`Review`/`Approved`): content acceptance НЕ автоматически означает formal approval.
3. **Действуй только по директиве Owner:**
   - Если возвращены замечания → продолжи минимальными правками теми же методами.
   - Если принято → **ничего не коммить/пушь и не продвигай статус**; жди.
   - Если дана новая инженерная задача → см. ниже «возможное продолжение».

**Возможное продолжение (только по директиве Owner):** следующим закрытым дизайн-продуктом является **Level 4 — детальный дизайн внутренней структуры Task Management** (`docs/architecture/adr-level-4-detailed-design.md`, отложено по Level 3 §11 / §12).

Последовательность (не круговая зависимость):
1. Owner принимает содержательную редакцию контракта (**content acceptance** — принятие для следующего архитектурного шага; это НЕ формальное утверждение).
2. Начинается Level 4-проработка компонентной границы Task Management (namespace/type/dependencies).
3. Граница фиксируется в архитектурных документах (Level 3/4) и `implementation-inventory.md` / `component-boundaries.md`.
4. Выполняется gating §12.1 (граница установлена и записана в component inventory).
5. Контракт может переходить к формальному `Review` и последующему `Approved` (по ADR-STD-001).
6. Только затем — реализация (Level 5). Не путай с реализацией (Level 5).

---

## 7. Acceptance criteria (проверяемые условия принятия Owner)

- [ ] `ADR-CONTRACT-003` на HEAD внутренне согласован: §6 (3 измерения, 3 категории ошибок), §10 («three categories»), §7.5 (same-state → `Applied`), §13 (входы + borrow/retain) соответствуют закоммиченному тексту.
- [ ] Статус-заголовок = `Owner Review`; финальный маркер = `Owner Review`.
- [ ] Все 5 комитов итерации присутствуют в порядке: `9e7498f`, `a6c59fd`, `515d891`, `313f3d7`, `4b03ea7`; `origin/review` = `review` = `4b03ea7`.
- [ ] Нет незакоммиченных изменений отслеживаемых файлов (только `?? docs/opencode/`).
- [ ] Контракт не продвиган в `Review`/`Approved`; реализация не начата (в соответствии с §12.1).
- [ ] Нет изменений Level 1/2/3/4, ADR-STD-001, ADR-CONTRACT-001/002 без разрешения Owner.

---

## 8. Operational constraints (разрешено / запрещено / по разрешению)

**Разрешено без разрешения:**
- Read-only осмотр репозитория и документов (`git`, чтение файлов, `git show` для проверки исторических утверждений).

**Требует разрешения Owner (по умолчанию не выполнять):**
- **Любые commit и push.** (Текущая сессия: коммиты делались только по прямой директиве Owner.)
- **Любое изменение статуса** контракта в `Review`/`Approved`.
- **Расширение scope**, новые элементы/ответственности, new raw `save`/`persist`, права инженерных решений.
- Изменения Level 1/2/3/4, ADR-STD-001, ADR-CONTRACT-001/002, `implementation-inventory.md`, `component-boundaries.md`, open-arch-questions.
- **Начало реализации** (Level 5) против ADR-CONTRACT-003.

**Особенности окружения:**
- Репозиторий: `/Volumes/Work/ADR`, ветка `review`, remote `https://github.com/cu6apum/ADR.git`.
- **Git-идентичность автосопределяется** как `billy <billy@billys-Mac-Studio.local>`. Если Owner нужен конкретный `user.name`/`user.email` — уточни, не выставляй сам.
- `docs/opencode/` — неотслеживаемая директория исследований OpenCode; **не добавляй её в коммиты и не трогай**.
- Файл этого пакета `HANDOFF.md` — **некоммитим**; не добавляй его в git.

---

## Handoff self-check

**Qwen может проверить самостоятельно (read-only), не задавая вопросов:**
- [ ] Прочитать `docs/contracts/ADR-contract-003.md` на HEAD и сравнить со §6/§10/§7.5/§13 в этом файле.
- [ ] `git log -6 review`, `git rev-parse review origin/review`, `git status -s`.
- [ ] Статус-заголовок через `git show HEAD:docs/contracts/ADR-contract-003.md | sed -n '1,10p'`.
- [ ] Проверить, что `af872e2` имел статус `Draft for Owner Review` (подтверждает историческую оговорку в §4/§5).
- [ ] Убедиться, что ни один файл не изменён и ничего не закоммичено/пушится.

**Qwen обязан уточнить у Owner, не додумывать:**
- [ ] принятие текущей итерации как **content acceptance** для следующего архитектурного шага (или новые замечания действительны) — и отдельно: запуск **формального утверждения** контракта по ADR-STD-001 (`Review`/`Approved`)? Не смешивай эти два решения;
- [ ] нужно ли продолжать к Level 4-дизайну внутренней структуры Task Management (и выполнен ли gating §12.1);
- [ ] нужен ли конкретный git-автор (`user.name`/`user.email`);
- [ ] как обращаться с `HANDOFF.md` (оставить неотслеживаемым или иначе);
- [ ] класстификация Tier 2 (§0) — подтвердить или изменить.
