# Инструменти и настройка

Проверено на 26.12.2026, след загадка 4. Версиите на програмите са сверени с компютъра същия ден.

Репо: https://github.com/BorisVelinov/escape-room, клон `main`. Работи се направо в него. Всички команди се пускат от корена на репото.

## Компютър
| | Има | Препоръка на Epic за 5.9 |
|---|---|---|
| Windows | 11 Pro, 64-bit | Windows 11 |
| Процесор | Ryzen 9 7945HX, 16 ядра | 4 ядра, 2.5 GHz |
| RAM | 32 GB | 32 GB |
| Видеокарта | RTX 4060 Laptop, 8 GB, драйвер 621.40 | 8 GB или повече, DirectX 12 |
| Свободно място | около 424 GB | |
| Екран | 3840x2160, 60 Hz, мащаб 300% | |

Видеопаметта е точно на препоръката. Текстурите трябва да се пазят в разумен размер.

## Инсталирано
| Инструмент | Версия | Път |
|---|---|---|
| Git | 2.56.1 | `C:\Program Files\Git` |
| Git LFS | 3.8.1 | идва с Git |
| GitHub CLI | 2.103.3 | команда `gh` |
| Visual Studio Community 2026 | 18.13.2 | `C:\Program Files\Microsoft Visual Studio\18\Community` |
| MSVC | 14.50.35717 (за Unreal), 14.52.37025 | във Visual Studio |
| Windows SDK | 10.0.26100.0 | `C:\Program Files (x86)\Windows Kits\10` |
| Epic Games Launcher (Legacy) | 20.3.13 | `C:\Program Files\Epic Games\Launcher` |
| Unreal Engine | 5.9.0 | `C:\Program Files\Epic Games\UE_5.9` |
| Unreal MCP | 1.0, експериментален | плъгин в Unreal Engine 5.9 |
| Blender | 5.3.1 | `C:\Program Files\Blender Foundation\Blender 5.3` |
| MCP for Blender | пакет `mcp-for-blender` 2.7.0 (бивш `blender-mcp`), добавка 2.11 | `%APPDATA%\Blender Foundation\Blender\5.3\scripts\addons\blender_mcp.py` |
| uv | 0.14.0 | `%LOCALAPPDATA%\Microsoft\WinGet\Packages\astral-sh.uv_Microsoft.Winget.Source_8wekyb3d8bbwe` |
| GIMP | 3.2.8 | `%LOCALAPPDATA%\Programs\GIMP 3` |
| Audacity | 4.0.2 | `C:\Program Files\Audacity 4\bin\Audacity4.exe` |
| Python | 3.12.10 | от Microsoft Store, команда `python` |
| Piper (`piper-tts`) | 1.9.2 | не е инсталиран: `uv run --with piper-tts` го тегли сам |
| Глас за Piper | `bg_BG-dimitar-medium` | `Nerey/SourceAssets/Downloads/voice`, сваля го `fetch_assets.py` |

Visual Studio Community 2022 (17.12.4) е било на компютъра отпреди. Не се ползва за Unreal: версията му е по-стара от нужната 17.14 и няма C++.

Компоненти на Visual Studio 2026: Game development with C++, Desktop development with C++, .NET desktop, .NET MAUI, C++ profiling tools, C++ AddressSanitizer, Windows 11 SDK 26100, Unreal Engine installer, Visual Studio Tools for Unreal Engine, MSVC 14.50 LTSC.

Части на Unreal Engine: енджин, шаблони, изходен код. Без Starter Content, мобилни платформи, Linux и debug символи.

.NET SDK: 9.0.102 и 11.0.101. Unreal ползва собствен .NET 10, който идва с него.

## Какво е проверено
| Инструмент | Проверка |
|---|---|
| Git, Git LFS | commit и push минават; деветте типа файлове са настроени за LFS |
| Visual Studio 2026 | компилира и пусна малка C++ програма с MSVC 14.50 |
| Unreal Engine | тръгва от команден ред и приема инсталирания Windows SDK (`PlatformValidate: Win64 VALID`) |
| Blender MCP | прочете сцената от отворен Blender; след рестарта Claude Code вижда инструментите му |
| GIMP, uv | отговарят на команда |
| Audacity | отваря се |

Unreal Editor се отваря, C++ проектът се компилира и Unreal MCP отговаря.

