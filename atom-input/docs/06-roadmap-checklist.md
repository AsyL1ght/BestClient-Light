# 06. Дорожная карта и чек-лист

> Актуальный журнал выполнения и следующие шаги: [08-implementation-progress.md](08-implementation-progress.md).

## Фаза 0. Подготовка (0.5–1 день)
- [x] Форкнуть/клонировать `BestProjectTeam/BestClient-Light`
- [x] Создать ветку `feature/atom-input`
- [x] Собрать базовый проект и убедиться, что игра запускается
- [x] Зафиксировать базовый коммит в описании PR

## Фаза 1. Каркас и конфиг (0.5 дня)
- [x] `BC_INPUTS_ATOM` в `src/engine/shared/config.h`
- [x] Переменные `BclAtomInput*` в `config_variables_bestclient-light.h` (сейчас 19: Amount, DummyAmount, Others, OthersAmount, Hook, HookAmount, Adapt, TurnDamp, TurnDampX, FrozenDamp, Smooth, Interp, Safe, Accel, Feedback, PreInput, Debug, Hud; см. `04`, `11`–`14`)
- [x] `atom_input.h` с объявлением класса и структур `CAtomProfile`
- [x] `atom_input.cpp`: `IsActive`, `Amount`, `Others`, `TickMs`, `SelfTickOffset`,
      `OthersTickOffset`, `Input`, `OnReset`, `ResetActions`

## Фаза 2. Ядро алгоритма (2–3 дня)
- [x] `IsHookClient` / `IsHookLinkedClient` / `IsFrozenClient` (адаптация Light)
- [x] `LocalConn` (отдельный `OthersConn` не понадобился: профили только для self)
- [x] `ComputeTargetMs` со всеми состояниями и множителями (позже: accel damping + состояния для других)
- [x] `StabilizedAmountMs`: EMA 0.70/0.35, сброс на первом тике, смена состояния; кэш на `(ClientId, PredTick, StepMs, ConfigStamp)` (`23d8ce5`)
- [x] Клэмп по доступному горизонту (`MaxTick` / `PredGameTick` / `m_ReceivedPreInput`); для других опция `bcl_atom_input_preinput` (`e9debb4`)
- [x] `SplitAmount`, `ApplyOffset` с переносом `Intra`
- [x] `TryGetPredPos` с проверкой `m_aPredTick`
- [x] `SamplePos` с `SafeGuard`: плавный `m_SafeFade` вместо снэпа (`23d8ce5`), анизотропный клэмп вдоль/поперёк скорости (`e9debb4`)
- [x] `FastInputPos`, `ApplyToRenderedPos`
- [x] `CheckNewInput` с `SnapTap`, sub-tick aiming, `m_HookAction/m_FireAction`
- [x] Сборка Debug проходит после интеграции (`ninja: no work to do`, `DDNet.exe` собран)

## Фаза 3. Интеграция (1–2 дня)
- [x] `m_AtomInput` в `CGameClient` + порядок в списке компонентов
- [x] `IsAtomInputMode()`
- [x] `IsSnapshotInputMode()` включает Atom
- [x] `GetInputPrediction` — ветка Atom
- [x] `SnapshotInputData` — ветка Atom
- [x] `SnapshotApplyOffset` — ветка Atom
- [x] `SnapshotTryGetPredPos` — ветка Atom
- [x] `GetFastInputPos` — ветка Atom
- [x] Рендер других: `ApplyToRenderedPos` в нужном месте цепочки приоритетов
- [x] `GetFreezePos`: `OthersPos` учитывает `m_AtomInput.Others()`
- [x] `CheckNewInput` в `CGameClient`
- [x] `GetComponentName` → `"AtomInput"`
- [x] `m_AtomInput.ResetActions()` в `CControls::OnReset()`
- [x] `client.cpp::HasFastInput` учитывает `BC_INPUTS_ATOM` (найдено при реализации)
- [ ] Проверить `fast_practice.cpp` (должен работать без изменений)

## Фаза 4. UI и локализация (1 день)
- [x] Кнопка `Atom` в ряду Light/Azure/Ancient (4 кнопки)
- [x] `InputsFieldLines` для Atom
- [x] Слайдеры/чекбоксы/кнопки интерполяции в блоке Inputs (+ Safety и Debug)
- [x] Записи в `settings_search_catalog.inl`
- [x] Строки `BcLocalize(...)` и каталог переводов
- [ ] Проверить вёрстку при разных масштабах UI (маленький/большой экран)

