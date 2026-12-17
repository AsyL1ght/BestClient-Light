# Atom Input — новый режим `Inputs` для BestClient-Light (DDNet)

Проект-документация для разработки нового режима **Atom** в разделе `Tools → Inputs`
клиента [BestClient-Light](https://github.com/BestProjectTeam/BestClient-Light) (мод DDNet).

**Цель:** сделать режим предсказания ввода (input prediction / fast input), который
адаптивно подстраивает величину опережения под состояние персонажа, скорость, хуки,
заморозку, тикрейт и доступность буфера предсказания — и за счёт этого работает
стабильнее и «умнее» существующих режимов: Fast, Best, Saiko, Delta, F, Cloud, Light,
Azure и Ancient.

> Режим остаётся клиентским визуально-предсказательным инструментом: он не меняет
> то, что отправляется на сервер, а только сдвигает выборку уже предсказанной позиции.
> Перед использованием проверяйте правила конкретных серверов.

## Привязка к исходникам

- Репозиторий-ориентир: `https://github.com/BestProjectTeam/BestClient-Light`
- Ветка: `main`
- Зафиксированный коммит анализа: `70441ae9c6255744f2359c2a9d11c9f331739d30` (2026-12-08)
- Лицензия проекта: MIT

Номера строк в документах указаны для этого коммита и могут немного смещаться
после обновлений upstream.

## Документы

| Файл | Что внутри |
|---|---|
| [docs/01-analysis-existing-inputs.md](docs/01-analysis-existing-inputs.md) | Разбор всех 9 существующих режимов Inputs, их формул, путей интеграции и слабых мест |
| [docs/02-atom-input-spec.md](docs/02-atom-input-spec.md) | Функциональная спецификация Atom: сигналы, состояния, алгоритм, безопасность, критерии приёмки |
| [docs/03-implementation-plan.md](docs/03-implementation-plan.md) | Пошаговый план внедрения по файлам с каркасом кода `atom_input.h/.cpp` и точками интеграции |
| [docs/04-config-and-ui.md](docs/04-config-and-ui.md) | Конфиг-переменные, слайдеры, меню, каталог поиска настроек, локализация |
| [docs/05-testing-and-validation.md](docs/05-testing-and-validation.md) | Матрица тестов, метрики, ручной чек-лист, диагностика, критерии выхода |
| [docs/06-roadmap-checklist.md](docs/06-roadmap-checklist.md) | Дорожная карта и чек-лист задач по фазам |
| [docs/07-build-environment.md](docs/07-build-environment.md) | Что установлено для сборки, где лежит клон клиента, как собирать и запускать |

## Рабочее окружение

- Исходники клиента: `C:\Users\AsyL1ght\Documents\BestClient-Light` (ветка `feature/atom-input`, сабмодуль `ddnet-libs` инициализирован).
- Собранный клиент: `C:\Users\AsyL1ght\Documents\BestClient-Light\build-debug\DDNet.exe` (Debug, MSVC, Ninja, Vulkan ON).
- Скрипт сборки: `scripts/build-client.ps1`.

## Кратко об архитектуре

В BestClient-Light режимы Inputs делятся на два поколения:

1. **Legacy-путь (`BclInputs`)** — Fast, Best, Saiko, Delta, F. Смещение считается
   в `inputs.cpp` / `controls.cpp`, позиция досчитывается в `GetFastInputPos`,
   `GetSmoothPos`, `GetFreezePos` и в цикле рендера `gameclient.cpp`.
2. **Snapshot-компоненты** — Cloud, Light, Azure, Ancient. Каждый режим — отдельный
   `CComponent` (`*_input.h/.cpp`), который хранит собственный снимок ввода
   `m_aInput[NUM_DUMMIES]` и подключается к `CGameClient` через диспетчеры:
   `Is<Mode>InputMode()`, `IsSnapshotInputMode()`, `GetInputPrediction()`,
   `SnapshotInputData()`, `SnapshotApplyOffset()`, `SnapshotTryGetPredPos()`,
   `CheckNewInput()`, `GetFastInputPos()`, `GetFreezePos()`.

**Atom делается как snapshot-компонент** (`CAtomInput`) по образцу Ancient + Light:
от Ancient берётся адаптивная стабилизация и безопасная выборка позиции, от Light —
логика хуков и аккуратная работа с целью мыши при hook/fire, от Best — режимы
интерполяции.

## Статус

- [x] Анализ существующих режимов и точек интеграции
- [x] Спецификация Atom
- [x] План реализации и UI/конфиг
- [x] План тестирования и чек-лист
- [x] Окружение сборки установлено, базовый клиент собран (Debug + Vulkan)
- [x] Реализация в форке BestClient-Light (см. `docs/06-roadmap-checklist.md`)
  - Реализованы ядро, интеграция, UI и локализация; Debug-сборка проходит.
  - Осталось: in-game тесты/регресс и `.clang-tidy` — детали в
    `docs/08-implementation-progress.md`