Етап 1:
| Какво | Проверка |
|---|---|
| Бързи тестове | 5 от 5 минават |
| Цялата игра | автоматичният играч я минава в редактора и в билд Development |
| Билд Shipping | тръгва на цял екран, проверен е само до началото на играта |
| Звук | записан от играта: всичко се чува, без претоварване. Не е слушан от човек |
| Не е проверено | игра от човек, друг компютър, цели 60 минути, бутоните „Продължи“ и „Изход“ |

Загадка 2:
| Какво | Проверка |
|---|---|
| Бързи тестове | 7 от 7 минават |
| Шкафове | всички се отварят, всеки предмет се стига с ръка, нищо не влиза в друго (`check_layout.py`) |
| Цялата игра | автоматичният играч минава двете загадки от събуждането до края, в редактора и в билд Development |
| Скорост | 91 FPS средно, 74 за най-бавния 1%, на 1920x1080 без ограничение. Мерено в последния билд Development, без друга пусната игра |
| Билд Shipping | тръгва на цял екран, проверен е само до началото. От същия код е като тествания Development |
| Бъгът горе на екрана при въртене | авторът потвърди, че е изчезнал |
| Звук | записан от двете загадки, без претоварване. Не е слушан от човек |
| Игра от човек | авторът е играл и даде бележки. Не е ясно дали е минал всичко докрай и за колко време |
| Не е проверено | друг компютър, цели 60 минути |

Загадка 3:
| Какво | Проверка |
|---|---|
| Бързи тестове | 9 от 9 минават |
| Цялата игра | автоматичният играч минава трите загадки в билд Development с А-Б-А-Б; само загадка 3 през Unreal и с А-Б-Б-А |
| Врати и предмети | `check_layout.py`: 0 проблема; всички шкафове се отварят |
| Скорост в билда, 1920x1080 | цялата игра 84 FPS средно, 64 за най-бавния 1%; коридорът с пара 70 и 63 |
| Звук | записан: съскането е с около 8 dB по-силно от отворената врата, а след решението пада с около 20 dB. Без претоварване. Не е слушан от човек |
| Билд Shipping | тръгва нормално при много поредни пускания, проверен е само до началото. От същия код е като тествания Development |
| Не е проверено | игра от човек, друг компютър, цели 60 минути |

Загадка 4:
| Какво | Проверка |
|---|---|
| Бързи тестове | 13 от 13 минават |
| Цялата игра | автоматичният играч минава четирите загадки в билд Development, от събуждането до края. Кода 725 прочита от лампичката и таблицата |
| Врати и предмети | `check_layout.py`: 0 проблема; всички шкафове се отварят. Проверено преди последните дребни поправки (копчето на филтъра и звукът), след тях не е пускано пак |
| Скорост в билда, 1920x1080 | цялата игра 90 FPS средно, 64 за най-бавния 1%; коридорът с пара 70 и 62; радиорубката 99 и 90. Мерено в последния билд |
| Звук | записан: на позиция 4 тонът е с около 15 dB над фона, на 1 се чува само шум. Без претоварване |
| Гласът | авторът не го чу в първия билд. Поправено: сега е с около 14 dB над останалия звук на всяка позиция. Програма за разпознаване на реч позна почти всички думи. Новият звук още не е потвърден от човек |
| Билд Shipping | последният тръгна 2 от 2 пъти, проверен е само до началото. От същия код е като тествания Development |
| Игра от човек | авторът стигна до магнетофона в първия билд и даде бележки. За новия билд още не е казал |
| Не е проверено | друг компютър, цели 60 минути |

Нова подредба (етап 1 от голямата поправка, 26.12.2026):
| Какво | Проверка |
|---|---|
| Бързи тестове | 13 от 13 минават |
| Цялата игра | автоматичният играч минава в билд Development от събуждането до вратата на реактора, качва и слиза по стълбището |
| Врати и предмети | `check_layout.py`: 0 проблема; всички шкафове се отварят и предметите се стигат |
| Скорост в билда, 1920x1080 | цялата игра 91 FPS средно, 66 за най-бавния 1%; коридорът с пара 69 и 63; проходът и ракетният отсек 103 и 88 |
| Билд Shipping | не е правен наново: още е отпреди подредбата. Новото ниво се пуска с `Play.bat` |
| Не е проверено | игра от човек |