## Фаза 5. Тестирование (2–3 дня)
- [ ] Модульные тесты `AtomMath`
- [ ] Сценарии #1–#16 из `05-testing-and-validation.md`
- [ ] Регресс всех 9 существующих режимов + Off
- [ ] Проверка dummy, spectate, pause, practice, смены карты
- [ ] Проверка при `m_ReceivedPreInput == false`
- [ ] Debug-вывод (`bcl_atom_input_debug`), замер invalid-выборок и скачков позиции
- [ ] Сравнение с Ancient при одинаковой мс-настройке (визуально и по метрикам)
- [x] Форматирование новых файлов `.clang-format` (clang-format 20, проверка пройдена)
- [ ] `.clang-tidy` и проверка отсутствия предупреждений в новом коде

## Фаза 6. Полировка и релиз (1 день)
- [ ] Подобрать дефолты (в частности `HookAmount`, `Adapt`)
- [ ] Описать режим в README форка/PR (скриншот блока Inputs)
- [ ] Обновить эти документы по фактическим решениям
- [ ] Оформить PR в свой форк (или upstream, если команда проекта одобрит)

## Обновления v2 (сделано, `23d8ce5`) — см. `09-atom-v2-improvements.md`
- [x] Кэш `StabilizedAmountMs` на предсказанный тик и клиент
- [x] Плавный Safety-fade `1 → 0.5 → 0` вместо мгновенного `RegularPos`
- [x] `bcl_atom_input_debug` 0..2: summary + `event:` при смене состояния/валидности/клампа
- [x] Счётчики сессии: invalid, transitions, clamped, avg_smoothed, тики по состояниям

## Этап 1 (сделано, `e9debb4` + фиксы) — см. `10-atom-stage1.md`
- [x] Гашение по ускорению (`UpdateAccelFade`, `bcl_atom_input_accel`, по умолч. 60)
- [x] Анизотропный клэмп вылета (параллельно/перпендикулярно `m_RegularPredicted.m_Vel`)
- [x] Умные «другие»: `HOOK_LINKED` → hook amount, `FROZEN` → ×0.5·Adapt, EMA 0.50/0.30, сброс после 25 тиков/смены `OFF`
- [x] `bcl_atom_input_preinput` — гейт `m_ReceivedPreInput` для других
- [x] `bcl_atom_input_hud` + `CAtomInput::OnRender` (панель 122×37 в 300-height)
- [x] Команды `atom_status`, `atom_reset_stats`, `atom_dump` (`atom_stats.csv`)
- [x] UI: `Wait for preinput`, `Accel damping`, `HUD overlay`; Debug цикл 0→1→2; `InputsFieldLines` 13/12; поиск настроек
- [x] Release-сборка и копирование в `D:\SteamLibrary\steamapps\common\best-client-light` (бэкап `DDNet.exe.bak-20261224-004138`)
- [x] Исправлен Release-only `str_format` без аргументов → `str_copy` (`07f0997`)
- [ ] Ручная проверка новых фич в игре (HUD, команды, accel, clamp, other states, preinput)
- [x] Этап 2 (часть 1, `b226733`): Hermite-интерполяция по `m_aPredVel[200]` (`bcl_atom_input_interp 4`); `bcl_atom_input_turn_damp`/`bcl_atom_input_frozen_damp` (0..100%, 45/50); UI 4 кнопки/Sliders; переводы ru/zh; Release позже скопирован в D: (`DDNet.exe.bak-20261224-013104`)
- [x] Этап 2: пресеты `Cautious / Balanced / Aggressive` (`9ef1d85`, `BestClientLightApplyAtomPreset`), `InputsFieldLines` Atom 16/15, переводы пресетов
- [ ] Ручная проверка Hermite, Turn/Frozen damping и пресетов в игре (B1–B8 в `05`)
- [x] Этап 3 (`4cff41b`): замкнутый контур по ошибке предсказания (`bcl_atom_input_feedback 0..100`, по умолчанию 0): `RecordPredictionError` в `OnPredict`, `m_FeedbackFade` (0.35..1.0, спад мгновенный, восстановление +0.07/тик), HUD/debug/CSV-телеметрия, слайдер `Error feedback`, `InputsFieldLines` 17/16, переводы
- [ ] Ручная проверка этапа 3 в игре (C1–C7 в `05`)
- [x] Этап 4 (`142d099`): `bcl_atom_input_dummy_amount` (профиль dummy), `bcl_atom_input_turn_damp_x` (горизонтальный TURN), плавный `m_HookBlend` (вход +0.35/тик, выход -0.18/тик), `hb=` в debug, слайдеры `Dummy offset`/`Turn damping X`, `InputsFieldLines` 19/18, переводы; Release скопирован в D: (`DDNet.exe.bak-20261224-015736`)
- [ ] Ручная проверка этапа 4 в игре (D1–D6 в `05`)
- [x] Этап 5 (`c4fbf20`): `bcl_atom_input_smooth` (0..100%, 0 = выкл): конверт `m_TurnBlend` с импульсами флипа/ускорения, плавный `RECOVER`, `tb=` в debug, слайдер `State smoothing`, `InputsFieldLines` 20/19, переводы; Release скопирован в D: (`DDNet.exe.bak-20261224-021156`)
- [ ] Ручная проверка этапа 5 в игре (E1–E6 в `05`)

