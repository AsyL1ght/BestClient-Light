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
| [docs/08-implementation-progress.md](docs/08-implementation-progress.md) | Что уже реализовано в Atom (факт по коду) |
| [docs/09-atom-v2-improvements.md](docs/09-atom-v2-improvements.md) | Улучшения v2: кэш на тик, плавный Safety-fade, Debug v2 (0/1/2) |
| [docs/10-atom-stage1.md](docs/10-atom-stage1.md) | Этап 1: accel damping, анизотропный клэмп, умные «другие», HUD, команды `atom_*` |
| [docs/11-atom-stage2.md](docs/11-atom-stage2.md) | Этап 2 (часть 1): Hermite-интерполяция по `m_aPredVel`, отдельные `Turn damp`/`Frozen damp`, пресеты, переводы |
| [docs/12-atom-stage3-error-feedback.md](docs/12-atom-stage3-error-feedback.md) | Этап 3: замкнутый контур по ошибке предсказания (`bcl_atom_input_feedback`), телеметрия и UI |
| [docs/13-atom-stage4-dummy-turnx-hook.md](docs/13-atom-stage4-dummy-turnx-hook.md) | Этап 4: dummy-смещение, горизонтальный `TURN`, плавный вход/выход hook-профиля |
| [docs/14-atom-stage5-smooth-states.md](docs/14-atom-stage5-smooth-states.md) | Этап 5: плавные переходы состояний (`bcl_atom_input_smooth`): конверт `TURN` + импульсы ускорения, плавный `RECOVER` |

## Рабочее окружение