История и ред (етап 2 от голямата поправка, 26.12.2026):
| Какво | Проверка |
|---|---|
| Бързи тестове | 15 от 15 минават, с нови за реда на отключване и трите края |
| Интро | `Nerey.Intro`: всички текстове излизат, 46 секунди, таймерът не тръгва преди събуждането |
| Цялата игра | минава в билд Development. В едно от минаванията падна проверката „Погледът се връща прав“, в следващото мина с точно 0 градуса. Вероятно истинската мишка е била мръдната, не е доказано |
| Врати | спират пред играча и после се затварят докрай; ако излезе от нивото, се връща |
| Врати и предмети | `check_layout.py`: 0 проблема; `Nerey.Cabinets` минава |
| Скорост в билда, 1920x1080 | цялата игра 92 FPS средно, 66 за най-бавния 1%; коридорът с пара 70 и 63; проходът и ракетният отсек 102 и 88 |
| Добър и горчив край | проверени са правилото и екраните. От игра още не се стигат: нужни са загадки 5 до 9 |
| Не е проверено | игра от човек, звукът на интрото не е слушан от човек, билд Shipping |

## Blender MCP
- Връзката с Claude Code е в `.mcp.json` в корена на репото.
- Телеметрията е изключена.
- Платените функции (Premium и генериране на модели с AI) не се ползват.
- За работа: отвори Blender, добавката сама пуска сървъра на порт 9876. После Claude Code вижда сървър `blender`.
- Ако Claude Code не намира `uvx`: затвори приложението напълно и го пусни пак.

## Unreal проект
Пускане на играта (най-новият билд, 26.12.2026, 02:46). Не иска Unreal:
```powershell
& "C:\Users\boris\Documents\GitHub\escape-room\Builds\Shipping\Windows\Nerey.exe"
```

| Папка | Какво е |
|---|---|
| `Builds/Shipping` | готовата игра |
| `Builds/Development` | същият код като най-новия, за автоматичните тестове |

Клавиши: W A S D ходене, мишка гледане, E ползване и четене, F фенер, Tab часовник, I инвентар, R чете избраната бележка, колелце избор на предмет, Esc пауза или затваряне.

За друг компютър се копира цялата папка `Windows` (около 870 MB).

Пускане на последния код без билд: `Play.bat` в корена, след компилиране. Затваряне: Esc > Изход.

| Къде | Какво |
|---|---|
| `Nerey/Config/DefaultGame.ini` | `GameDurationMinutes` (време за играта), `MaxRenderHeight` (таван на резолюцията) |
| `Nerey/Config/DefaultGameUserSettings.ini` | качество, VSync и ограничение на кадрите при първо пускане |
| `Nerey/Config/DefaultEngine.ini` | светлина, мъгла, памет за текстури |
| `Nerey/SourceAssets` | модели (FBX), табели, снимки, звуци и картинки за инвентара, от които се прави съдържанието |
| `Nerey/Tools/models/cabinets.py` | всички шкафове, чекмеджета и предмети за объркване |
| `Nerey/Tools/models/steam.py`, `steam_signs.py`, `steam_layout.py` | коридорът с пара: модели, табели, скала, капки, облаче пара |
| `Nerey/Tools/models/radio.py`, `radio_signs.py`, `radio_layout.py` | радиорубката: апарати, мебели, надписи |
| `Nerey/Tools/models/passage.py`, `passage_signs.py`, `passage_layout.py` | стълбището, тамбурът, обходният проход, ракетният отсек, табелите на отсеците |
| `Nerey/Tools/models/story.py` | дихателният апарат, помощник-капитанът, люковете |
| `Nerey/Tools/make_layout.py` | схемите в docs/layout и проверка дали всичко се побира в корпуса |
| `Nerey/Tools/make_voice.py` | гласът на капитана |
| `Nerey/Tools/check_launch.py` | пуска готовата игра много пъти и брои замръзванията |
| `Nerey/Saved/layout.json` | къде е всичко в нивото, за `check_layout.py` |
| `Nerey/SourceAssets/Downloads` | свалените CC0 файлове, не са в Git |
| `Nerey/Saved` | снимки, логове и звукозапис от тестовете, не е в Git |

### Бързо стигане до загадка 4
За проба на радиорубката, без да се решава всичко преди нея:
1. Бушони 20, 35 и 45, после лоста.
2. Сейф 1409, вземи картата за достъп.
3. Вентили А, Б, А, Б (или А, Б, Б, А).
4. Лентата е в средното чекмедже на бюрото в радиорубката. Филтърът е ясен на 4. Кодът за ЦЕРБЕР е 725.

