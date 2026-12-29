# 08. Ход реализации Atom (рабочий журнал)

Обновлено: 2026-12-24. Ниже журнал по датам: ранние записи (с 2026-12-15)
оставлены как история; актуальные изменения — в разделе «Актуальное состояние».

## Актуальное состояние (2026-12-24, этап 5 + фиксы `a8401db` + `e3282d8` + `0666eaf`)

Ветка `feature/atom-input` в `C:\Users\AsyL1ght\Documents\BestClient-Light`;
последние коммиты:

| Коммит | Содержание |
|---|---|
| `521f27e` | Hotfix `0666eaf`: в `SendInput` fast-path добавлен `Pack.Reset()` — `CAbstractPacker` не вызывает `Reset()` в конструкторе, поэтому `CPacker Pack;` без сброса давал мусорный `Pack.Size()` → `CNetChunk::m_DataSize` и assert `network.cpp(39)` `chunk too large` / `network.cpp(445)` `Invalid network chunk size` при заходе на любой сервер (в меню `SendInput` не вызывается). Debug+Release собраны; Release установлен в D: 06:09 (бэкап `DDNet.exe.bak-20261224-060949` = битый `0666eaf`) |
| `0666eaf` | Оптимизации FPS/сети (см. раздел «План оптимизаций»): кэш легаси-текста `ITextRender::Text()` (`text.cpp`, `TEXT_CACHE_SIZE=256`, ключ текст+позиция+размер+флаги+пресет+цвет+версия атласа, сброс на resize/atlas/shutdown), scratch-векторы в `render_layer.cpp`/`players.cpp`, `SO_RCVBUF/SO_SNDBUF` в `net_udp_create` (1 МБ → fallback), persistent snapshot-буферы в `CClient` (вместо ~320 КБ стека на снапшот), `SendInput` одним `CPacker` без `CMsgPacker`/`RepackMsg`, `timeBeginPeriod(1)` в `CClient::Run`, команда `bcl_net_stats` |
| `ff21b6c` | `BclPrediction::Slot()` в `ancient_input.cpp`, `azure_input.cpp`, `cloud_input.cpp`, `light_input.cpp`, `tclient/trails.cpp`; чистка `Slot((X))` → `Slot(X)` |
| `98bc307` | `BclPrediction::RING_SIZE=200`/`Slot(Tick)` в `gameclient.h`; все `% 200` колец предсказания/`m_aPreInputs` заменены в `gameclient.cpp`, `atom_input.cpp`, `fast_practice.cpp`; `SendInput`: `PrepareInputForSend` вызывается in-place над слотом `m_aInputs`, временный `aSendData` и два `mem_copy` удалены |
| `a143d08` | Наблюдение из игры: `atom_status` показывал `OFF/tick=-1`, а при `feedback 0` — `error_samples=0`. Теперь `m_Hud*` обновляются всегда для локального Atom (не только при HUD/debug), а `RecordPredictionError` считает статистику ошибки и `LastErrorUnits` независимо от debug и `Error feedback` (сила feedback влияет только на `fb`) |
| `e3282d8` | Оптимизации/чистка: `CClient::GetInput` — O(1) lookup `m_aInputLookup` по точному тику (с валидацией и прежним линейным fallback); lookup обновляется в `SendInput`, сбрасывается в `OnEnterGame`; `INPUT_RING_SIZE=200`; `NETMSG_INPUTTIMING` тоже через lookup; `ConfigStamp(GameClient)` + `m_ClPredictDummy` + `m_ReceivedPreInput`; `DebugOutput` копит статистику при `debug 0` (вывод только при `>0`); подписи чекбоксов Light/Atom `Hook amount` → `Hook logic` (слайдер не тронут), поиск и ru/zh |
| `a8401db` | Фиксы: Safety-fade инверсия (`m_SafeFade` — вес якоря: 0 в покое, `+0.5` на смене, `-0.25`/тик; `mix(Pos, RegularPos, Fade)`, лимиты `Base → Relaxed` по Fade), источник ошибки feedback (`m_aPredPos[Tick % 200]` вместо `Cur` дважды), шкала `m_FeedbackDecayTick` (`PredGameTick`), `ResetStats` чистит debug-кэш; чистка мёртвого кода и `CGameClient::HasFastInput()` + один `GetFastInputPos` |
| `c4fbf20` | Этап 5: `bcl_atom_input_smooth` (0..100%, 0 = выкл): конверт `m_TurnBlend` с плавным спадом (`0.50-0.34*Smooth`/тик) и импульсами от флипа/резкого ускорения, `STATE_TURN` с масштабом blend, плавный `RECOVER` (`RecoverBlend`), `tb=` в debug, слайдер `State smoothing`, `InputsFieldLines` 20/19, переводы |
| `142d099` | Этап 4: `bcl_atom_input_dummy_amount` (профиль dummy: своё базовое смещение, `LocalBaseAmountMs`, учёт в `IsActive`/`SelfMaxMs`/`HasFastInput`), `bcl_atom_input_turn_damp_x` (горизонтальный TURN, default 0 = выкл), плавный `m_HookBlend` (вход +0.35/тик, выход -0.18/тик, снэп 0.35), `hb=` в debug, слайдеры `Dummy offset`/`Turn damping X`, `InputsFieldLines` 19/18, переводы |
| `4cff41b` | Этап 3: замкнутый контур по ошибке предсказания (`bcl_atom_input_feedback`, `RecordPredictionError`, `m_FeedbackFade`, HUD/debug/CSV-телеметрия, слайдер `Error feedback`) |
| `9ef1d85` | Пресеты Atom `Cautious/Balanced/Aggressive` (9 профильных значений, активный подсвечивается), `InputsFieldLines` 16/15 (потом 17/16, 19/18, теперь 20/19), переводы пресетов |
| `b226733` | Этап 2.1: `m_aPredVel[200]` + Hermite (`interp 4`), `TurnDamp`/`FrozenDamp`, UI 4 кнопки/слайдеры, переводы ru/zh |
| `07f0997` | `str_copy` вместо `str_format` без аргументов (Release `static_assert`) |
| `e9debb4` | Этап 1: `UpdateAccelFade`, анизотропный клэмп, умные «другие», `bcl_atom_input_preinput`, HUD (`OnRender`), команды `atom_*`, UI/поиск |
| `23d8ce5` | v2: `m_aCachedAmountMs` на тик+конфиг, `m_SafeFade` вместо снэпа, Debug 0/1/2 |
| `4af7aaf` | fix вёрстки: `InputsFieldLines` Atom 10/9 (после этапа 1 — 13/12, 2.1 — 15/14, пресеты — 16/15, этап 3 — 17/16, этап 4 — 19/18, этап 5 — 20/19) |
| `8bfd464` | базовая реализация Atom + интеграция + UI + docs в `atom-input/` |
| `8553aac` | `CMakeLists.txt`: `synchronization.lib` для Rust std 1.100 + MSVC (без него падала линковка) |