## Идеи на после v1 / этапы 2–3 (не начаты)
- [x] Этап 2: профиль dummy (`142d099`)
- [x] Этап 2: отдельные профили TURN по горизонтали/вертикали (`142d099`)
- [x] Этап 2: плавное включение hook-профиля с индивидуальной EMA (`142d099`)
- [x] Этап 5: плавные переходы состояний (`TURN` blend, `RECOVER`, TURN по ускорению) (`c4fbf20`)
- [x] Исправления `a8401db`: Safety-fade (`m_SafeFade` — вес якоря 0..1, в покое 0, на смене `+0.5` до 1, спад `-0.25`/тик; `mix(Pos, RegularPos, Fade)`, лимиты `Base + (Relaxed-Base)*Fade`), источник ошибки feedback (`m_aPredPos[Tick % 200]` вместо двойного `m_Cur`), шкала `m_FeedbackDecayTick` = `PredGameTick`, `ResetStats` сбрасывает debug-кэш, удалён мёртвый код (`SelfAmountMs`, `ApplyToRenderedPos`, `m_State`, `m_LastHookTick`, `m_aLastTargetMs`), `IGameClient::HasFastInput()` → `CGameClient::HasFastInput()` (убрана копипаста 10 режимов в `client.cpp`), один `GetFastInputPos` в `UpdateRenderedCharacters`; Debug+Release собраны; Release `build-release\DDNet.exe` (7939072 байт, SHA256 `42F327B9...8DE74DE7AF`) скопирован в D: 2026-12-24 03:03 при закрытой игре (бэкап `DDNet.exe.bak-20261224-030352`, SHA256 совпали)
- [ ] Ручная проверка фиксов в игре (F1–F4 в `05`)
- [ ] Автотест-сравнение режимов на записанной демке (метрики скачков/возвратов).