### Как се настройва магнетофонът
| Какво | Стойност | Къде |
|---|---|---|
| Ритъм на морза | точка 0.25 сек, тире 0.75, между знаците 0.25, между цифрите 2, преди повторение 4 | `Source/Nerey/Puzzles/MorseCode.h` |
| Филтър | позиция 4 е ясна, 3 и 5 са наполовина, на 2 почти не се чува, на 1 е само шум | `FTapeFilter::GetClarity` в `MorseCode.cpp` |
| Сила на гласа | `VoiceVolume` 2.2 | `Source/Nerey/Puzzles/TapeRecorder.cpp` |
| Шум, докато капитанът говори | `SpeechNoiseShare` 0.15 | `TapeRecorder.cpp` |
| Тиха аларма в стаята | `QuietRange` и `QuietShare` 0.3 | `World/AlarmSpeaker`, мястото е в `build_prototype.py` |
| Блокиране при грешен код | `ErrorTime` 5 сек | `CerberusTerminal.cpp` |

Капитанът говори само в началото на записа, после върви морзовият код и се повтаря.

Компилиране (при затворен редактор):
```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" NereyEditor Win64 Development -Project="$PWD\Nerey\Nerey.uproject" -WaitMutex
```

Бързи тестове (комбинации, табло, сейф, врата с карта, налягане и вентили, морзов ритъм, филтър, магнетофон, терминал, инвентар, таймер, загуба):
```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\Nerey\Nerey.uproject" -ExecCmds="Automation RunTests Nerey.Puzzle1+Nerey.Puzzle2+Nerey.Puzzle3+Nerey.Puzzle4+Nerey.Systems+Nerey.Game+Nerey.Story" -TestExit="Automation Test Queue Empty" -unattended -nullrhi -nosound -log
```

Автоматично минаване на цялата игра, снимките са в `Nerey/Saved/Screenshots/Playthrough`:
```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\Nerey\Nerey.uproject" -game -windowed -ResX=1920 -ResY=1080 -unattended -ExecCmds="Automation RunTests Nerey.Playthrough" -TestExit="Automation Test Queue Empty" -log
```

Другите тестове се пускат със същата команда, като се смени името:
| Тест | Какво прави | Снимки в `Nerey/Saved/Screenshots` |
|---|---|---|
| `Nerey.Cabinets` | отваря всички шкафове и проверява, че всеки предмет се стига | `Cabinets` |
| `Nerey.Steam` | само загадка 3, решена с А-Б-Б-А (цялата игра я решава с А-Б-А-Б) | `Playthrough` |
| `Nerey.Radio` | загадка 4 и пътят до края на прототипа. Чете кода по лампичката и таблицата | `Playthrough` |
| `Nerey.Bypass` | само тамбурът, обходният проход и ракетният отсек, около 1 минута | `Playthrough` |
| `Nerey.Intro` | цялото интро без прескачане, трите края, важните предмети. Звукът е в `Intro.wav` | `Playthrough` |
| `Nerey.Watch` | ръката с часовника на различна светлина | `Watch` |
| `Nerey.Turn` | поредни кадри при въртене на камерата | `Turn` |
| `Nerey.Icons` | предметите за инвентара | `Icons` |

Снимки на отсека от избрани места, без ток и с ток, в `Nerey/Saved/Screenshots/Photo`: същата команда с `Nerey.Photo` вместо `Nerey.Playthrough`. С `-PhotoOnly=_steam_` снима само местата с това в името и само с ток.

Звукът от `Nerey.Radio` е в `Nerey/Saved/BouncedWavFiles/Radio.wav`.

Коя част от кадъра колко време отнема в парата: `-ProfileSteam` към теста `Nerey.Steam`, с `r.ProfileGPU.ShowUI 0, ` пред `Automation RunTests`. Таблицата излиза в лога.

Докато се минава играта, звукът се записва в `Nerey/Saved/BouncedWavFiles/Playthrough.wav`. За проверка на цял екран: `-fullscreen` вместо `-windowed -ResX=1920 -ResY=1080`.