Конфиг (19 переменных): `bcl_atom_input_{amount, dummy_amount, others,
others_amount, hook, hook_amount, adapt, turn_damp, turn_damp_x, frozen_damp,
smooth, interp, safe, accel, feedback, preinput, debug, hud}`; из них `amount` (0..100
мс, 0=выкл), `dummy_amount` (0..100 мс, 0=как основной; при `amount=0` и
`dummy_amount>0` активен только dummy), `turn_damp` (45), `turn_damp_x` (0 =
горизонтальный TURN выкл), `frozen_damp` (50), `smooth` (0..100%, 0 = выкл:
плавные переходы состояний), `adapt` (0..100%, 100), `accel` (0..100%, 60),
`feedback` (0..100%, 0 = выкл), `interp` (1..4, 3 = Smooth, 4 = Hermite),
`debug` (0..2), `hud` (0..1), `preinput` (0..1).
Команды: `atom_status`, `atom_reset_stats`, `atom_dump` → `atom_stats.csv`.
HUD — `CAtomInput::OnRender`, панель 122×37 в 300-height (только при `hud=1` и
активном Atom; состояние, полоски target/smoothed, `OK/INVALID/CLAMP`, fade,
accel; при `feedback>0` — `fb`/`err`, иначе `raw`; при debug>0 — `inv %`,
transitions, tick).

Этап 4 (dummy/TURN X/HookBlend): `LocalBaseAmountMs` возвращает
`DummyAmount`, если `ClientId == GameClient.m_aLocalIds[1]` и он >0, иначе
`Amount()`; `ComputeTargetMs` использует его как `RawBaseMs` и при 0 даёт
`STATE_OFF`. `SelfMaxMs()` = max(`Amount`, `DummyAmount`, `HookAmount` при
hook). `client.cpp` `HasFastInput` для Atom: `Amount > 0 || DummyAmount > 0`.
`HorizontalDominant` (`|vx| > max(1.75, |vy|+0.5)`) вводит `STATE_TURN` только
при `TurnDampX > 0`; damping в `TURN` выбирается по `VerticalDominant`
(`TurnDamp` или `TurnDampX`). `StateReason(STATE_TURN)` = `"FLIP"`.
`UpdateHookBlend`: при входе в `STATE_HOOK_SELF` `+0.35/тик`, иначе
`-0.18/тик` (лимит шага 24 тика), первый тик 0.35/0; `STATE_HOOK_SELF`:
`mix(MoveBaseMs, HookAmountMs(), hb)`; в `CRUISE` при `hb>0` и включённом hook
— тот же mix для плавного возврата. Подробно — `13-atom-stage4-dummy-turnx-hook.md`.

Этап 5 (Smooth): при `bcl_atom_input_smooth > 0` в `ComputeTargetMs` до
выбора состояния вызывается `UpdateTurnBlend` (`AllowTurnImpulse = !InHookState
&& !Frozen && !Recover`): спад `0.50-0.34*Smooth`/тик (кэп 24 тика), импульс
флипа `clamp(|Vel|/4,0,1)` (ось по `VerticalDominant`/`HorizontalDominant`,
иначе `|vy|>|vx|`), импульс ускорения `clamp((Rel-0.30)/0.50,0,1)` при
`Sharp` (`dot < 0.25*|v||v'|` если `MinSpeed>2`, иначе `dot<0`) и `Rel>0.30`,
ось по большей `|Δv|`; при коэффициенте оси 0 импульс игнорируется. `STATE_TURN`
в smooth: `m_TurnBlend > 0.02` и коэффициент оси > 0, цель
`MoveBaseMs * (1 - Coef*Adapt*tb)`. `STATE_RECOVER`:
`RawBaseMs * (1 - FrozenDamp*Adapt*RecoverBlend)`, `RecoverBlend =
clamp(1 - 0.5*(PredTick - m_FrozenUntilTick), 0, 1)`. `tb=` добавлен в debug.
При `smooth == 0` — поведение этапа 4. Подробно —
`14-atom-stage5-smooth-states.md`.

Hermite: скорости `CCharacterCore::m_Vel` пишутся в `m_aPredVel[Tick % 200]`
при каждой записи `m_aPredPos` (5 точек: 3 в `gameclient.cpp`, 2 в
`fast_practice.cpp`); `InterpolateWithVel` выбирает Hermite при `interp == 4`
в `IsValidPredSample`, `SamplePos` и fallback `FastInputPos`. Остальные режимы
интерполяции не изменены. Переводы `russian.txt`/`simplified_chinese.txt`
дополнены (секции `[BestClient Light]`).