## После Atom — официальный DDNet (следующая задача, не начата)
- [x] `e3282d8`: `GetInput` O(1) lookup (точный тик, fallback скан) + lookup в `NETMSG_INPUTTIMING`; `INPUT_RING_SIZE=200` в `client.h/cpp`; `ConfigStamp` + `ClPredictDummy` + `ReceivedPreInput`; статистика Atom при `debug 0`; подписи `Hook logic` (чекбоксы Light/Atom) и `Hook amount` (слайдер), поиск/ru/zh; Debug+Release собраны; Release скопирован в D: 2026-12-24 03:21 (`DDNet.exe.bak-20261224-032111`, переводы `*.bak-20261224-032111`, SHA256 совпали)
- [ ] Ручные проверки в игре (пользователь попросил считать выполненными без ручного теста): `F1–F4`, `G1–G5`, `H1–H2`, `I1` в `05`
- [x] `a143d08`: статус/телеметрия Atom без `debug`/feedback; Release скопирован в D: 2026-12-24 03:43 (`DDNet.exe.bak-20261224-034322`)
- [x] `98bc307`: `BclPrediction::RING_SIZE`/`Slot()`, все `% 200` колец предсказания/`m_aPreInputs` в `gameclient.cpp`, `atom_input.cpp`, `fast_practice.cpp`; `SendInput` — `PrepareInputForSend` in-place, без `aSendData`/двух `mem_copy`; Release скопирован в D: 2026-12-24 03:50 (`DDNet.exe.bak-20261224-035006`)
- [x] `ff21b6c`: `BclPrediction::Slot()` в `ancient/azure/cloud/light_input.cpp` и `tclient/trails.cpp`, чистка `Slot((X))`; Debug+Release собраны; Release в D: скопирован в составе `0666eaf` (2026-12-24 05:53, бэкап `DDNet.exe.bak-20261224-055305`)
- [ ] Диспетчер режимов ввода в `CGameClient`/`IGameClient` (`HasFastInput`, `GetInputPrediction`, `SnapshotInputData`, `SnapshotApplyOffset`, `SnapshotTryGetPredPos`, `GetFastInputPos`) вместо ветвлений по 10 режимам; `BclInputs::AnyOthers()/ImmediateOthers()` не знают Atom/Ancient
- [ ] Средне/крупно (по результатам профилирования): `OnPredict` — цикл `GameTick+1..FinalTickSelf` с `CopyWorld/CopyWorldClean` на каждый репредикт (кэш/переигрывание хвоста); `SendInput` — убрать лишние копии через `aSendData` и поштучную упаковку; единая очередь sub-tick ввода с таймстемпами вместо `ClSubTickAiming`-костылей в каждом режиме; адаптивный `PredictionMargin()` (сейчас константа 10, `client.cpp:5676-5679`)
- [ ] План оптимизаций FPS и сети (подробно: `08`, раздел «План оптимизаций FPS и сети»; каждый пункт — отдельный коммит с замерами до/после):
  - [x] База/диагностика: `debug 1` → `[FRAME]`/`COMPONENT BREAKDOWN`; команда `bcl_net_stats` (`0666eaf`)
  - [x] A1: кэш легаси-текста `ITextRender::Text()` (`0666eaf`, `text.cpp`)
  - [x] A2: scratch-буферы `render_layer.cpp`/`players.cpp` (`0666eaf`)
  - [x] A3 (проверено): кулл уже есть — `OptimizerAllowRenderPos` + FPS-fog в `maplayers`/`render_layer`; расширение на particles — по желанию
  - [ ] A4: Vulkan — кэш pipeline/descriptor/vertex buffer, разбор `present=-1000001004` (`OUT_OF_DATE`)
  - [ ] A5: `OnPredict`/репредикт — кэш/переигрывание хвоста после профилирования
  - [x] B1: `SO_RCVBUF/SO_SNDBUF` в `net_udp_create` (`0666eaf`, 1 МБ → fallback)
  - [ ] B2: адаптивный `PredictionMargin` по RTT+jitter+resend (серая зона; опция default 0)
  - [x] B3: snapshot-буферы со стека в поля `CClient` по Conn (`0666eaf`); пул `CSnapshotBuilder`/`SnapshotStorage` — отдельно
  - [x] B4: `SendInput` fast-path одним `CPacker` без `RepackMsg` (`0666eaf`)
  - [x] B5: `timeBeginPeriod(1)`/`timeEndPeriod(1)` на Windows (`0666eaf`)
  - [x] B6: `bcl_net_stats` (`0666eaf`)
  - [x] `0666eaf`: Debug+Release собраны; `clang-format`/`git diff --check` чистые; Release скопирован в D: 2026-12-24 05:53 при закрытой игре (бэкап `DDNet.exe.bak-20261224-055305` = `98bc307`, SHA256 совпали; `build-release\DDNet.exe` 7945728, SHA256 `155180F5…F16DE0BB`); выявился вылет при заходе на сервер → `521f27e`; J1–J3 — считать выполненными без ручного теста
  - [x] `521f27e` (hotfix `0666eaf`): в `SendInput` fast-path добавлен `Pack.Reset()` — `CAbstractPacker` не инициализирует `m_pCurrent` конструктором, из-за чего `Pack.Size()` был мусором и срабатывал assert `network.cpp(39)` `chunk too large` / `network.cpp(445)` `Invalid network chunk size` при заходе на любой сервер; Debug+Release собраны; `clang-format --lines=421:432`/`git diff --check` чистые; Release скопирован в D: 2026-12-24 06:09 при закрытой игре (бэкап `DDNet.exe.bak-20261224-060949` = битый `0666eaf`, SHA256 совпали; `build-release\DDNet.exe` 7945728, SHA256 `41B14FFF…C0938B`)
- [ ] Ограничения: не добавлять в официальный клиент аимбот/автохук/автоматизацию (бан по правилам DDNet); предсказание/сглаживание — клиентская серая зона, проверять правила серверов; сохранять лицензионные notice (DDNet — zlib-подобная, BestClient-Light — MIT); не трогать установленный `D:\...\DDraceNetwork\DDNet.exe` без явной просьбы; отдельный клон официального DDNet не нужен (созданный `Documents\ddnet-official` удалён 2026-12-24) — работаем с upstream-файлами внутри `BestClient-Light`.