### Скорост (RTX 4060 Laptop, без ограничение на кадрите)
| Екран | Средно | Най-бавният 1% |
|---|---|---|
| 1920x1080, двете загадки | 91 FPS | 74 FPS |
| 1920x1080, трите загадки | 84 FPS | 64 FPS |
| 1920x1080, четирите загадки (последен билд) | 90 FPS | 64 FPS |
| 1920x1080, само радиорубката | 99 FPS | 90 FPS |
| 1920x1080, само коридорът с пара | 70 FPS | 62 FPS |
| 1920x1080, само загадка 1 (стар билд) | 108 FPS | 90 FPS |
| 3840x2160, таван 1200 реда (стар билд) | 78 FPS | 78 FPS |

Мерено с автоматичното минаване. Цялата игра и коридорът излизат в лога отделно (`Playthrough FPS` и `Steam corridor FPS`). Мери само в билд Development и без друга пусната игра: през Unreal е малко по-бавно. Коридорът е най-тежкото място и запасът над 60 е малък, затова след всяка промяна там мери пак. В играта VSync е включен, затова кадрите са колкото херца на екрана. За мерене: `r.VSync 0`.

### Windows билд
Играта излиза в `Builds/Shipping/Windows`. Папката `Builds` не влиза в Git.
```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="$PWD\Nerey\Nerey.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -prereqs -archive -archivedirectory="$PWD\Builds\Shipping"
```
Играта трябва да е затворена, иначе файловете са заключени и билдът чака безкрайно. За друга папка смени `-archivedirectory`.

С `-clientconfig=Development` и `-archivedirectory="$PWD\Builds\Development"` излиза билд, в който работят и автоматичните тестове. Така се проверява играта извън редактора:
```powershell
& "$PWD\Builds\Development\Windows\Nerey.exe" -windowed -ResX=1920 -ResY=1080 -unattended -ExecCmds="Automation RunTests Nerey.Playthrough+Nerey.Cabinets" -TestExit="Automation Test Queue Empty" -log
```
Снимките и логът са в `Builds/Development/Windows/Nerey/Saved`.

Колко отнема, ако е променено малко: един билд около 1 минута, цялата игра с автоматичния играч около 3 минути, само загадка 3 около 1 минута.

Проверка дали готовата игра тръгва всеки път (отваря я и я затваря сама 16 пъти, около 2 минути):
```powershell
python Nerey\Tools\check_launch.py Builds\Shipping\Windows\Nerey\Binaries\Win64\Nerey-Win64-Shipping.exe 16
```

За да пробваш настройка на Unreal в билд Development, без нов билд: `-dpcvars=име=стойност`. В Shipping не е проверено дали работи.

### Модели, текстури и звуци
Пускат се от корена, при затворен редактор и само ако нещо в тях се променя.
```powershell
python Nerey\Tools\fetch_assets.py
```
```powershell
uv run --with soundfile --with numpy --with scipy python Nerey\Tools\make_sounds.py
```
```powershell
uv run --with pillow --with numpy python Nerey\Tools\models\signs.py "C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
```
```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -P Nerey\Tools\models\cake_photo.py
```
```powershell
uv run --with pillow --with numpy python Nerey\Tools\models\cabin_signs.py "C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
```
```powershell
uv run --with pillow --with numpy --with scipy python Nerey\Tools\models\steam_signs.py "C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
```
```powershell
uv run --with pillow --with numpy python Nerey\Tools\models\radio_signs.py "C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
```
```powershell
uv run --with pillow --with numpy python Nerey\Tools\models\passage_signs.py "C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
```
```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -P Nerey\Tools\models\make_models.py
```
```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\Nerey\Nerey.uproject" -run=pythonscript -script="$PWD\Nerey\Tools\build_prototype.py" -unattended -AllowCommandletRendering
```

Ръката с часовника е отделно (около 45 секунди):
```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -P Nerey\Tools\models\make_arm.py
```

След всяко местене на мебел, врата или предмет трябва да пише „0 проблема“. Шестте „бележки“ са уплътнения и закопчалки, които така и трябва да допират.

Проверка дали врати, капаци, чекмеджета и предмети влизат едни в други (чете нивото от последната стъпка `level`):
```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -P Nerey\Tools\check_layout.py
```

Гласът на капитана (Piper, около 10 секунди):
```powershell
uv run --with piper-tts --with soundfile --with numpy --with scipy python Nerey\Tools\make_voice.py
```
За истински запис: сложи двата файла върху `Nerey/SourceAssets/Audio/S_Captain_1.wav` („ЦЕРБЕР слуша гласовете ни.“) и `S_Captain_2.wav` („Затова ще го кажа на стария език.“), после пусни `build_prototype.py` с `$env:NEREY_STEPS = "sounds"` и `$env:NEREY_ONLY = "^S_Captain"`. Субтитрите и началото на морзовия код сами се нагаждат по дължината. След това не пускай `make_voice.py`: той ги презаписва.