Этап 3 (feedback): в `CGameClient::OnPredict` (перед рестартом предсказания)
вызывается `m_AtomInput.RecordPredictionError(*this, LocalId, PredPos, ActualPos,
Tick)`; сравнивается `m_aPredPos[Tick % 200]` (если `m_aPredTick` совпал) с
подтверждённой позицией снимка; порог `max(4, 0.4 * max(6, 2.5*|Vel|))`;
`Impulse = clamp((err-thr)/trusted*0.6, 0.05, 1.0)`;
`TargetFade = clamp(1 - Strength*0.65*Impulse, 0.35, 1.0)`; `m_FeedbackFade`
падает мгновенно и восстанавливается по `+0.07/тик` (≈9–10 тиков из 0.35).
В `ComputeTargetMs` локально `MoveBaseMs = Raw * AccelFade * FeedbackFade`
(CRUISE и TURN; HOOK_SELF/FROZEN/RECOVER не затрагиваются). Статистика:
`m_DebugErrorSamples/Sum/Max`, выводятся в debug/HUD/`atom_status`/`atom_dump`
(`error_samples`, `error_avg_units`, `error_max_units`, `feedback_scale`,
`hud_error_units`). См. `12-atom-stage3-error-feedback.md`.

Сборка: `scripts/build-client.ps1` (`-Config Debug|Release`); Debug и Release
проходят после `a8401db` и `e3282d8`. `clang-format --dry-run --Werror` по
`atom_input.h/.cpp` проходит; изменённые диапазоны `client.cpp/h` и
`menus_bestclient-light.cpp` отформатированы; `git diff --check` чистый.
`e3282d8` собран в `build-release\DDNet.exe` (7939584 байт, SHA256
`36F017D3E1E4082C4D3C2FDD0FDA74183FB543B0FA908912BBD111F1BCA92687`) и
**скопирован в D: 2026-12-24 03:21**, когда игра была закрыта (SHA256
источника и цели совпали; переводы в D: тоже обновлены).
`a143d08` собран в `build-release\DDNet.exe` (7939584 байт, SHA256
`23CB60ADD80D343D46C788F6C926D9538AABEC64F2D7132F4ADFE352EBCAF99B`) и
**скопирован в D: 2026-12-24 03:43**, когда игра была закрыта (бэкап
`DDNet.exe.bak-20261224-034322`, SHA256 источника и цели совпали; переводы не
менялись).

Release-копии в `D:\SteamLibrary\steamapps\common\best-client-light`:
- этап 2 (Hermite + damping + пресеты, `9ef1d85`) **скопирован 2026-12-24
  01:31**, когда игра была закрыта: бэкап `DDNet.exe.bak-20261224-013104`,
  SHA256 источника и цели совпали (`36459F2E...708F94`), длина 7931392;
- этап 3 (`4cff41b`) **скопирован 2026-12-24 01:42**, когда игра была закрыта:
  бэкап `DDNet.exe.bak-20261224-014204`, SHA256 совпали
  (`EB1F1000...CBF61FE`), длина 7934976; файлы переводов в D: тоже обновлены
  (`*.bak-20261224-014204`);
- этап 4 (`142d099`) **скопирован 2026-12-24 01:57**, когда игра была закрыта:
  бэкап `DDNet.exe.bak-20261224-015736`, SHA256 совпали
  (`87397FD1...E08FB708`), длина 7936000; файлы переводов в D: тоже обновлены
  (`*.bak-20261224-015736`);
- этап 5 (`c4fbf20`) **скопирован 2026-12-24 02:11**, когда игра была закрыта:
  бэкап `DDNet.exe.bak-20261224-021156`, SHA256 совпали
  (`2D3D5BE2...073400F6`), длина 7939584; файлы переводов в D: тоже обновлены
  (`*.bak-20261224-021156`);
- фиксы `a8401db` **скопированы 2026-12-24 03:03**, когда игра была закрыта:
  бэкап `DDNet.exe.bak-20261224-030352` (в нём был этап 5 `c4fbf20`, 7939584,
  SHA256 `2D3D5BE2...073400F6`), SHA256 источника и цели совпали
  (`42F327B9...8DE74DE7AF`), длина 7939072; файлы переводов в D: сверены —
  совпадают с исходниками (не менялись).
- `e3282d8` **скопирован 2026-12-24 03:21**, когда игра была закрыта:
  бэкап `DDNet.exe.bak-20261224-032111` (в нём `a8401db`, 7939072, SHA256
  `42F327B9...8DE74DE7AF`), SHA256 источника и цели совпали
  (`36F017D3...1BCA92687`), длина 7939584; переводы в D: обновлены с
  бэкапами `*.bak-20261224-032111`.
- `a143d08` **скопирован 2026-12-24 03:43**, когда игра была закрыта:
  бэкап `DDNet.exe.bak-20261224-034322` (в нём `e3282d8`, 7939584, SHA256
  `36F017D3...1BCA92687`), SHA256 источника и цели совпали
  (`23CB60AD...EBCAF99B`), длина 7939584; переводы не менялись.
- `98bc307` **скопирован 2026-12-24 03:50**, когда игра была закрыта:
  бэкап `DDNet.exe.bak-20261224-035006` (в нём `a143d08`, 7939584, SHA256
  `23CB60AD...EBCAF99B`), SHA256 источника и цели совпали
  (`0146EA35...6589A24D`), длина 7939584; переводы не менялись.
- `ff21b6c` собран в `build-release\DDNet.exe` (7939584, SHA256
  `F39AC4B4...0E79B011`), в D: не копировался отдельно — вошёл в `0666eaf`.