## Обновление 2026-12-24 07:00

- [x] B2: адаптивный `PredictionMargin` (`bcl_net_adaptive_margin`, default 0) — `6a5399f`.
- [x] `bcl_net_stats`: resend pkt/s, ping, prediction_margin (adaptive).
- [x] Debug+Release собраны, `git clang-format --diff HEAD` чистый; установлено в D: 07:00 (`44B27875…`, 7947264 B).
- Новое правило: `*.bak-*` в D: не создавать (история в git); перед копированием проверять `Get-Process DDNet`.
- [ ] Проверить `bcl_net_adaptive_margin 1` в бою и `bcl_net_stats`, сравнить с ручным `cl_prediction_margin`.

## Обновление 2026-12-24 (B3, a98d3e2)

- [x] B3: пул `CSnapshotStorage` (холдеры + буферы) — `a98d3e2`.
- [x] Debug+Release собраны, `git clang-format --diff HEAD` и `git diff --check` чистые.
- [ ] Установить Release в D: после закрытия игры (на момент коммита был запущен `DDNet.exe` PID 20104); без бэкапов, сверить SHA256.

## Обновление 2026-12-24 (A6, 0b05df5)

- [x] A6 (часть): превью неймплейтов без per-frame `CNamePlate`/`make_unique` — `0b05df5`.
- [x] Debug+Release собраны, форматирование/`git diff --check` чистые.
- [ ] Установка в D: B3+A6 (`build-release\DDNet.exe`) после закрытия игры; без бэкапов, сверить SHA256.

## Установка 2026-12-24 (B3 `a98d3e2` + A6 `0b05df5`)

- Игра была закрыта; `build-release\DDNet.exe` скопирован в `D:\SteamLibrary\steamapps\common\best-client-light\DDNet.exe` без бэкапов.
- SHA256 `AA8132B3CA02EF693A1F21EC5BACA35519BE61F09EB3A592AD24BD8AFCFD5820`, размер 7946752 Б (источник и цель совпали); `*.bak-*` в D: нет.
- В D: установлены все пункты плана на текущий момент: A1, A2, A6 (часть), B1–B6.

## Состояние на 2026-12-24 (после установки B3+A6)

- [x] Установлено в D: B3+A6 (и A1, A2, B1–B6): SHA256 `AA8132B3CA02EF693A1F21EC5BACA35519BE61F09EB3A592AD24BD8AFCFD5820`, 7946752 Б; `*.bak-*` в D: нет.
- [x] J1–J6 приняты без ручного тестирования; B2 (`bcl_net_adaptive_margin`) и auto margin сосуществуют (по решению пользователя).
- [x] **B7.** Windows `SIO_UDP_CONNRESET` off в `net_udp_tune_buffers` (`src/base/net.cpp`) — `5d0ab5c`.
- [x] **B8.** Sixup: `TranslateSnap` на `const CSnapshot *`, без копии 64 КБ и `m_aSnapshotTrans` — `818903a`.
- [x] **B9.** Хэш-индекс `CSnapshotKeyIndex` в `UnpackDelta` (`snapshot.cpp`) — `b59fb68`.
- [x] **B10.** Убран `mem_zero` в `CSnapshotBuilder::NewItemRaw` — `97592dd`.
- [x] **B11.** `NET_CONN_BUFFERSIZE=64 КБ`, счётчик `dropped` в `bcl_net_stats` — `45a775e`.
- [x] **B12.** Расширенная телеметрия `bcl_net_stats 1` (`CBclNetSnapStats`, `UpdateBclNetSnapStats`, `?i[verbose]`) — `cee7913`.
- [x] **B13.** Adaptive margin per-connection (`m_aNetAdaptive[2]`) + гистерезис ±2 мс (рост сразу, спад −1 мс) — `549e23e`.
- [x] Установка B7–B13 в D: 2026-12-24 при закрытой игре, без бэкапов: SHA256 `86995C93E3D1B1690F073DAE4A5D0F4DC0C145FFFEA2947A387AC199A519DF77`, 7 950 848 Б; `*.bak-*` в D: 0.
- [ ] Замеры J4/J5 и `bcl_net_stats 1` на демке/сервере.

## Обновление 2026-12-24 (B7–B12, в работе)