Нов предмет в инвентара има нужда от картинка: `build_prototype.py` със стъпка `items`, после играта с теста `Nerey.Icons`, после командата долу и пак `build_prototype.py` със стъпки `icons,items`.
```powershell
uv run --with pillow --with numpy python Nerey\Tools\make_icons.py
```

Само част от етапите: преди последната команда задай `$env:NEREY_STEPS = "items,ui,blueprints,level"`. След `ui` винаги пускай и `blueprints`. Етап `steam_materials` прави само материалите на коридора с пара, а `radio_materials` тези на радиорубката. `passage_materials` е за табелите на отсеците. Само някои ресурси: `$env:NEREY_ONLY = "^SM_Cabin"` (за textures, models и sounds), а в Blender: `-- --only "Cabin"`. Етапите `sounds` и `blueprints` презаписват и файлове, които не си променял: преди commit ги върни с Git, за да не расте LFS.

За скорост без ограничение: `t.MaxFPS 0, ` пред `Automation RunTests`.

Компилаторът е закован на MSVC 14.50 в `Nerey/Source/*.Target.cs`. В редактора Esc спира Play, затова паузата се пробва с `Play.bat`.

## Unreal MCP
Настроен е: плъгините са включени в `Nerey.uproject`, сървърът тръгва сам с редактора, а записът `unreal-mcp` е в `.mcp.json` в корена.
Claude Code вече чете записа, но се свързва само при отворен редактор. Иначе пише `ECONNREFUSED`: нормално е и не пречи.

1. Отвори `Nerey/Nerey.uproject` и изчакай да зареди.
2. Рестартирай Claude Code и одобри сървъра `unreal-mcp`, ако попита.

Адресът е `http://127.0.0.1:8000/mcp`. Проверено с пряка връзка: създаден, намерен и изтрит куб в редактора.

Сървърът няма парола и приема връзки само от същия компютър. Не го отваряй към мрежата.

Документация: https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor

## Оставащи стъпки
- [x] Unreal C++ проектът се компилира с MSVC 14.50.
- [x] Unreal MCP отговаря и работи в редактора.
- [x] Windows билд, който тръгва без редактора.
- [ ] Claude Code да се свърже с `unreal-mcp` при отворен редактор. Не пречи на работата.
- [x] Загадка 2, истинска ръка, инвентар с картинки, отварящи се шкафове.
- [x] Бъгът при въртене на камерата, потвърдено от автора.
- [x] Новият билд е на мястото на стария, скоростта е измерена.
- [x] Загадка 3 е готова и е в билда.
- [ ] Авторът да каже за загадки 1 и 2: куфара, шкафовете, часовника, силата на звуците, трудността.
- [ ] Авторът да каже за загадка 3: съскането, гъстотата на парата, тресенето, четливостта на манометъра, трудността.
- [ ] Билдът да се пробва на друг компютър.
- [ ] Цели 60 минути игра без прекъсване.
- [ ] По желание: коренът на замръзването след насилствено прекъсване (виж „Известни проблеми“).
- [x] Загадка 4, етап А: с прости форми.
- [x] Загадка 4, етап Б: вид, звук, глас и билд.
- [x] Поправено след бележките на автора: гласът не се чуваше, а копчето на филтъра изглеждаше на 5, когато е на 4.
- [ ] Авторът пробва новия билд и казва за загадка 4: чува ли се капитанът, ясен ли е кодът на позиция 4, лампичката, трудността.
- [ ] Само ако авторът каже, че кодът още е труден: по-бавен код или знаците да се изписват на магнетофона. Това сменя дизайна и иска неговото „да“.
- [ ] При следваща промяна по нивото: пак `check_layout.py` и `Nerey.Cabinets`.
- [ ] Загадка 5: само след изрична задача.