- `0666eaf` **скопирован 2026-12-24 05:53**, когда игра была закрыта:
  бэкап `DDNet.exe.bak-20261224-055305` (в нём `98bc307`, 7939584, SHA256
  `0146EA35...6589A24D`), SHA256 источника и цели совпали
  (`155180F5...F16DE0BB`), длина 7945728; переводы не менялись. При заходе
  на любой сервер выявился вылет (assert `network.cpp` `chunk too large` /
  `Invalid network chunk size`) — причина: `CPacker Pack;` в `SendInput`
  без `Pack.Reset()`; исправлено в `521f27e`.
- `521f27e` **скопирован 2026-12-24 06:09**, игра была закрыта:
  бэкап `DDNet.exe.bak-20261224-060949` (в нём битый `0666eaf`, 7945728,
  SHA256 `155180F5...F16DE0BB`), SHA256 источника и цели совпали
  (`41B14FFF...C0938B`), длина 7945728; переводы не менялись.

Осталось:
- Ручные игровые тесты (HUD/команды/accel/clamp/умные others/preinput,
  Hermite и Turn/Frozen damping — B1–B8, пресеты; замкнутый контур —
  C1–C7; dummy/TURN X/плавный hook — D1–D6; плавные состояния — E1–E6; фиксы
  `a8401db` — F1–F4; `e3282d8` — G1–G5; `a143d08` — H1–H2; `98bc307`/`ff21b6c` —
  I1 в `05-testing-and-validation.md`; пользователь попросил считать проверки
  выполненными без ручного теста), регресс 9 режимов + Off,
  spectate/practice/map change, вёрстка UI на разных масштабах,
  `.clang-tidy`, модульные тесты.
- Оставшийся пункт (см. `06`, `14`): автотест-сравнение режимов на записанной
  демке (метрики скачков/возвратов); телеметрия ошибки уже собирается в
  debug/HUD/`atom_dump`.