- Исходники клиента: `C:\Users\AsyL1ght\Documents\BestClient-Light` (ветка `feature/atom-input`, сабмодуль `ddnet-libs` инициализирован).
- Debug-сборка: `C:\Users\AsyL1ght\Documents\BestClient-Light\build-debug\DDNet.exe` (MSVC, Ninja, Vulkan ON).
- Release-сборка: `C:\Users\AsyL1ght\Documents\BestClient-Light\build-release\DDNet.exe`.
- Установленная Release-копия: `D:\SteamLibrary\steamapps\common\best-client-light\DDNet.exe` (бэкапы `DDNet.exe.bak-*` рядом).
- Скрипт сборки: `scripts/build-client.ps1` (сам находит VS через `vswhere` и Vulkan SDK).
- `BestClient-Light\atom-input\` — синхронизированная с этим репозиторием копия документации (коммитится в ветку клиента).

## Текущее состояние (2026-12-24)

Ветка `feature/atom-input` в `BestClient-Light` (последние коммиты сверху):

| Коммит | Что сделано |
|---|---|
| `ff21b6c` | `BclPrediction::Slot()` применён в оставшихся `ancient/azure/cloud/light_input.cpp` и `tclient/trails.cpp` (там тоже были `m_aPredPos/m_aPredTick[.. % 200]`), лишние двойные скобки у `Slot((Tick - 1))` убраны |
| `98bc307` | `BclPrediction::RING_SIZE=200`/`Slot(Tick)` для `m_aPredPos/m_aPredVel/m_aPredTick/m_aPreInputs` (заменены все `% 200` в `gameclient.cpp`, `atom_input.cpp`, `fast_practice.cpp`); `SendInput` — `PrepareInputForSend` in-place, убраны копии через `aSendData` и их `mem_copy` |
| `a143d08` | Диагностика: поля `atom_status` (`m_Hud*`) обновляются на каждом локальном предсказанном тике независимо от `HUD overlay`/`debug`; `RecordPredictionError` копит `error_samples/avg/max` и `LastErrorUnits` независимо от `Error feedback`/`debug` (порог/feedback влияет только на `fb`) |
| `e3282d8` | Ядро/UI: `CClient::GetInput` — O(1) lookup по `m_aInputLookup` (точный тик) с прежним линейным fallback; lookup обновляется в `SendInput`/сбрасывается в `OnEnterGame`; `INPUT_RING_SIZE=200` вместо магических чисел (включая `NETMSG_INPUTTIMING`); `ConfigStamp(GameClient)` учитывает `m_ClPredictDummy` и `m_ReceivedPreInput`; `DebugOutput` копит статистику и при `debug 0` (логи/event только при `debug > 0`); подписи чекбоксов Light/Atom `Hook amount` → `Hook logic` (слайдер `Hook amount` остался), поиск и переводы ru/zh |
| `a8401db` | Фиксы: Safety-fade (`m_SafeFade` теперь вес якоря: 0 в покое/растёт `+0.5` на смене, спад `-0.25`/тик; `Anchored = mix(Pos, RegularPos, Fade)`, лимиты `Base → Relaxed` по Fade); `RecordPredictionError` сравнивает `m_aPredPos[Tick % 200]` с подтверждённой позицией (раньше `Cur` дважды → `err=0`); `m_FeedbackDecayTick` в шкале `PredGameTick`; `ResetStats` чистит debug-кэш; удалён мёртвый код (`SelfAmountMs`, `ApplyToRenderedPos`, `m_State`, `m_LastHookTick`, `m_aLastTargetMs`); `CGameClient::HasFastInput()` через `IGameClient` вместо списка режимов в `client.cpp`; один `GetFastInputPos` в `UpdateRenderedCharacters` |
| `c4fbf20` | Этап 5: `bcl_atom_input_smooth` (0..100%, 0 = выкл): конверт `m_TurnBlend` с плавным спадом (`0.50 - 0.34*Smooth`/тик) и импульсами от флипа/резкого ускорения, цель `TURN` с масштабом blend, плавный `RECOVER`, `tb=` в debug, слайдер `State smoothing` |
| `142d099` | Этап 4: `bcl_atom_input_dummy_amount` (профиль dummy), `bcl_atom_input_turn_damp_x` (горизонтальный `TURN`), плавный `m_HookBlend` (вход +0.35/тик, выход -0.18/тик), `hb=` в debug, слайдеры `Dummy offset`/`Turn damping X`, переводы |
| `4cff41b` | Этап 3: замкнутый контур по ошибке предсказания (`bcl_atom_input_feedback`, `RecordPredictionError`, `m_FeedbackFade`), HUD/debug/CSV-телеметрия, слайдер `Error feedback` |
| `9ef1d85` | Пресеты Atom `Cautious / Balanced / Aggressive` (ряд кнопок в меню), переводы |
| `b226733` | Этап 2 (часть 1): `m_aPredVel[200]` + Hermite (interp 4), `TurnDamp`/`FrozenDamp`, UI 4 кнопки, переводы ru/zh |
| `07f0997` | `fix(atom-input)`: `str_copy` вместо `str_format` без аргументов (иначе Release не собирался) |
| `e9debb4` | Этап 1: accel damping, анизотропный клэмп, умные «другие», preinput-опция, HUD, команды `atom_*`, UI/поиск |
| `23d8ce5` | v2: кэш расчёта на предсказанный тик, плавный Safety-fade, Debug 0/1/2 |
| `4af7aaf` | фикс вёрстки блока Inputs (резерв строк под Safety/Debug) |
| `8bfd464` | Базовая реализация Atom + интеграция + UI + документация в `atom-input/` |
| `8553aac` | `synchronization.lib` для линковки Rust std 1.100 + MSVC |

Актуальные настройки Atom в игре:
- `bcl_atom_input_amount` (0..100 мс, 0 = выкл), `bcl_atom_input_others`,
  `bcl_atom_input_others_amount`, `bcl_atom_input_hook`, `bcl_atom_input_hook_amount`,
  `bcl_atom_input_adapt` (0..100%), `bcl_atom_input_turn_damp` (0..100%, 45),
  `bcl_atom_input_frozen_damp` (0..100%, 50), `bcl_atom_input_accel` (0..100%, 60),
  `bcl_atom_input_interp` (1..4: Linear/Cubic/Smooth/Hermite), `bcl_atom_input_safe`,
  `bcl_atom_input_preinput`, `bcl_atom_input_hud`, `bcl_atom_input_debug` (0/1/2),
  `bcl_atom_input_feedback` (0..100%, по умолчанию 0 = выкл; замкнутый контур
  по ошибке предсказания — чем выше, тем сильнее кратковременно сжимается
  смещение при расхождении с подтверждённой позицией снимка),
  `bcl_atom_input_dummy_amount` (0..100 мс, 0 = как основная; отдельное
  базовое смещение dummy-тии), `bcl_atom_input_turn_damp_x` (0..100%, 0 =
  горизонтальные развороты не вводят состояние `TURN`; при >0 — своё гашение
  для горизонтального `TURN`), `bcl_atom_input_smooth` (0..100%, по умолчанию
  0 = выкл; плавный конверт `TURN` с импульсами от флипа/резкого ускорения и
  плавный возврат из `RECOVER` — см. `docs/14`).
- Команды: `atom_status`, `atom_reset_stats`, `atom_dump` (`atom_stats.csv` в save).
- Пресет-сюрприз: `%APPDATA%\DDNet\atom_surprise.cfg` и копия в папке клиента D:.

Что осталось (следующие шаги):
- Ручные игровые тесты/регресс по `docs/05`: B1–B8 (Hermite/damping/пресеты),
  C1–C7 (error feedback), D1–D6 (dummy offset, TURN X, плавный hook, вёрстка),
  E1–E6 (State smoothing), `fast_practice`, dummy, spectate, смена карты,
  `m_ReceivedPreInput=false`, регресс 9 режимов + Off.
- Модульные тесты, `.clang-tidy`; проверить вёрстку меню на разных масштабах UI.
- Оставшиеся этапы (не начаты): автотест-сравнение режимов на записанной демке
  (телеметрия ошибки уже собирается в debug/HUD/`atom_dump`).
- Пресеты `Cautious / Balanced / Aggressive` (`9ef1d85`) меняют 9 профильных
  значений (Amount, OthersAmount, Hook, HookAmount, Accel, Adapt, TurnDamp,
  FrozenDamp, Interp); `Error feedback`, `Dummy offset`, `Turn damping X`,
  `State smoothing` и тумблеры не трогают.

Следующая задача (решение пользователя 2026-12-24): не клонировать официальный
DDNet отдельно, а продолжать улучшать upstream-файлы официального клиента
внутри `BestClient-Light` (ветка `feature/atom-input`). Ранее созданный
`Documents\ddnet-official` удалён по просьбе пользователя. В `D:\...\DDraceNetwork`
только установленная игра без исходников — её не трогать. Первый этап уже
сделан (`e3282d8`, см. `docs/08`); следующие безопасные кандидаты — именованные
константы/helper для колец `200` в `gameclient.cpp`/`fast_practice.cpp`,
оптимизация `OnPredict` (кэш/хвост вместо `CopyWorld`), уменьшение копий в
`SendInput`. Ограничение: не добавлять читерские функции (аимбот, автохук,
автоматизация) — иначе бан по правилам серверов; клиентское предсказание —
серая зона, лицензии DDNet (zlib-подобная) сохранять.

Важно для продолжения:
- Игру не убивать/не закрывать; перед копированием Release проверять
  `Get-Process DDNet`. Если игра запущена — exe заблокирован, оставить сборку
  в `build-release\DDNet.exe` и сообщить пользователю.
- Текущее состояние `D:\SteamLibrary\steamapps\common\best-client-light`
  (обновлено 2026-12-24 06:09, игра была закрыта): `DDNet.exe` = `0666eaf` +
  фикс `521f27e` (`SendInput` fast-path: `Pack.Reset()`; длина 7945728,
  SHA256 `41B14FFFA1C4A09C2B969A08EE040E110F8AB97AE9DA3AA90F6487F772C0938B`,
  SHA256 источника и цели совпали). Бэкап перед заменой —
  `DDNet.exe.bak-20261224-060949` (в нём `0666eaf` без фикса — вылетал при
  заходе на сервер, 7945728, SHA256
  `155180F5BF71F5A2212273BA981D6F2268BAF6553873333E52269906F16DE0BB`);
  прежние бэкапы: `…bak-20261224-055305` (в нём `98bc307`), `…bak-20261224-035006`
  (в нём `a143d08`), `…bak-20261224-034322`
  (в нём `e3282d8`), `…bak-20261224-032111` (в нём `a8401db`), `…bak-20261224-030352`
  (в нём `c4fbf20`), `…bak-20261224-021156` (перед этапом 5),
  `…bak-20261224-015736` (перед этапом 4), `…bak-20261224-014204` (перед
  этапом 3), `…bak-20261224-013104` (перед этапом 2), `…bak-20261224-004138`
  (перед этапом 1).
  Файлы переводов в `data\bestclient-light\languages\` в D: обновлены в 03:21
  (бэкапы `*.bak-20261224-032111`, SHA256 совпали; в `russian.txt` и
  `simplified_chinese.txt` добавлена строка `Hook logic`).
- Настройки пользователя (не менять без спроса): 35 мс, 35 мс others, hook off,
  accel 60%, adaptation 100%, turn 45, frozen 50, Smooth, safety off,
  HUD/debug выкл; новые опции (`Feedback`, `Dummy offset`, `Turn damping X`,
  `State smoothing`) по умолчанию 0 и пользователем пока не заданы.
- Быстрая сборка (из любой папки; `-Config Debug` или `Release`):
  `powershell -NoProfile -ExecutionPolicy Bypass -File "C:\Users\AsyL1ght\Documents\atom-input\scripts\build-client.ps1" -Root "C:\Users\AsyL1ght\Documents\BestClient-Light" -Config Release -Target everything`.
  Проверка формата: `%APPDATA%\Python\Python315\Scripts\clang-format.exe --dry-run --Werror`
  по `atom_input.h/.cpp`, `menus_bestclient-light.cpp` (остальные правленые файлы
  не обязаны быть clang-format-clean в базе — не форматировать их целиком).
- Обновлять документацию в `atom-input/` и синхронизировать в
  `BestClient-Light\atom-input\` (коммиты в оба репозитория).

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
  - Реализованы ядро, интеграция, UI и локализация; Debug и Release собираются.
  - [x] Улучшения v2: кэш на тик, плавный Safety-fade, Debug 0/1/2 (`docs/09`)
  - [x] Этап 1: accel damping, анизотропный клэмп, умные «другие», HUD, `atom_*` (`docs/10`)
  - [x] Этап 2 (часть 1): Hermite по `m_aPredVel`, `TurnDamp`/`FrozenDamp`, переводы (`docs/11`)
  - [x] Этап 2: пресеты `Cautious / Balanced / Aggressive` (`docs/11`)
  - [x] Этап 3: замкнутый контур по ошибке предсказания (`docs/12`, коммит `4cff41b`)
  - [x] Этап 4: dummy-смещение, горизонтальный `TURN`, плавный hook-вход (`docs/13`, коммит `142d099`)
  - [x] Этап 5: плавные переходы состояний и TURN по ускорению (`docs/14`, коммит `c4fbf20`)
  - [x] Release этапа 1 скопирован в `D:\SteamLibrary\steamapps\common\best-client-light`
  - [x] Release этапа 2 (Hermite/damping/пресеты) скопирован в D: (`DDNet.exe.bak-20261224-013104`)
  - [x] Release этапа 3 (`4cff41b`) скопирован в D: (`DDNet.exe.bak-20261224-014204`, SHA256 совпали)
  - [x] Release этапа 4 (`142d099`) скопирован в D: (`DDNet.exe.bak-20261224-015736`, SHA256 совпали)
  - [x] Release этапа 5 (`c4fbf20`) скопирован в D: (`DDNet.exe.bak-20261224-021156`, SHA256 совпали)
  - [x] Фиксы `a8401db`: Safety-fade, источник ошибки/шкала feedback, чистка, `HasFastInput`/один `GetFastInputPos`; Debug+Release собраны, код в git (`6bae073` — доки); Release скопирован в D: 2026-12-24 03:03 при закрытой игре (`DDNet.exe.bak-20261224-030352`, SHA256 совпали)
  - [x] `e3282d8`: O(1) `GetInput` + lookup, `INPUT_RING_SIZE`, статистика Atom при `debug 0` (до `a143d08` считалась только при `debug > 0`), `ConfigStamp` (`ClPredictDummy`/`ReceivedPreInput`), подписи `Hook logic` (UI/поиск/ru/zh); Debug+Release собраны; Release скопирован в D: 2026-12-24 03:21 при закрытой игре (`DDNet.exe.bak-20261224-032111`, переводы `*.bak-20261224-032111`, SHA256 совпали)
  - [x] `a143d08`: статус/телеметрия Atom без `debug`/feedback; Debug+Release собраны; Release скопирован в D: 2026-12-24 03:43 при закрытой игре (`DDNet.exe.bak-20261224-034322`, SHA256 совпали; переводы не менялись)
  - [x] `98bc307`: `BclPrediction::RING_SIZE`/`Slot`, `SendInput` без temp-копии; Debug+Release собраны; Release скопирован в D: 2026-12-24 03:50 при закрытой игре (`DDNet.exe.bak-20261224-035006`, SHA256 совпали; переводы не менялись)
  - [x] `ff21b6c`: единообразные `BclPrediction::Slot()` в ancient/azure/cloud/light/trails; Debug+Release собраны; Release скопирован в D: в составе `0666eaf` (2026-12-24 05:53)
  - [x] `0666eaf`: оптимизации FPS/сети — кэш легаси-текста (`text.cpp`, 256 записей), scratch-векторы `render_layer.cpp`/`players.cpp`, `SO_RCVBUF/SO_SNDBUF` (`net.cpp`), persistent snapshot-буферы (`client.h/cpp`), `SendInput` одним `CPacker`, `timeBeginPeriod(1)`, команда `bcl_net_stats`; Debug+Release собраны, `clang-format`/`git diff --check` чистые; Release скопирован в D: 2026-12-24 05:53 (бэкап `DDNet.exe.bak-20261224-055305`, SHA256 совпали; `build-release\DDNet.exe` 7945728, SHA256 `155180F5…F16DE0BB`)
  - [x] `521f27e`: hotfix вылета при заходе на сервер — в `SendInput` fast-path добавлен `Pack.Reset()` (`CAbstractPacker` не вызывает `Reset()` в конструкторе, `Pack.Size()` давал мусор → assert `network.cpp` `chunk too large` / `Invalid network chunk size`); Debug+Release собраны; Release скопирован в D: 2026-12-24 06:09 при закрытой игре (бэкап `DDNet.exe.bak-20261224-060949` = битый `0666eaf`, SHA256 совпали; `build-release\DDNet.exe` 7945728, SHA256 `41B14FFF…C0938B`)
  - [ ] Ручные проверки `F1–F4`, `G1–G5`, `H1–H2`, `I1`, `J1–J3` (пользователь: считать работающими без ручного теста)
  - [ ] Следующее: остаток плана оптимизаций — B2 адаптивный `PredictionMargin` (опция default 0), A4 Vulkan `present=-1000001004`/staging, A5 `OnPredict`, A6 по профилю (`docs/08`, раздел «План оптимизаций FPS и сети»); отдельный клон официального DDNet не нужен (удалён)
  - Осталось: in-game тесты/регресс (B/C/D/E/F), модульные тесты, `.clang-tidy`, автотест
    на демке (`docs/06`, `docs/08`)

## Обновление 2026-12-24 07:00 (6a5399f, B2)

- `6a5399f` (B2, сеть/пинг): адаптивный `PredictionMargin` — опция `bcl_net_adaptive_margin` (default `0` = как раньше). Учитывает пинг (`IGameClient::LocalLatency()`), его джиттер (EMA) и темп ресендов (`CNetConnection::m_NumResends`); margin = max(9, ping/4) + jitter*0.75 + min(resendRate*2,30), clamp 9..300, пересчёт раз в 500 мс (рост сразу, спад −1 мс). `cl_prediction_margin` и ввод не меняются. UI: «Adaptive margin» в Tools→Inputs (ru «Адаптивный запас», zh «自适应边距»). `bcl_net_stats` печатает resend pkt/s, ping и prediction_margin.
- Установлено в D: 2026-12-24 07:00: `DDNet.exe` SHA256 `44B2787504D44344972DB839EF485C9830E47A0C7E73BCEE89CD93A75447A5C8` (7947264 B); `russian.txt`/`simplified_chinese.txt` синхронизированы.
- Правило: бэкапы `*.bak-*` в D: больше не создаются (история в git); перед копированием Release проверять `Get-Process DDNet` и сверять SHA256.

## Обновление 2026-12-24 (B3, a98d3e2)

- `a98d3e2` (B3, сеть/CPU): `CSnapshotStorage` больше не делает `malloc/free` холдера и двух буферов на каждый снапшот — холдеры и буферы (`m_SnapCapacity`/`m_AltSnapCapacity`) переиспользуются через free-list `m_pFree`; ёмкость растёт только при увеличении размера; всё освобождается в `FreePool()` (деструктор). `PurgeAll()`/`PurgeUntil()` возвращают холдеры в пул; семантика `Get()` сохранена (`ppAltData` = nullptr при `AltDataSize == 0`).
- Debug+Release собраны, `git clang-format --diff HEAD` и `git diff --check` чистые.
- Установка в D: отложена: во время установки был запущен `DDNet.exe` (PID 20104). После закрытия игры скопировать `build-release\DDNet.exe` в D: (без бэкапов) и сверить SHA256.

## Обновление 2026-12-24 (A6, 0b05df5)

- `0b05df5` (A6, per-frame аллокации): `CNamePlates::RenderNamePlatePreview` больше не создаёт локальный `CNamePlate` с `std::vector<std::unique_ptr<...>>` из ~13 частей каждый кадр — в `CNamePlatesData` добавлены постоянные `m_aPreviewNamePlates[2]`, обновляемые через `Update()` (кэш текста по `UpdateNeeded`), сбрасываются в `ResetNamePlates()`. Убраны per-frame `make_unique`/`new`/`delete` в меню внешнего вида.
- Debug+Release собраны, `git clang-format --diff HEAD` и `git diff --check` чистые.
- Установка в D: по-прежнему ждёт закрытия игры (`DDNet.exe` PID 20104 запущен); после закрытия скопировать `build-release\DDNet.exe` (включает B3 `a98d3e2` + A6 `0b05df5`) поверх D: без бэкапов и сверить SHA256.

## Установка 2026-12-24 (B3 `a98d3e2` + A6 `0b05df5`)

- Игра была закрыта; `build-release\DDNet.exe` скопирован в `D:\SteamLibrary\steamapps\common\best-client-light\DDNet.exe` без бэкапов.
- SHA256 `AA8132B3CA02EF693A1F21EC5BACA35519BE61F09EB3A592AD24BD8AFCFD5820`, размер 7946752 Б (источник и цель совпали); `*.bak-*` в D: нет.
- В D: установлены все пункты плана на текущий момент: A1, A2, A6 (часть), B1–B6.

## Состояние на 2026-12-24 (после установки B3+A6)

- В D: установлен `D:\SteamLibrary\steamapps\common\best-client-light\DDNet.exe`: SHA256 `AA8132B3CA02EF693A1F21EC5BACA35519BE61F09EB3A592AD24BD8AFCFD5820`, 7946752 Б (B3 `a98d3e2` + A6 `0b05df5`; включает также A1, A2, B1–B6/A6-часть). Бэкапы `*.bak-*` в D: удалены полностью и больше не создаются (история в git); перед копированием Release проверять `Get-Process DDNet` (игра должна быть закрыта), после — сверять SHA256.
- Репозитории чистые. `BestClient-Light`: `c39a251` (docs sync), код `0b05df5` (A6), `a98d3e2` (B3), `6a5399f` (B2), `2402f82`; `atom-input`: `a4f4c7f` (docs установки), `0d76f54`, `c8dabb3`, `efa4cb9`.
- A1–A6 (часть), B1–B6 реализованы; ручные проверки J1–J6 приняты без тестирования (по просьбе пользователя). Пользователь уточнил: adaptive margin и auto margin из Best — по сути одно и то же, но нужно оставить обе опции (auto margin не трогать, adaptive — `bcl_net_adaptive_margin`, default 0, уже реализована в `6a5399f`).
- Сборка: `powershell -NoProfile -ExecutionPolicy Bypass -File "C:\Users\AsyL1ght\Documents\atom-input\scripts\build-client.ps1" -Root "C:\Users\AsyL1ght\Documents\BestClient-Light" -Config Release|Debug -Target everything`. Форматирование: `git clang-format --diff HEAD -- <файлы>` (PATH: `%APPDATA%\Python\Python315\Scripts`), `git diff --check`.

### Следующие кандидаты по сети (идеи, НЕ реализованы, обсуждены 2026-12-24)

1. **B7. Windows `SIO_UDP_CONNRESET` off** (`src/base/net.cpp`, `net_udp_create`): `WSAIoctl(socket, SIO_UDP_CONNRESET, &FALSE)` для создаваемых UDP-сокетов (IPv4/IPv6) — ICMP port unreachable больше не вызывает `WSAECONNRESET`/`recvfrom=-1`; прозрачно, default-on.
2. **B8. Sixup без копии 64 КБ на снапшот** (`client.cpp:2424-2426`): `TmpTransSnapBuffer` копируется только из-за `CSnapshot *` в `TranslateSnap`; сделать `const CSnapshot *` (`src/engine/client.h:463`, `gameclient.h:794`, `gameclient.cpp`, `sixup_translate_snapshot.cpp:12`), убрать `mem_copy` и лишнее поле `m_aSnapshotTrans`, если не используется.
3. **B9. Ускорить `UnpackDelta`/поиск айтемов** (`snapshot.cpp`): линейные `CSnapshotBuilder::FindItemIndexByKey`/`GetItemIndex` → хэш-индекс по `Key` за один проход (как `CItemList` в `CreateDelta`), формат/порядок снапшота не менять; замер CPU до/после.
4. **B10. Убрать двойную запись айтемов** (`CSnapshotBuilder::NewItemRaw` → `mem_zero`, затем `mem_copy`/`UndiffItem`): аудит вызовов и опциональный no-zero путь.
5. **B11. Буфер ресендов** (`NET_CONN_BUFFERSIZE = 32 КБ`, `network.h:103`): при потерях `m_Buffer.Allocate` может не сохранить vital; увеличить до 64–128 КБ + счётчик «не сохранено для ресенда» в `bcl_net_stats` (осторожно: память сервера × клиенты).
6. **B12. Телеметрия сети** (консоль/опция, default off): расширить `bcl_net_stats` — байты/сжатие снапшотов на тик, опоздавшие/пропущенные снапшоты, интервалы прихода, отдельно main/dummy; для замеров J4/J5.
7. **B13. Adaptive margin: per-connection + гистерезис** (`bcl_net_adaptive_margin`): отдельные `m_aNetAdaptiveMargin[2]` для main/dummy и мёртвая зона ±1–2 мс; auto margin из Best не трогать.

## Обновление 2026-12-24 (B7–B12, в работе)

- `5d0ab5c` B7: в `net_udp_tune_buffers` (`src/base/net.cpp`) на Windows добавлен `WSAIoctl(Socket, SIO_UDP_CONNRESET, &FALSE, ...)` (best-effort); `SIO_UDP_CONNRESET` определён вручную после `winsock2.h` (`_WSAIOW(IOC_VENDOR, 12)`), т.к. `mswsock.h` до `winsock2.h` ломает MSVC, а clang-format сортирует include. Действует для IPv4 и IPv6 UDP.
- `818903a` B8: `TranslateSnap` принимает `const CSnapshot *` (`engine/client.h`, `gameclient.h`, `sixup_translate_snapshot.cpp`); убрана копия 64 КБ `TmpTransSnapBuffer` и поле `CClient::m_aSnapshotTrans[2]`; вместо `InvalidateItem` на источнике — локальный `bool aInvalid[CSnapshot::MAX_ITEMS]` (невалидные айтемы пропускаются во второй петле `TranslateSnap`), `TmpBuffer3.AsSnapshot()` передаётся напрямую; demo-путь кастует к `const CSnapshot *`.
- `b59fb68` B9: `CSnapshotKeyIndex` (открытая адресация, 2048 слотов, линейное пробирование, `m_aKeys[1024]`) в `snapshot.cpp`; в `UnpackDelta` `PastIndex` для `pFrom` и `NewIndex` для `Builder` вместо линейных `GetItemIndex`/`FindItemIndexByKey`; добавлен `CSnapshotBuilder::NumItems()`; в индекс вставляется фактический ключ айтема; формат и `CreateDelta`/`FindItem` не менялись.
- `97592dd` B10: `CSnapshotBuilder::NewItemRaw` не делает `mem_zero(pObj->Data(), Size)`; все вызовы перезаписывают айтем целиком (`NewItem` mem_copy, `UnpackDelta` UndiffItem/mem_copy, `AddExtendedItemType` цикл) — отмечено в `snapshot.h`/`snapshot.cpp`.
- `45a775e` B11: `NET_CONN_BUFFERSIZE` 32 КБ → 64 КБ (`network.h`; WEBSOCKETS=OFF в сборке); `CNetConnection::m_NumResendsDropped` + getter `NumResendsDropped()`/`CNetClient::ResendDropCount()`, инкремент при `m_Buffer.Allocate == nullptr` в `QueueChunkEx`; `bcl_net_stats` выводит `dropped=N pkt/s` и total, `CClient::m_BclNetStatsPrevDropped`.
- `cee7913` B12 (2026-12-24): `client.h` — `CBclNetSnapStats` (`m_NumSnaps`, `m_CompBytes`, `m_RawBytes`, `m_DeltaBytes`, `m_SkippedTicks` (переименовано в `m_SkippedSnaps` в B12b), `m_LateArrivals`, `m_IntervalSumUs`, `m_IntervalCount`, `m_LastTick`, `m_LastTimeUs`, `Reset()`), `m_aBclNetSnapStats[NUM_DUMMIES]`/`m_aBclNetSnapStatsPrev[NUM_DUMMIES]`, `UpdateBclNetSnapStats(Conn, GameTick, CompBytes, RawBytes, DeltaBytes)`; `client.cpp` — вызов в `ProcessServerPacket` после CRC (Comp=`m_aSnapshotIncomingDataSize[Conn]`, Raw=`SnapSize`, Delta=`DeltaSize`), сброс в `OnEnterGame(Dummy)`, регистрация `bcl_net_stats` с `"?i[verbose]"`; при `bcl_net_stats 1` печатаются строки `snap main|dummy: N/s | comp=.. delta=.. snap=.. ratio=.. | skipped=.. late=.. | interval=.. ms` (дельта от прошлого вызова; total при первом); в первой версии late = интервал > 1.5 тика, skipped = `GameTick-LastTick-1` при `1<Diff<=2*TickSpeed`, интервалы фильтруются `<=1e6 us` (исправлено в B12b ниже). Debug+Release собраны, `git clang-format --diff HEAD` и `git diff --check` чистые.
- `549e23e` B13 (2026-12-24): adaptive margin per-connection + гистерезис: структура `CNetAdaptiveMarginState` (Margin, LastPing, Jitter, PrevResends, ResendCount, ResendRate, LastResendWindow, LastAdjust, `Reset()`) в `m_aNetAdaptive[NUM_DUMMIES]` вместо `m_NetAdaptive*`; `UpdateAdaptiveMargin` работает со слотом `Conn=g_Config.m_ClDummy` (`LocalLatency()` — пинг активного dummy), при выключенной опции/не ONLINE сбрасывает оба слота; `PredictionMargin()` → `m_aNetAdaptive[g_Config.m_ClDummy].m_Margin` (clamp 9..300); `Con_BclNetStats` Ping → `m_aNetAdaptive[g_Config.m_ClDummy].m_LastPing`; `OnEnterGame(Dummy)` → `m_aNetAdaptive[Dummy].Reset()`; шаг 500 мс, `Target = max(9, ping/4) + jitter*0.75 + min(resendRate*2, 30)` clamp 9..300; гистерезис 2 мс: рост если `Margin<0 || Target > Margin+2` → `Margin=Target`; спад если `Target < Margin-2` → `Margin=max(Target, Margin-1)`; в зоне ±2 не менять. `bcl_auto_margin` не трогать. Debug+Release собраны, форматирование чистое.
- `487bd04` B12b (2026-12-24): исправление телеметрии B12 после первого замера. `m_SkippedTicks` → `m_SkippedSnaps`: пропущенные снапшоты сверх штатного 2-тикового шага сервера (`Diff > 2` → `(Diff-1)/2`, default `sv_high_bandwidth 0`); `late` — интервал прихода > 1.5× игрового времени `Diff` тиков (а не >1.5 тика, из-за чего нормальные 40 мс считались late); добавлен `m_aBclNetSnapPrevTime[NUM_DUMMIES]` (устанавливается `time_get_nanoseconds()` в `OnEnterGame(Dummy)`), а `m_aBclNetSnapStatsPrev` и время обновляются при каждом вызове `bcl_net_stats` (включая без `1`) — первый `bcl_net_stats 1` больше не делит накопленные с захода на карту снапшоты на 21 с и не показывает накопленные skipped/late. Debug+Release собраны, `git clang-format --diff HEAD` и `git diff --check` чистые.
- Собраны (Debug+Release, форматирование чистое): B7–B13, B12b. Установлено в D: 2026-12-24 (при закрытой игре, без бэкапов): `DDNet.exe` SHA256 `B7A092AAD149AF81B7BE6AFA88F073EE0BB11EBC30247D09CA51EB3B19C75647`, 7 950 848 Б (B7–B13 + B12b); предыдущая установка `86995C93…` (B7–B13); `*.bak-*` в D: нет.

## B12. Расширенная телеметрия сети — реализовано (`cee7913`, 2026-12-24)

- Команда `bcl_net_stats` получила опциональный аргумент `?i[verbose]`: `bcl_net_stats` — как раньше (+ `dropped=N pkt/s` из B11), `bcl_net_stats 1` — дополнительно по строкам на `main`/`dummy`: `snap N/s | comp=.. B delta=.. B snap=.. B ratio=..x | skipped=.. late=.. | interval=.. ms` (дельта от прошлого вызова; `total ...` при первом вызове).
- `client.h`: `CClient::CBclNetSnapStats` (`m_NumSnaps`, `m_CompBytes`, `m_RawBytes`, `m_DeltaBytes`, `m_SkippedTicks`, `m_LateArrivals`, `m_IntervalSumUs`, `m_IntervalCount`, `m_LastTick`, `m_LastTimeUs`, `Reset()`), `m_aBclNetSnapStats[NUM_DUMMIES]`/`m_aBclNetSnapStatsPrev[NUM_DUMMIES]`, `UpdateBclNetSnapStats(Conn, GameTick, CompBytes, RawBytes, DeltaBytes)`.
- `client.cpp`: вызов в `ProcessServerPacket` после CRC/валидации (`Comp=m_aSnapshotIncomingDataSize[Conn]`, `Raw=SnapSize`, `Delta=DeltaSize`); `skipped` — пропущенные тики (`GameTick-LastTick-1` при `1<Diff<=2*TickSpeed`, скачки после пауз игнорируются); `late` — интервал прихода > 1.5 номинального тика (фильтр 0..1 с); `interval` — средний интервал прихода; сброс в `OnEnterGame(Dummy)`. Формат/протокол не менялись, default-поведение без аргумента расширено только полем `dropped`.
- Debug+Release собраны, `git clang-format --diff HEAD` и `git diff --check` чистые.


## Linux-сборка для Arch (2026-12-24)

- Собрано в GitHub Actions на форке `AsyL1ght/BestClient-Light` во временной ветке `ci/linux-build-20261224` (удалена после сборки; workflow в основную ветку не коммитился), контейнер `archlinux:latest`, runner `ubuntu-22.04`, run `51636372794`, artifact `17788923389`.
- Флаги CMake: `-DCMAKE_BUILD_TYPE=Release -DCLIENT=ON -DSERVER=OFF -DTOOLS=OFF -DPREFER_BUNDLED_LIBS=OFF -DDISCORD=ON -DDISCORD_DYNAMIC=ON -DVULKAN=ON -DWEBSOCKETS=OFF -DDOWNLOAD_GTEST=OFF`, цель `everything`, пакет `package_default`. `DISCORD_DYNAMIC=ON` обязателен: без него CMake линкует абсолютный `/src/ddnet-libs/discord/linux/lib64/discord_game_sdk.so` и RUNPATH содержит `/src/...` (первая сборка `17784708966` отбракована и удалена). При динамическом режиме Discord SDK грузится через `dlopen("discord_game_sdk.so")` из комплекта.
- RUNPATH итогового `DDNet` исправлен на `$ORIGIN` (в собранном бинарнике оставался `/src/build-arch:`; заменена строка DT_RUNPATH, размер файла и NEEDED не менялись), архив перепакован с сохранением прав `-rwxr-xr-x` и структуры tar (формат GNU, 1028 записей).
- Итог лежит в `C:\Users\AsyL1ght\Documents\BestClient-Light\build-linux-arch\` (в git не коммитится): `bestclient-light-linux-x86_64.zip` 45 822 821 Б SHA256 `8CC6897E53FE30554BA9FF5EB05177C822B427BAE462C469720DCB9913AAAD48`; внутри `bestclient-light-5.0-linux_x86_64.tar.xz` 45 810 268 Б SHA256 `3E78DF3D5702531E33C897692DB8ED25F13E0BEFF97A6B219A2CE739236252AF`; распаковано в `bestclient-light-5.0-linux_x86_64\`: `DDNet` 11 981 592 Б SHA256 `C5955E878A0E51D9ADE8B68B01FC6D32F86C0EC3398EFB2A45A3BFFD811E34C4`, `bestclient-light-updater` 48 752 Б SHA256 `22C1FE433CB0422A8BD35BFDF72BE1D7953BB516C0288595519DDE9C60825B40`, `discord_game_sdk.so`, `libsteam_api.so`, `data/` (984 файла), `config_directory.sh`, `license.txt`, `storage.cfg`, `steam_appid.txt`.
- Проверка: ELF — NEEDED без абсолютных путей и без `discord_game_sdk.so`, RUNPATH = `$ORIGIN`; ZIP проходит CRC-тест; tar — 36 каталогов + 992 файла, права `rwxr-xr-x` на `DDNet` и updater, SHA256 файлов из tar совпадают с распакованными. На реальной Arch-машине не запускалось (хост Windows); системные зависимости Arch (sdl2, ffmpeg, vulkan, glew, libnotify, libpulse, curl, sqlite и т.д.) при необходимости ставятся пакетами.
- Запуск: распаковать zip, распаковать tar.xz, в каталоге `bestclient-light-5.0-linux_x86_64` выполнить `./DDNet`. Установленный `D:\SteamLibrary\steamapps\common\best-client-light\DDNet.exe` не затрагивался.
- Облегчённая сборка без `data/` (текстур/звуков и прочих ассетов, 1019 записей) для передачи отдельно: `build-linux-arch\bestclient-light-linux-x86_64-nodata.zip` 5 568 272 Б SHA256 `A8F0F39978188A2078ECBB2BC6C43046F4A46A3B16405AEB9B2A7844ECCB70F1`; внутри `bestclient-light-5.0-linux_x86_64-nodata.tar.xz` 5 566 380 Б SHA256 `C1B49D22DD4C2490C9B0E23F65EA87A07EB57A2929102F4C9C9ED769A7DA001D`. Содержит `DDNet`, `bestclient-light-updater`, `discord_game_sdk.so`, `libsteam_api.so`, `config_directory.sh`, `storage.cfg`, `license.txt`, `steam_appid.txt`; права `755` сохранены. Для запуска в каталог нужно положить `data/` из официального DDNet/архива.

## Обновление 2026-12-26 (исправления по аудиту)

- `bbdf36f` — `CSnapshotStorage::PurgeUntil` (`src/engine/shared/snapshot.cpp`): убран ранний `if(!pNext) break;`; последний просроченный holder тоже отцепляется и возвращается в `m_pFree`, `m_pFirst`/`m_pLast` обнуляются корректно. Устранена утечка B3.
- `9a57089` — кэш текста (`src/engine/client/text.cpp`): в `CGlyphMap` добавлен `m_FaceVersion` (меняется при смене default/icon/fallback/variant face и пресета); `CTextRender` хранит `m_TextCacheFaceVersion` и сбрасывает `m_vTextCache` в `Text()` при несовпадении версии лица или атласа. Исправлен устаревший кэш при `SetCustomFace` (превью шрифтов), смена языка по-прежнему инвалидируется.
- `0d9e139` — `scripts/build_client_debug.bat`: Visual Studio ищется через `vswhere.exe`, запасные пути `Program Files\Microsoft Visual Studio\{18,2022}\...`, пример использования без `E:\`.
- Аудит `NewItemRaw` (B10): контракт «данные не инициализируются, вызывающий пишет все байты» зафиксирован в `snapshot.h`/`snapshot.cpp`; все 3 вызова перезаписывают данные целиком — бага нет.
- После исправлений собраны Debug и Release (`everything`), `git clang-format --diff HEAD` и `git diff --check` чистые. Установленный в D: `DDNet.exe` не обновлялся.