## Известни проблеми
- **Бутоните Install Engine и + в Epic Launcher не реагират:** познат проблем. Помогна пълно затваряне и ново пускане на Launcher-а.
- **Epic Launcher предлага нова версия (Upgrade Now):** ползваме Legacy, защото новата е Preview. Не я обновявай, докато се тегли нещо. winget също може да показва грешно обновяване за Launcher-а.
- **MSVC 14.51 не се поддържа от Unreal 5.9** според Epic. Затова 14.50 трябва да остане инсталиран. Папката му е 14.50.35717, а самият компилатор е 19.50.35741.
- **Обновяването на Git спира с грешка, ако е отворен Git Bash** или друга програма, която го ползва. Затвори я и пробвай пак.
- **Билдът чака безкрайно накрая:** играта е отворена и `Nerey-Win64-Shipping.exe` държи файловете. Затвори я или прави билда в друга папка.
- **„Error saving“ при `build_prototype.py`:** в същото време върви тест или игра през Unreal и държи файла. Пусни сглобяването само.
- **Автоматичният тест спира на паузата или гледа накриво:** истинската мишка и клавиатура стигат до прозореца на теста. Не пипай, докато върви.
- **Героят се събужда в мрак, под пода:** предмет със сблъсък допира мястото на `Player_Start` и го избутва. Направи предмета само за гледане (`solid=False`) или го отдалечи. Проверява го тестът `Nerey.Intro`.
- **Играчът опира в празен отвор на врата:** моделът е голям и сблъсъкът му идва от опростеното копие на Nanite. Добави началото на името в `EXACT` в `build_prototype.py` и пусни стъпка `models`. В какво опира играчът, пише в лога на теста: `stopped at`.
- **Коридор с много лампи е бавен:** сенките са най-скъпи там, където лампите се застъпват. Намали `attenuation_radius` на лампите (виж `build_steam_hall`).
- **Парата е плътна сива стена:** твърде голяма плътност (последното число в `FSteamLook`). Валмата се виждат само докато не са напълно непрозрачни.
- **Надпис върху тръба се къса:** тръбата е с криви (`pipes_right`) и излиза през него. Дебелите тръби са прави.
- **Играта замръзва на черен екран при пускане:** случва се, ако предишното пускане е било прекъснато насилствено (Task Manager, kill). Процесорът и видеокартата стоят на 0%. Измерено: 5 от 16 след насилствено прекъсване, 0 от 36 след нормално затваряне. Същото беше и в билда преди загадка 3. Затвори замръзналата игра и я пусни пак. Проверка: `python Nerey\Tools\check_launch.py <път до истинския exe> 16`. Нишките на играта и видеокартата се чакат на първия кадър от нивото, а коренът не е намерен: в Unreal или в драйвера. Не помогнаха `D3D12.ResidencyManagement=0`, `r.D3D12.PresentOnSubmissionThread=1`, `r.RDG.AsyncCompute=0`, `r.LocalFogVolume=0`, `r.AllowOcclusionQueries=0`, `r.FinishCurrentFrame=-1` и `-novsync`.
- **Тест в билда не свършва:** виж горното замръзване. Прекъсни само своя процес и пусни пак. Не пускай две игри наведнъж.
- **Тестът `Nerey.Cabinets` казва, че врата не е отворена:** тежката врата се отваря за 2.8 секунди. Тестът чака 3.4. При по-бавна врата удължи чакането.
- **`unreal-mcp` пише „could not start on port 8000“:** пуснати са два процеса на Unreal наведнъж. За тестовете не пречи.
- **Компилирането пише „Unable to find project file“:** командата не е пусната от корена на репото.
- **Капак или вратичка влиза в друг предмет:** пусни `check_layout.py`. При завъртян модел внимавай коя страна е дългата: при завъртане 86 градуса дължината на сандъка е по Y.
- **Предмет стърчи или потъва:** слагай го с `lay()` в `build_prototype.py`. Тя сама го полага върху повърхността.
- **Тънък предмет не се хваща с мерника:** `ItemPickup` има невидима зона `Grip`.
- **Картинка в инвентара е тъмна или прегоряла:** в теста `Nerey.Icons` яркостта е постоянна. Почти черен метал не се вижда и там, избери друг модел.
- **Poly Haven модел с „arm“ в името:** частта се бърка с вида на текстурата. Имената се четат от края (`library_textures`).
- **Python скрипт спира с `UnicodeEncodeError`:** конзолата не печата кирилица. Задай `$env:PYTHONUTF8 = "1"`.
- **Билдът пропуска папки с име `Tests`:** затова тестовете са в `Source/Nerey/Checks`.
- **Грешка C4459 само при билд:** Unreal обединява файловете и общо име като `Gravity` се сблъсква с негово. Давай на константите по-точни имена, например `SparkGravity`.
- **Размазан образ при мащаб на Windows над 100%:** оправено с `bAllowHighDPIInGameMode` в `DefaultEngine.ini`. С флаг `-unattended` трябва и `bAllowHighDpiWhenUnattended`, иначе тестовете мерят в по-ниска резолюция.
- **Материалът излиза сив или модел е ръбест в играта:** липсва разрешение (usage) за Nanite или Instanced Static Meshes. Задава се в `build_prototype.py`. В лога пише „missing usage flag“.
- **Прост куб излиза целият в ръжда:** няма цвят по върховете. Прави формите с `shapes.py`.
- **Релеф на тухли по табелите:** `DefaultNormal` на Unreal не е плоска. Ползвай `BaseFlattenNormalMap`.
- **Текст върху хоризонтална плоскост е огледален:** при лице нагоре осите трябва да са a = Y, b = X (виж `cabin.py`).
- **Звукозаписът от теста е празен:** прозорецът на играта не е на фокус. Пусни с `-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0`.
- **Светла ивица по ръба при въртене на камерата:** мъглата помни предишните кадри. Затова `r.VolumetricFog.TemporalReprojection=0` в `DefaultEngine.ini`. Проверява се с теста `Nerey.Turn`.
- **Образът се къса хоризонтално при въртене:** VSync е изключен. Включва се в `DefaultGameUserSettings.ini`. На снимка не се вижда.
- **SizeBox не спазва размера:** от Python свойството `width_override` не стига, трябва функцията `set_width_override`.
- **Кожата прегаря:** Subsurface Profile пропуска светлина през ръката, защото тя не хвърля сянка. Затова `M_Skin` е Preintegrated Skin.
- **Димът с материал Volume върху куб** се рисуваше гъст, каквото и число да се зададе. Вместо него има равномерна мъгла и облачета (`SmokeComponent`).
- **Табела трепти:** картинката е твърде близо до плочката. Нужни са поне 0.1 см.
- **Филтър на звук не действа:** `SetLowPassFilterEnabled` работи само върху вече пуснат звук, не в конструктора.
- **archive.org връща грешка 500:** временно е. `fetch_assets.py` пробва сам още няколко пъти.
- **`build_prototype.py` пише „A required widget binding was not found“:** ново поле в C++ клас на интерфейса, а старият Widget още го няма. Етап `ui` го прави наново и грешката изчезва при следващото пускане.
- **RunUAT от скрипт спира с `BUILD FAILED` за секунди:** PowerShell не замества променлива в `-clientconfig=$c`. Напиши стойността направо или сложи кавички: `"-clientconfig=$c"`.
- **Светъл отблясък или прегоряла ръка само в пълното минаване:** фенерът е включен. Късият тест `Nerey.Radio` е без фенер, затова гледай снимките и от `Nerey.Playthrough`.
- **Гласът на капитана не се чува:** шумът на лентата го закриваше с около 10 dB, а репликите са само в началото. Сега шумът отстъпва, докато той говори. При нова жалба първо измери `Radio.wav`, после променяй.
- **Копчето на филтъра сочи грешна цифра:** високо копче, гледано отгоре, изглежда изместено. Затова е ниско и със стрелка до чертичките (`recorder_parts` в `radio.py`).
- **Малка част от апарат се хваща отделно с мерника:** тя има свой сблъсък. Махни го, както е при `KnobPointer`.
- **`check_launch.py` не намира играта:** подай пътя с `\`, не с `/`.
- **PowerShell пише „The ampersand (&) character is not allowed“:** преди `&` има случайна буква, често от кирилската клавиатура. Изтрий я и пусни пак.
- **Poly Haven къса връзката при сваляне:** `fetch_assets.py` пробва сам още няколко пъти.
- **Картинката на фенера се появява след `make_icons.py`:** той не влиза в инвентара. Изтрий `T_Icon_Flashlight` преди commit.
- **В лога на билда пише „Failed to load VtuneApi.dll“ и подобни:** нормално е, това са инструменти за измерване, които ги няма.
- **Windows може да предупреди за непознато приложение:** билдът няма цифров подпис.
- **Claude Code и AppData:** приложението може да вижда свое копие на нови папки в `%APPDATA%` и `%LOCALAPPDATA%`. Заради това `uv` даде грешка „Missing expected target directory“. Команди, които създават файлове там, се пускат от истински терминал.