- Документация синхронизирована между `C:\Users\AsyL1ght\Documents\atom-input`
  и `BestClient-Light\atom-input\` (после каждого обновления копировать и
  коммитить в оба репозитория).
- Пользовательский пресет `atom_surprise.cfg` в `%APPDATA%\DDNet` и папке клиента
  и текущие настройки пользователя (35 мс, 35 мс others, hook off, accel 60%,
  feedback 0, adaptation 100%, turn 45, frozen 50, dummy 0, turn X 0,
  smooth 0, interp Smooth, safety off) — не менять без спроса.

## Улучшения ядра и интеграции (BestClient-Light, следующая задача, начата)

Пользователь: «зачем официальный клонировать? просто в том клиенте будем менять
файлы официального клиента для улучшения» → работаем с upstream-файлами внутри
`BestClient-Light`; отдельный клон `Documents\ddnet-official` удалён
2026-12-24 по просьбе пользователя. Установленную игру в
`D:\SteamLibrary\steamapps\common\DDraceNetwork` не трогать. Ограничение: не
добавлять аимбот/автохук/автоматизацию; сохранять лицензии/notice.

Сделано в `e3282d8`:
- `GetInput` — O(1) lookup по точному тику (fallback на прежний скан 200) и
  lookup в `NETMSG_INPUTTIMING`; `INPUT_RING_SIZE=200` в `client.h/cpp`
  (`m_aInputs`, reset, `SendInput`, `GetInput`, `OnEnterGame`).
- `ConfigStamp(GameClient)` учитывает `m_ClPredictDummy` и `m_ReceivedPreInput`.
- `DebugOutput` обновляет статистику на каждом локальном предсказанном тике
  независимо от `debug`; `atom_status`/`atom_dump` работают при `debug 0`.
- Подписи `Hook logic` (чекбоксы Light/Atom) отделены от слайдера `Hook amount`;
  переводы ru/zh, поиск.

Сделано в `98bc307` и `ff21b6c` (следом за `e3282d8`):
- `BclPrediction::RING_SIZE`/`Slot()` вместо `% 200` по всем кольцам
  предсказания (`m_aPredPos/m_aPredVel/m_aPredTick`) и `m_aPreInputs` в
  `gameclient.cpp`, `atom_input.cpp`, `fast_practice.cpp`, `ancient_input.cpp`,
  `azure_input.cpp`, `cloud_input.cpp`, `light_input.cpp`, `tclient/trails.cpp`;
  убраны лишние скобки `Slot((X))`.
- `SendInput` — убраны временный `aSendData` и лишние `mem_copy`,
  `PrepareInputForSend` работает прямо над слотом `m_aInputs`.

Следующие кандидаты (по возрастанию объёма; пока не начаты):
- Диспетчер режимов ввода: 5 развилок в `gameclient.cpp` (`GetInputPrediction`,
  `SnapshotInputData`, `SnapshotApplyOffset`, `SnapshotTryGetPredPos`,
  `GetFastInputPos`, `UpdateRenderedCharacters`); `HasFastInput` уже вынесен
  (`a8401db`); `BclInputs::AnyOthers()/ImmediateOthers()` не знают Atom/Ancient.
- `OnPredict` (`gameclient.cpp:3157+`): цикл `GameTick+1..FinalTickSelf` с
  `CopyWorld/CopyWorldClean` на каждый репредикт (+до 5 тиков с Atom) — сначала
  профилировать, затем кэш/переигрывание хвоста.
- `SendInput` — поштучная упаковка в `CMsgPacker`, dummy-воркэраунд `Force`.
- Sub-tick ввод: `ClSubTickAiming`-костыли в `binds.cpp`, `controls.cpp`,
  `atom_input.cpp`, `ancient/azure/cloud/light_input.cpp` → единая очередь
  событий ввода с таймстемпами.
- `PredictionMargin()` (`client.cpp:5676-5679`) — константа 10 мс + кастомный
  `TcSmoothPredictionMargin` → адаптивный margin по RTT/jitter (серая зона по
  влиянию на предсказание).
- `InputsFieldLines` в `menus_bestclient-light.cpp` (захардкоженные 20/19 для
  Atom) — при желании вынести в именованные константы/пересчёт.
- Правила/лицензии: не добавлять аимбот/автохук/автоматизацию; предсказание —
  клиентская серая зона (правила конкретных серверов); сохранять notice
  (DDNet — zlib-подобная, BestClient-Light — MIT); установленный
  `D:\...\DDraceNetwork\DDNet.exe` не трогать без явной просьбы.

## План оптимизаций FPS и сети (интернет) — 2026-12-24 (выполняется)

Выполнено в `0666eaf` (Debug+Release собраны, `clang-format --dry-run --Werror`
по `text.cpp`/`net.cpp`/`players.cpp`/`render_layer.cpp` и `git diff --check`
чистые):
- **A1** — кэш легаси-текста `ITextRender::Text()` в `engine/client/text.cpp`:
  `STextCacheEntry[256]` в `CTextRender`; ключ — текст, x/y, размер, `LineWidth`,
  `m_RenderFlags`, пресет шрифта, цвет; сброс на resize/`Shutdown`/смену версии
  атласа (`CGlyphMap::m_AtlasVersion`, инкремент в `IncreaseGlyphMapSize`/`Clear`);
  контейнеры без `ONE_TIME_USE`, переполнение — round-robin с удалением старого.
- **A2** — `render_layer.cpp` (`vpIndexOffsets`/`vDrawCounts`) и `players.cpp`
  (`vLineSegments`/`vLineQuadSegments`) — статические scratch-векторы с `clear()`.
- **B1** — `net.cpp`: `net_udp_tune_buffers()` для IPv4/IPv6 UDP:
  `SO_RCVBUF`/`SO_SNDBUF` 1 МБ → 512/256/128/64 КБ fallback (ошибки молча).
- **B3** — `client.h/cpp`: `m_aSnapshotTmpDelta/Tmp/TmpAlt/Trans/SnapSeven` по
  `Conn` вместо стековых буферов в `ProcessServerPacket`/`OnDemoPlayerSnapshot`.
- **B4** — `SendInput`: один `CPacker` + `m_aNetClient[i].Send` без
  `CMsgPacker`→`RepackMsg`→`SendMsg`; формат тот же, sixup через `protocol7`.
- **B5** — Windows: `timeBeginPeriod(1)` в `CClient::Run` и `timeEndPeriod(1)`
  на выходе.
- **B6** — команда `bcl_net_stats` (`Con_BclNetStats`): пакеты/байты в секунду
  от `net_stats()`, суммарно при первом вызове, текущий `PredictionMargin()`.
- Проверено: A3 в основном уже есть (`OptimizerAllowRenderPos` в
  players/trails/items/mod, FPS-fog-кулл в `maplayers.cpp` и `render_layer.cpp`);
  A4: `vkCmdBindPipeline` уже кэширует последний pipeline.
- Установлено: `0666eaf` скопирован в D: 2026-12-24 05:53 при закрытой игре
  (бэкап `DDNet.exe.bak-20261224-055305` = `98bc307`, SHA256 совпали;
  переводы не менялись). Обнаружен вылет при заходе на сервер
  (`SendInput` fast-path без `Pack.Reset()` → мусорный `CNetChunk::m_DataSize`)
  → hotfix `521f27e` собран (Debug+Release) и установлен в D: 06:09
  (бэкап `DDNet.exe.bak-20261224-060949` = битый `0666eaf`).

Осталось: **B2** адаптивный `PredictionMargin` (опция default 0), **A4**
`present=-1000001004`/`OUT_OF_DATE` и staging по кадру, **A5** `OnPredict`,
**A6** профиль/остальное.

### Исходный план (детали)

Цель: снизить стоимость кадра (CPU/GPU, стабильность frame time → FPS) и
сетевые задержки/потери (интернет), не меняя протокол, поведение ввода,
пользовательские настройки и значения по умолчанию (любые новые опции:
`0` = как сейчас). Серые зоны (предсказание/сглаживание) — только с явной
опцией и без автоматизации. Каждый пункт — отдельный коммит с замерами до/после.

### 0. База и измерения (до правок)
- FPS: `debug 1` даёт `[FRAME] avg: Update/Render/Swap (FPS)` каждые 120 кадров
  (`client.cpp:3660-3680`) и `COMPONENT BREAKDOWN` топ-10 компонентов по
  `Render/Update` (`gameclient.cpp:989-1010`); плюс `cl_showfps 1`,
  `dbg_graphs 1`; замеры frame time (avg/p99) на записанной демке. Результаты — в
  `05-testing-and-validation.md`.
- Сеть: временная/постоянная диагностика `bcl_net_stats` (ping/jitter из
  `m_aInputtimeMarginGraphs`/`m_aGametimeMarginGraphs`, байты/пакеты/с, resend,
  потери); команду добавить в клиент (read-only, без влияния на ввод).
- Приборная база уже есть (`m_aCompTiming`, `m_ClientPerfFrames`), новых
  тяжёлых профилировщиков не добавлять.

### A. FPS (по ожидаемому эффекту)
- **A1. Кэш текста UI (CPU+GPU, низкий риск, наибольший эффект).** Сейчас
  `ITextRender::Text()` = `TextEx` с `TEXT_RENDER_FLAG_ONE_TIME_USE`: каждый
  вызов каждый кадр создаёт временный контейнер, грузит его в GPU
  (`UploadTextContainer` → `CreateBufferObject(ONE_TIME_USE)`) и удаляет
  (`text.cpp:1492-1500,1584-1602,2265-2275`). Горячие вызовы на кадр:
  `hud.cpp` (42), `statboard.cpp` (13), `tclient/statusbar.cpp` (10),
  `debughud.cpp` (7), `bestclient-light/minimap.cpp` (7), `spectator.cpp` (6),
  `bestclient-light/music_player.cpp` (6), `bestclient-light/activity_hud.cpp`
  (4), `bestclient-light/atom_input.cpp` (4), `console.cpp` (4),
  `scoreboard.cpp` (3), `bestclient-light/finish_prediction.cpp` (3).
  План: кэшируемые `CreateTextContainer`/`RenderTextContainer` с ключом
  (текст+размер+шрифт+флаги+цвет) и пересборкой только при изменении; для
  часто меняющихся чисел (FPS/ping/таймеры) — throttling обновления или
  перерисовка символов; HUD/Atom только отображение, на ввод не влияет.
- **A2. Аллокации в рендер-пути (CPU, низкий риск).**
  `render_layer.cpp:404-425` — `std::vector<char*> vpIndexOffsets` и
  `std::vector<unsigned int> vDrawCounts` на каждый кадр для частично видимого
  тайл-слоя → переиспользуемые scratch-буферы (clear + reserve);
  `players.cpp:279,455` — векторы сегментов hook-коллизии на игрока/кадр →
  scratch-буферы; вычистить `std::vector`/`std::string`/`str_format` из
  per-frame `OnRender` (в т.ч. `nameplates.cpp:99,853` — только при изменениях).
- **A3. Кулл невидимого (CPU+GPU, низкий риск).** Расширить существующий
  FPS-fog-кулл (`m_Optimizer.CullMapTiles/FogHalfW/FogHalfH`,
  `maplayers.cpp:68-71`, `render_layer.cpp:350`) на остальные рендер-циклы:
  пикапы/лазеры/снаряды (`items.cpp`), партиклы, пузыри чата, хвосты, никнеймы
  за пределами `CScreenRect`+`ScreenRect` (AABB-отсев); активен только при
  `bcl_optimizer_fps_*` (дефолт 0 не менять).
- **A4. Vulkan/командный буфер (GPU/CPU).** `backend_vulkan.cpp:3476`
  (`vkCmdBindPipeline` на каждый draw) — кэш последнего pipeline/дескрипторов/
  vertex buffer в command-листе, пропуск дублей; проверить `vkMapMemory`/
  staging на кадр (`backend_vulkan.cpp:1758+`) и update дескрипторов (~7752);
  разобрать `vulkan present result=-1000001004` (`VK_ERROR_OUT_OF_DATE_KHR`,
  `backend_vulkan.cpp:2471-2477`, `CheckVulkanCriticalError` 1282) — найти
  триггер (fullscreen/alt-tab/размер) и убрать лишние recreate/хич.
- **A5. `OnPredict` и репредикт (CPU, после профилирования).**
  `gameclient.cpp:3157+`, `CopyWorld/CopyWorldClean` на каждый репредикт
  (с Atom до +5 тиков): замерить топ компонентов; затем кэш базового мира /
  переигрывание только хвоста — без изменения симуляции.
- **A6. Остальное по профилю:** диспетчер режимов ввода, `SendInput`
  (уже без temp-копии; см. выше), `InputsFieldLines` (`menus_bestclient-light.cpp`).

### B. Сеть («интернет»)
- **B1. Буферы UDP-сокета (просто, безопасно).** `net_udp_create`
  (`src/base/net.cpp:913+`) ставит `SO_BROADCAST`, `IP_TOS=0xB8`,
  `IPV6_TCLASS`, non-blocking, но НЕ `SO_RCVBUF/SO_SNDBUF` (в `net.cpp`
  их нет вообще). Добавить увеличенные буферы (напр. 1–4 МБ, с fallback и
  логом только при ошибке) — меньше дропов снапшотов при микрофризах/джиттере;
  протокол не меняется.
- **B2. Адаптивный `PredictionMargin` (серая зона, default 0).** Сейчас
  `PredictionMargin()` = `cl_prediction_margin` или 10 мс (`client.cpp:5702-5704`),
  `m_PredictedTime` использует это (`client.cpp:424-426,2238-2239,2459`);
  `automargin.cpp` (`bcl_auto_margin`) раз в 0.5 с меняет глобальный
  `g_Config.m_ClPredictionMargin` только по ping/jitter, без потерь/resend.
  Сделать per-connection margin по RTT+jitter+resend/loss с гистерезисом и
  clamp 9..300 (в `m_aInputs[Conn][slot].m_PredictionMargin`/`CSmoothTime`),
  опция `bcl_net_adaptive_margin` (0 = выкл).
- **B3. Приём снапшотов (CPU/аллокации/латентность).** `ProcessServerPacket`
  (`client.cpp:1729+`): на каждый снапшот на стеке `CSnapshotDeltaBuffer
  TmpBuffer2` (128 КБ) + `CSnapshotBuffer TmpBuffer3` (64 КБ) + `AltSnapBuffer`
  (64 КБ), для sixup ещё `TmpTransSnapBuffer` 64 КБ с лишним `mem_copy`
  (`~2396-2405`); вынести в persistent-поля по Conn, для sixup переводить без
  лишнего копирования; проверить `CSnapshotBuilder`/`SnapshotStorage`
  (malloc на снапшот, `snapshot.cpp:686-696`) — пул/резерв.
- **B4. Отправка ввода.** `SendInput` (`client.cpp:390-470`): `OnSnapInput` →
  `PrepareInputForSend` in-place → `CMsgPacker` → `SendMsg` → `RepackMsg`
  (вторая упаковка) → `QueueChunkEx` (`network_conn.cpp:143+`). Для не-sixup
  собирать сообщение сразу в chunk-buffer одним проходом (fast-path в
  `SendMsg`), протокол и содержимое не менять; dummy-воркэраунд `Force`.
- **B5. Ожидание цикла (латентность).** `CClient::Run` (`client.cpp:3699-3723`):
  `net_socket_read_wait` (select с шагом `WaitTime/2`, `net.cpp:736+`) и
  `sleep_for`; на Windows проверить точность таймера (SDL/winmm) и уменьшить
  overshoot ожидания перед deadline; замерить input-to-send задержку.
- **B6. Телеметрия.** `bcl_net_stats` (см. 0) и `dbg_graphs`; трафик клиент→сервер
  уже минимальный (~50 Гц input); сжатие/`Compress` в протоколе не менять.
- **Не делать:** менять протокол/частоту тиков, отключать проверки/валидацию,
  ослаблять отправку input в ущерб корректности, автоматизацию/аимбот/автохук.

### Порядок работ и проверка
1. [x] Установить `ff21b6c` в D: (выполнено вместе с `0666eaf` 2026-12-24 05:53, бэкап `DDNet.exe.bak-20261224-055305`, SHA256 совпали; затем hotfix `521f27e` установлен 06:09, бэкап `DDNet.exe.bak-20261224-060949`).
2. Измерения (0) → A1 → A2 → A3 → B1 → B2 → B3 → B4 → B5 → A4 → A5 → A6.
3. Каждый шаг: Debug+Release собираются; `clang-format --dry-run --Werror` для
   `atom_input.h/.cpp`, `menus_bestclient-light.cpp`; `git diff --check`;
   замеры до/после — в `docs/05` (раздел J: J1 — FPS/демка, J2 — сеть/пинг,
   J3 — регресс ввода/9 режимов+Off); Release в D: — только при закрытой игре
   с `DDNet.exe.bak-<stamp>` и сверкой SHA256.

## Итог

> Историческая запись о базовой реализации v1 (2026-12-15). Актуальное
> состояние и коммиты этапов 1–5 — в разделе «Актуальное состояние» выше.

Реализация Atom в форке `C:\Users\AsyL1ght\Documents\BestClient-Light` завершена
(ветка `feature/atom-input`, базовый HEAD `8553aac`). Debug-сборка проходит:
`build-debug\DDNet.exe` собран, `ninja: no work to do` при повторной сборке.
Новые файлы отформатированы `clang-format` 20.1.8 (проверка `--dry-run --Werror`
по `atom_input.h/.cpp` проходит); `git diff --check` чистый.

## Что реализовано

### Новые файлы

- `src/game/client/components/bestclient-light/atom_input.h` — `CAtomInput`,
  `CAtomProfile`, состояния `OFF/CRUISE/TURN/HOOK_SELF/HOOK_LINKED/FROZEN/RECOVER`.
- `src/game/client/components/bestclient-light/atom_input.cpp` — полная реализация:
  - `IsActive/Amount/Others/SelfAmountMs/OthersAmountMs`;
  - `IsHookClient`/`IsHookLinkedClient` (адаптация Light), `IsFrozenClient`
    (`m_Predicted`/`m_RegularPredicted`: `m_FreezeEnd`, `m_LiveFrozen`);
  - `ComputeTargetMs`: приоритет `HOOK > FROZEN > RECOVER > TURN > CRUISE`;
    `TURN` при вертикальном доминировании и развороте за 1–2 предсказанных тика;
    `RECOVER` — 2 тика после заморозки; hook-гистерезис 2 тика обновляется
    один раз на `PredTick`;
  - `StabilizedAmountMs`: EMA 0.70 вниз / 0.35 вверх, мгновенный первый тик,
    доп. шаг EMA при смене состояния, клэмп по доступному горизонту
    `PredGameTick + HorizonTicks`, для others — без EMA и только при
    `Others() && m_ReceivedPreInput`;
  - `SelfTickOffset/OthersTickOffset` учитывают `max(Amount, HookAmount)`
    при включённом hook-профиле;
  - `SplitAmount`, `ApplyOffset` (перенос `Intra`), `Interpolate`
    (Linear/Cubic/Smooth), `TryGetPredPos`/`IsValidPredSample`
    (строгая проверка `m_aPredTick` и `MaxTick`);
  - `SamplePos`: при `SafeGuard` — `RegularPos` при смене freeze/hook-состояния,
    ограничение `MaxAdvance`; `FastInputPos`, `ApplyToRenderedPos`;
  - `CheckNewInput`: копирование логики Light + SnapTap + sub-tick aiming;
    `m_HookAction/m_FireAction` удерживают цель один тик и сбрасываются,
    чтобы цель мыши не залипала (сознательное отличие от Light);
  - `OnReset`/`ResetActions`, debug-вывод `dbg_msg("atom", ...)` не чаще 1 раза
    в секунду: состояние, цель, сглаженное смещение, валидность выборки,
    строка про others (`enabled/preinput/count`).

### Конфиг и enum

- `BC_INPUTS_ATOM` добавлен в конец `src/engine/shared/config.h`.
- `bcl_inputs` расширен до `0..10`, описание дополнено `10 = atom`.
- Добавлены 9 переменных `BclAtomInput*` (значения по `docs/04`):
  Amount=0, Others=0, OthersAmount=0, Hook=1, HookAmount=37, Adapt=100,
  Interp=3, Safe=1, Debug=0.

### Интеграция

- `CMakeLists.txt`: `atom_input.cpp/.h`.
- `gameclient.h/.cpp`: include, `m_AtomInput`, `IsAtomInputMode()`;
  ветки в `GetInputPrediction`, `SnapshotInputData`, `SnapshotApplyOffset`,
  `SnapshotTryGetPredPos`, `GetFastInputPos`, `CheckNewInput`, `GetComponentName`;
  `IsSnapshotInputMode()`; рендер других через `ApplyToRenderedPos`;
  `GetFreezePos` учитывает `m_AtomInput.Others()`.
- `controls.cpp`: `m_AtomInput.ResetActions()` в `OnReset()`.
- `client.cpp::HasFastInput`: условие `BC_INPUTS_ATOM && BclAtomInputAmount > 0`
  (в исходном плане отсутствовало, без него не вызывался бы `CheckNewInput`).

### UI и локализация

- `menus_bestclient-light.cpp`: 4-я кнопка `Atom` в ряду Light/Azure/Ancient;
  `InputsFieldLines` для Atom; слайдеры Amount/OthersAmount/HookAmount,
  чекбоксы Others/Hook/Safety/Debug, `Adaptation`, кнопки интерполяции;
  при включении Hook с нулевым значением выставляется 37.
- `settings_search_catalog.inl`: записи Atom (offset, others, hook, adapt,
  interp, safety, debug).
- `russian.txt` и `simplified_chinese.txt`: добавлены `Atom`,
  `Atom input others`, `Adaptation`, `Safety`, `Debug` (остальные ключи уже были).

## Правка после теста «others дёргаются»

Исправлено поведение Atom для других игроков:

- убран `SafeGuard` для others — он реагировал на jitter снапшотов и вызывал
  откаты/телепорты;
- others больше не зависят от `m_ReceivedPreInput` (как immediate-режимы
  Best/Saiko/Delta), поэтому смещение применяется стабильно;
- others используют фиксированное `bcl_atom_input_others_amount`, без
  hook/freeze-состояний и без EMA — это устраняет скачки при смене хука;
- в рендере других Atom теперь идёт через `GetFastInputPos(i)`, как Best,
  а не через `ApplyToRenderedPos`.

Release-сборка после правки пересобрана успешно.

## Что осталось

1. In-game сценарии #1–#16 из `docs/05-testing-and-validation.md`.
2. Регресс остальных 9 режимов + Off, dummy/spectate/pause/practice/смена карты.
3. Проверка `m_ReceivedPreInput == false` и debug-вывода в реальной игре.
4. Проверить вёрстку UI при разных масштабах; проверить `fast_practice.cpp`.
5. `.clang-tidy` / предупреждения MSVC (сборка Debug прошла без новых ошибок,
   но отдельный прогон tidy не делался).
6. Модульные тесты `AtomMath` (если команда проекта одобрит; пока не добавлены).

## Git

Изменены: `CMakeLists.txt`, `config.h`, `config_variables_bestclient-light.h`,
`client.cpp`, `gameclient.h/.cpp`, `controls.cpp`, `menus_bestclient-light.cpp`,
`settings_search_catalog.inl`, оба файла локализации.
Добавлены (untracked): `atom_input.h`, `atom_input.cpp`. Коммит не создавался.
Примечание: `git` предупреждает о переводе LF→CRLF в файлах локализации —
это ожидаемое поведение настроек autocrlf, содержимое корректно.

## B2. Адаптивный PredictionMargin — реализовано (`6a5399f`, 2026-12-24)

- Опция `bcl_net_adaptive_margin` (default `0`) в `config_variables_bestclient-light.h`.
- `CClient::PredictionMargin()` возвращает адаптивное значение только при включённой опции; иначе прежняя формула (`SyncWeaponInput ? cl_prediction_margin : 10`).
- `CClient::UpdateAdaptiveMargin()` (в конце `Update()`): пинг из `IGameClient::LocalLatency()` (`m_Snap.m_pLocalInfo->m_Latency`), джиттер EMA 0.2, ресенды через `CNetConnection::m_NumResends` (счётчик в `ResendChunk`), окно 1 с + EMA 0.5. Цель = max(9, ping/4) + jitter*0.75 + min(resendRate*2, 30), clamp 9..300; пересчёт раз в 500 мс. Сброс в `OnEnterGame` и вне ONLINE.
- `bcl_net_stats`: добавлены `resend pkt/s`, `ping`, `prediction_margin` с пометкой `(adaptive)`.
- UI: чекбокс «Adaptive margin» (ru «Адаптивный запас», zh «自适应边距»), каталог поиска, `InputsFooterLines` +1.
- Сборка/установка: Debug+Release 06:5x; D: 07:00, SHA256 `44B2787504D44344972DB839EF485C9830E47A0C7E73BCEE89CD93A75447A5C8` (7947264 B), новые бэкапы не создавались.

## B3. Пул CSnapshotStorage — реализовано (`a98d3e2`, 2026-12-24)

- В `CSnapshotStorage::CHolder` добавлены `m_SnapCapacity`/`m_AltSnapCapacity`, в `CSnapshotStorage` — free-list `m_pFree`.
- `Add()` берёт холдер из `m_pFree` (или malloc при пустом пуле) и переаллоцирует буфер только если его ёмкость меньше нужного размера; `mem_copy` остаётся.
- `PurgeAll()`/`PurgeUntil()` не освобождают память, а возвращают холдеры в пул; `FreePool()` (вызывается из деструктора) освобождает все буферы и холдеры.
- `AltDataSize == 0` оставляет буфер в холдере, `Get()` отдаёт `ppAltData = nullptr` как раньше.
- Debug+Release собраны, форматирование чистое. Установка в D: отложена — на момент коммита запущен `DDNet.exe` (PID 20104).

## A6. Per-frame аллокации (часть 1) — реализовано (`0b05df5`, 2026-12-24)

- `RenderNamePlatePreview` (`nameplates.cpp:1229`) создавал `CNamePlate` на стеке каждый кадр → `make_unique` ~13 частей + `std::vector` (99, 853) и `delete` в конце.
- Теперь `CNamePlatesData::m_aPreviewNamePlates[2]` (по Dummy), `Update()` в рендере, сброс в `ResetNamePlates()` (вызывается в т.ч. из `OnWindowResize`). `Init()` не дублирует части после сброса (`m_vpParts` уже заполнен).
- `InputsFieldLines` (`menus_bestclient-light.cpp:2120-2134`) — просто float-арифметика раскладки, аллокаций нет; оставлено как есть.
- Debug+Release собраны, форматирование чистое. Установка в D: ждёт закрытия игры (PID 20104).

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