- [x] B7 Windows `SIO_UDP_CONNRESET` off (`net_udp_tune_buffers`, `net.cpp`) — `5d0ab5c`.
- [x] B8 `TranslateSnap` на `const CSnapshot *`, без копии 64 КБ и `m_aSnapshotTrans` — `818903a`.
- [x] B9 хэш-индекс `CSnapshotKeyIndex` в `UnpackDelta` (`snapshot.cpp`) — `b59fb68`.
- [x] B10 убран `mem_zero` в `CSnapshotBuilder::NewItemRaw` — `97592dd`.
- [x] B11 `NET_CONN_BUFFERSIZE=64 КБ`, счётчик `dropped` в `bcl_net_stats` — `45a775e`.
- [x] B12 телеметрия `bcl_net_stats 1` (`CBclNetSnapStats`, `UpdateBclNetSnapStats`, `?i[verbose]`) — `cee7913`; Debug+Release собраны, форматирование чистое.
- [x] B13 adaptive margin per-connection (`m_aNetAdaptive[2]`) + гистерезис ±2 мс (рост сразу, спад −1 мс) — `549e23e`; Debug+Release собраны, форматирование чистое.
- [x] Установка B7–B13 в D: 2026-12-24 при закрытой игре, без бэкапов: SHA256 `86995C93E3D1B1690F073DAE4A5D0F4DC0C145FFFEA2947A387AC199A519DF77`, 7 950 848 Б; `*.bak-*` в D: 0.
- [ ] Замеры J4/J5 и `bcl_net_stats 1` на демке/сервере.

## B12 (2026-12-24)

- [x] B12 расширенная телеметрия `bcl_net_stats 1` (`cee7913`); Debug+Release собраны, форматирование чистое.
- [x] B13 adaptive margin per-connection + гистерезис ±2 мс (`549e23e`); Debug+Release собраны, форматирование чистое.
- [x] Установка B7–B13 в D: 2026-12-24 (закрытая игра, без бэкапов): SHA256 `86995C93E3D1B1690F073DAE4A5D0F4DC0C145FFFEA2947A387AC199A519DF77`, 7 950 848 Б; `*.bak-*` в D: 0.
## B12b (2026-12-24)

- [x] `487bd04` исправление метрик `bcl_net_stats 1`: `m_SkippedSnaps` — пропущенные снапшоты сверх 2-тикового шага (`Diff > 2` → `(Diff-1)/2`); `late` — интервал > 1.5× игрового времени `Diff` тиков; `m_aBclNetSnapPrevTime` + обновление prev-статистики при каждом вызове `bcl_net_stats` (включая без `1`), чтобы первый verbose-вызов не делил накопленное на 21 с. Debug+Release собраны, `git clang-format --diff HEAD` и `git diff --check` чистые.
- [x] Установлено в D: 2026-12-24 при закрытой игре, без бэкапов: SHA256 `B7A092AAD149AF81B7BE6AFA88F073EE0BB11EBC30247D09CA51EB3B19C75647`, 7 950 848 Б; `*.bak-*` в D: 0.
- [ ] Повторить замеры `bcl_net_stats 1` / J4/J5 на демке/сервере (после B12b).


## Linux-сборка Arch (2026-12-24)

- [x] Собрано в GitHub Actions (временная ветка, удалена): run `51636372794`, artifact `17788923389`; `-DDISCORD=ON -DDISCORD_DYNAMIC=ON -DVULKAN=ON -DWEBSOCKETS=OFF`, `package_default`; RPATH в бинарнике исправлен на `$ORIGIN`, архив перепакован с сохранением прав.
- [x] Результат в `BestClient-Light\build-linux-arch\`: zip 45 822 821 Б SHA256 `8CC6897E53FE30554BA9FF5EB05177C822B427BAE462C469720DCB9913AAAD48`, tar.xz 45 810 268 Б SHA256 `3E78DF3D5702531E33C897692DB8ED25F13E0BEFF97A6B219A2CE739236252AF`, `DDNet` SHA256 `C5955E878A0E51D9ADE8B68B01FC6D32F86C0EC3398EFB2A45A3BFFD811E34C4`; ELF проверен (нужен `discord_game_sdk.so` только через dlopen, RUNPATH `$ORIGIN`); на Arch не запускалось.

## Аудит-исправления (2026-12-26)

- [x] Утечка `PurgeUntil` (последний holder) — `bbdf36f`.
- [x] Инвалидация кэша текста по `FaceVersion` при смене лица/пресета — `9a57089`.
- [x] `scripts/build_client_debug.bat` ищет VS через `vswhere.exe` — `0d9e139`.
- [x] `NewItemRaw`: контракт проверен, все вызовы пишут данные целиком — бага нет.
- [x] Debug+Release собраны, форматирование чистое.
