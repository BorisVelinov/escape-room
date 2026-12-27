# Инструменти и настройка

Обновено на 28.12.2026, след загадка 6. Пак са сверени Unreal, Visual Studio, MSVC, Blender, GIMP, Audacity, Git, Git LFS, GitHub CLI, Python, uv и драйверът: без промяна. За загадка 6 не е сваляно и инсталирано нищо. Другите версии са от по-рано.

Репо: https://github.com/BorisVelinov/escape-room, клон `main`. Работи се направо в него. Всички команди се пускат от корена на репото.

## Компютър
| | Има | Препоръка на Epic за 5.9 |
|---|---|---|
| Windows | 11 Pro, 64-bit | Windows 11 |
| Процесор | Ryzen 9 7945HX, 16 ядра | 4 ядра, 2.5 GHz |
| RAM | 32 GB | 32 GB |
| Видеокарта | RTX 4060 Laptop, 8 GB, драйвер 621.40 | 8 GB или повече, DirectX 12 |
| Свободно място | около 400 GB | |
| Екран | 3840x2160, 60 Hz, мащаб 300% | |

Видеопаметта е точно на препоръката. Текстурите трябва да се пазят в разумен размер.

## Инсталирано
| Инструмент | Версия | Път |
|---|---|---|
| Git | 2.56.1 | `C:\Program Files\Git` |
| Git LFS | 3.8.1 | идва с Git |
| GitHub CLI | 2.103.3 | команда `gh`, без вход в профил; за commit и push не е нужен |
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
| Билд Shipping | направен е в етап 5 |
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

Общи системи (етап 3 от голямата поправка, 26.12.2026):
| Какво | Проверка |
|---|---|
| Бързи тестове | 20 от 20 минават, с нови за подсказките, алармата, намаленото мигане и връщането от запис |
| Меню, настройки, подсказки, записи | `Nerey.Menu` минава в билд Development: записи след загадки 1 до 4, връщане към по-стар запис от паузата и след загуба |
| Настройките | остават във файла; звук на 10% е измерен с 20 dB по-тих; мишката и субтитрите се сменят в играта |
| Цялата игра | `Nerey.Playthrough`, `Nerey.Intro` и `Nerey.Cabinets` минават в билд Development. След това е сменена само графиката на ниво „Ниска“ и са повторени `Nerey.Menu` и `Nerey.Steam` |
| Скорост на „Висока“, 1920x1080 | цялата игра 91 FPS средно, 65 за най-бавния 1%; коридорът с пара 69 и 62 |
| Коридорът с пара на другите нива | „Ниска“ 153 и 127, „Средна“ 104 и 91, „Най-висока“ 36 и 33. „Най-висока“ не държи 60 FPS на RTX 4060 |
| Пускане | едно замръзване на първия кадър при тестовете, после 0 от 8 с `check_launch.py` |
| Не е проверено | игра от човек, истински слаб компютър, лекарска оценка на намаленото мигане, билд Shipping |

Ръка, униформа и часовник (етап 4 от голямата поправка, 26.12.2026), през Unreal, без билд:
| Какво | Проверка |
|---|---|
| Снимки | червена светлина, ток, каюта, столова, фенер и пълен мрак, на „Висока“ и „Ниска“ графика |
| Стени и врати | ръката не минава през терминала, стената на прохода, вратата към парата и таблото, когато играчът е опрян в тях |
| Екранът | всички показани текстове се побират; в последните 10 минути е червен |
| Скорост с вдигната ръка, 1920x1080 | 98 FPS на „Висока“, 178 на „Ниска“, в столовата |
| Тестове | бързите са 20 от 20; `Nerey.Playthrough`, `Nerey.Menu` и `Nerey.Intro` минават |
| Скорост на цялата игра, през Unreal | 89 FPS средно, 64 за най-бавния 1%; коридорът с пара 68 и 61 |
| Авторът | прие ръката и часовника; билдът е направен в етап 5 |

Крайна проверка (етап 5 от голямата поправка, 26.12.2026):
| Какво | Проверка |
|---|---|
| Цялата игра | `Nerey.Playthrough` в билд Development: от предупреждението и менюто до вратата на реактора, после рестарт и загуба |
| Записи, подсказки, врати, краища, загадки 1 до 4 | `Nerey.Menu`, `Nerey.Intro`, `Nerey.Cabinets`, `Nerey.Watch`, `Nerey.Steam` и 20 бързи теста минават в билд Development |
| Добър и горчив край | правилото и екраните. От игра не се стигат, докато няма загадки 5 до 9 |
| Скорост на „Висока“, 1920x1080 | цялата игра 90 FPS средно, 64 за най-бавния 1%; коридорът с пара 68 и 60; радиорубката 96 и 85; проходът и ракетният отсек 100 и 86; с вдигната ръка 96 |
| Билд Shipping | `check_shipping.py`: предупреждение, меню, интро, събуждане, часовник, ходене, пауза. `check_launch.py`: 0 замръзвания от 8 |
| Загадките в Shipping | на 27.12.2026, 00:10 до 00:14, загадки 1 до 4 са решени в готовата игра, пусната от терминала на автора: 59, 41, 27 и 18 секунди, без подсказки. Има четири записа и `PuzzleTimes.csv`, играта е затворена нормално |
| Не е проверено | мнението на автора, трудността (по времената решенията вероятно са били познати), друг компютър, цели 60 минути, връщане от запис в Shipping (в Development минава) |

Загадка 5, етап А (27.12.2026), през Unreal, без билд:
| Какво | Проверка |
|---|---|
| Бързи тестове | 23 от 23, вкл. всички 216 комбинации: само А4 Б4 В3 преди отказа и само А4 Б4 В5 след него |
| Броене, пауза, нулиране, прегряване, запис, решетка | `Nerey.Puzzle5`, `Nerey.Reactor` и `Nerey.Menu` |
| Цялата игра | `Nerey.Playthrough` от менюто до ракетния пулт, после рестарт и загуба: 92 FPS средно, 66 за най-бавния 1%; коридорът с пара 70 и 62 |
| Загадки 1 до 4 | `Nerey.Cabinets`, `Nerey.Intro`, `Nerey.Steam`, `Nerey.Watch`, `Nerey.Radio` и `Nerey.Bypass` минават |
| Врати и предмети | `check_layout.py`: 0 проблема |
| Скорост, 1920x1080, „Висока“ | реакторът 98 FPS средно, 81 за най-бавния 1% |
| Не е проверено | игра от човек, билд (той е в етап Б), звукът: засега е от другите загадки |

Загадка 5, етап Б (27.12.2026), в билд Development, извън редактора:
| Какво | Проверка |
|---|---|
| Бързи тестове | 23 от 23, през Unreal |
| Цялата игра | `Nerey.Playthrough` от предупреждението и менюто до ракетния пулт, после рестарт и загуба |
| Другите тестове | `Nerey.Menu`, `Nerey.Cabinets`, `Nerey.Intro`, `Nerey.Steam`, `Nerey.Watch`, `Nerey.Radio`, `Nerey.Bypass`, `Nerey.Reactor` минават |
| Ръката | тестът проверява, че стиска дръжката, преди лостът да тръгне, и че не минава през пулта и стените |
| Врати и предмети | `check_layout.py`: 0 проблема |
| Скорост на „Висока“, 1920x1080 | цялата игра 90 FPS средно, 66 за най-бавния 1%; реакторът 85 и 79; проходът и ракетният отсек 99 и 84; коридорът с пара 69 и 62 |
| Звук | записан, без претоварване: бръмченето расте с около 6 dB с мощността, връщането на тока е с още 7 dB по-силно. Не е слушан от човек |
| Билд Shipping | `check_shipping.py`: предупреждение, меню, интро, събуждане, часовник, ходене, пауза. `check_launch.py`: 0 замръзвания от 8 |
| Загадка 5 в Shipping | на 27.12.2026, 02:24, е решена в готовата игра на компютъра на автора, заедно с 1 до 4, без подсказки: 6 мин 38 сек за нея с пътя дотам (`PuzzleTimes.csv`). Билдът е този от 02:01, с кода 725 за вратата |
| Не е проверено | мнението на автора, друг компютър, цели 60 минути |

Вратата на реактора (27.12.2026), в билд Development, извън редактора:
| Какво | Проверка |
|---|---|
| Бързи тестове | 24 от 24. Новият `Nerey.Puzzle5.Lock`: цифрите от лентата, набрани на телефона, дават думата на таблото; без карта не работи; смяна на лентите; запис |
| Цялата игра | `Nerey.Playthrough` 90 FPS средно, 66 за най-бавния 1%; минават и `Menu`, `Cabinets`, `Intro`, `Steam`, `Watch`, `Radio`, `Reactor`. След това е сменен само размерът на снимката на телефона и са повторени `Nerey.Radio` и новият билд |
| Втората лента | гласът е с около 14 dB над шума, колкото на първата |
| Билд Shipping | `check_shipping.py` минава, `check_launch.py`: 0 замръзвания от 8. Старите записи не могат да се заредят: има нови предмети |
| Игра в Shipping | на 27.12.2026, 11:44 до 11:49, загадки 1 до 4 са решени в новия билд. Авторът потвърди, че е минал и през новата врата |
| Не е проверено | разбира ли шифъра човек, който не го знае; мнението на автора за новите реплики |

Телефонът в ръката (27.12.2026), в билд Development, извън редактора:
| Какво | Проверка |
|---|---|
| Бързи тестове | 25 от 25, през Unreal. Новият е `Nerey.Systems.HeldItem` |
| От взимането на телефона до реактора | `Nerey.Radio`: вдигане, отблизо, обръщане, часовник, прибиране, инвентар, слушане на записа и таблото с телефон в ръка, думата, отворена врата |
| Всички тестове | `Playthrough` (сам), `Held`, `Menu`, `Cabinets`, `Intro`, `Steam`, `Watch`, `Radio`, `Bypass`, `Reactor` минават |
| Стени и камера | `Nerey.Held`: телефонът и ръката не минават през терминала, прохода, вратата и таблото, нито през камерата |
| Скорост на „Висока“, 1920x1080 | цялата игра 87 FPS средно, 66 за най-бавния 1%; радиорубката 94 и 86; коридорът с пара 69 и 62; с телефон в ръка 113 |
| Врати и предмети | `check_layout.py`: 0 проблема |
| Билд Shipping | `check_shipping.py` минава, `check_launch.py`: 0 замръзвания от 8. Телефонът е вдигнат, приближен и обърнат с истинска мишка от запис на автора |
| Старите записи | остават годни: мястото на телефона не е сменено |
| Авторът | прие телефона |
| Снимки за автора | `Nerey/Saved/Screenshots/Телефон`, не са в Git |
| Дребни неща във вида, приети от автора | с фенер при ходене телефонът е наполовина осветен, а дланта червеникава; отзад пръстите закриват голяма част от капака на батерията; на слаба светлина ръката е малко по-тъмна |
| Не е проверено | 4K, другите нива на графиката. Бързите тестове не са пускани пак след последната дребна поправка на лентата с предмети и бележката |

Загадка 6, етап А (27.12.2026), през Unreal, без билд:
| Какво | Проверка |
|---|---|
| Преди началото | билдът Development отпреди загадка 6: `Nerey.Held` и `Nerey.Menu` минават, загадки 1 до 5 се решават; 25 от 25 бързи теста |
| Бързи тестове | 27 от 27. Новите са `Nerey.Puzzle6.Rule` (всички 24 реда, верен е само 2, 4, 1, 3) и `Nerey.Puzzle6.Console` (един и два ключа, трите предмета, 60-те секунди, кодът, 23-те грешни реда, люкът, записът) |
| Цялата игра | `Nerey.Playthrough` от предупреждението и менюто до люка, после рестарт и загуба |
| Другите тестове | `Nerey.Missile`, `Nerey.Menu` (и запис след загадка 6), `Nerey.Intro`, `Nerey.Cabinets` минават |
| Врати и предмети | `check_layout.py`: 0 проблема |
| Скорост на „Висока“, 1920x1080 | ракетният пулт 90 FPS средно, 75 за най-бавния 1%; цялата игра 88 и 66; коридорът с пара 69 и 62 |
| Не е проверено | игра от човек, билд (той е в етап Б), звукът: засега е от другите загадки |

Загадка 6, етап Б (27.12.2026), в билд Development, извън редактора:
| Какво | Проверка |
|---|---|
| Бързи тестове | 27 от 27, през Unreal |
| Цялата игра | `Nerey.Playthrough` от предупреждението и менюто до люка, после рестарт и загуба. След него са сменени само шрифтът на екрана и кой държи ръката, ако играчът веднага отиде при ключ 2; повторени са бързите тестове, `Nerey.Missile` и `Nerey.Menu` |
| Другите тестове | `Nerey.Menu`, `Nerey.Cabinets`, `Nerey.Intro`, `Nerey.Watch`, `Nerey.Held` минават |
| Ръката | тестът проверява, че стиска точната дръжка и че не минава през пулта, решетката и стените |
| Врати и предмети | `check_layout.py`: 0 проблема |
| Скорост на „Висока“, 1920x1080 | ракетният пулт 86 FPS средно, 68 за най-бавния 1%; цялата игра 86 и 66; коридорът с пара 69 и 62 |
| Звук | записан, без претоварване. След отмяната около 2 секунди са под -90 dB, после звукът се връща. Не е слушан от човек |
| Билд Shipping | `check_shipping.py`: предупреждение, меню, интро, събуждане, часовник, ходене, пауза. `check_launch.py`: 0 замръзвания от 8 |
| Замръзване на старта | 2 пъти в билд Development (познатият проблем, коренът не е намерен), после 0 от 6 |
| Загадка 6 в Shipping | на 28.12.2026, 00:10 до 00:23, в готовата игра на компютъра на автора са решени и шестте загадки, без подсказки. Загадка 6 е отнела 7 мин 12 сек, оставали са 49:04 (`PuzzleTimes.csv`). Записът след нея е направен |
| Не е проверено | мнението на автора, слизането в люка в Shipping (файлът с времената не го показва), друг компютър, цели 60 минути |

### Място в Git LFS
Безплатният лимит на GitHub е 10 GB място и 10 GB трафик на месец ([GitHub Docs](https://docs.github.com/en/billing/concepts/product-billing/git-lfs)).
| Какво | Колко |
|---|---|
| Всички версии в историята (28.12.2026) | 643 MB, около 6% от лимита |
| Едно ново клониране | 459 MB, тоест около 22 клонирания на месец |

Всяка промяна на голям файл добавя цяло ново копие. Сметнато е от този клон. Ако в профила има и други репота с LFS, лимитът е общ: точното число е в GitHub > Settings > Billing.

## Blender MCP
- Връзката с Claude Code е в `.mcp.json` в корена на репото.
- Телеметрията е изключена.
- Платените функции (Premium и генериране на модели с AI) не се ползват.
- За работа: отвори Blender, добавката сама пуска сървъра на порт 9876. После Claude Code вижда сървър `blender`.
- Ако Claude Code не намира `uvx`: затвори приложението напълно и го пусни пак.

## Unreal проект
Пускане на играта (най-новият билд, 27.12.2026, 14:57). Не иска Unreal:
```powershell
& "C:\Users\boris\Documents\GitHub\escape-room\Builds\Shipping\Windows\Nerey.exe"
```

| Папка | Какво е |
|---|---|
| `Builds/Shipping` | готовата игра |
| `Builds/Development` | същият код като най-новия, за автоматичните тестове |

Клавиши: W A S D ходене, мишка гледане, E ползване и четене, F фенер, Tab часовник, H подсказка, I инвентар, R чете избраната бележка или вдига предмета за гледане, задържан десен бутон: предметът в ръката е отблизо и мишката го върти, колелце избор на предмет, Esc пауза или затваряне.

За друг компютър се копира цялата папка `Windows` (около 920 MB).

Пускане на последния код без билд: `Play.bat` в корена, след компилиране. Затваряне: Esc > Изход.

| Къде | Какво |
|---|---|
| `Nerey/Config/DefaultGame.ini` | `GameDurationMinutes` (време за играта), `MaxRenderHeight` (таван на резолюцията) |
| `Nerey/Config/DefaultGameUserSettings.ini` | качество, VSync, ограничение на кадрите и настройките от менюто при първо пускане |
| `Nerey/Config/DefaultEngine.ini` | светлина, мъгла, памет за текстури |
| `Nerey/SourceAssets` | модели (FBX), табели, снимки, звуци и картинки за инвентара, от които се прави съдържанието |
| `Nerey/Tools/models/cabinets.py` | всички шкафове, чекмеджета и предмети за объркване |
| `Nerey/Tools/models/steam.py`, `steam_signs.py`, `steam_layout.py` | коридорът с пара: модели, табели, скала, капки, облаче пара |
| `Nerey/Tools/models/radio.py`, `radio_signs.py`, `radio_layout.py` | радиорубката: апарати, мебели, надписи |
| `Nerey/Tools/models/passage.py`, `passage_signs.py`, `passage_layout.py` | стълбището, тамбурът, обходният проход, ракетният отсек, табелите на отсеците |
| `Nerey/Tools/models/reactor.py`, `reactor_signs.py`, `reactor_layout.py` | реакторният отсек: зала, стъкло, реактор, пулт, скали |
| `Nerey/Tools/models/access.py`, `access_signs.py`, `access_layout.py` | картата, втората лента и таблото на реактора |
| `Nerey/Tools/models/phone.py`, `phone_signs.py`, `phone_layout.py` | служебният телефон: модел, повърхност и мерки |
| `Nerey/Tools/models/fittings.py` | общи инсталации за коридори и зали: скари с кабели, кутии, вентили, пожарогасители, уреди |
| `Nerey/Tools/models/story.py` | дихателният апарат, помощник-капитанът, люковете |
| `Nerey/Tools/make_layout.py` | схемите в docs/layout и проверка дали всичко се побира в корпуса |
| `Nerey/Tools/make_voice.py` | гласът на капитана |
| `Nerey/Tools/check_launch.py` | пуска готовата игра много пъти и брои замръзванията |
| `Nerey/Tools/check_shipping.py` | управлява готовата игра с истинска мишка и клавиатура и снима |
| `Nerey/Tools/models/make_arm.py`, `arm_textures.py` | ръката, ръкавът, часовникът и камуфлажът |
| `Nerey/Saved/layout.json` | къде е всичко в нивото, за `check_layout.py` |
| `Nerey/SourceAssets/Downloads` | свалените CC0 файлове, не са в Git |
| `Nerey/Saved` | снимки, логове и звукозапис от тестовете, не е в Git |

### Записи, настройки и времена
| Какво | Къде |
|---|---|
| Записи | `Saved/SaveGames/Nerey_<дата>_<час>_<загадка>.sav` |
| Времето за всяка загадка | `Saved/PuzzleTimes.csv`, отваря се с Excel |
| Настройките от менюто | `Saved/Config/Windows/GameUserSettings.ini`, при `Play.bat` в `WindowsEditor` |

`Saved` е `%LOCALAPPDATA%\Nerey\Saved` за готовата игра и `Nerey/Saved` за `Play.bat`. Нищо не се праща никъде и нищо от това не влиза в Git.

- Тестовете пишат отделно: `Test_*.sav` и `Test_PuzzleTimes.csv`. `Nerey.Menu` трие само своите `Test_` файлове и връща настройките, както са били.
- Записът помни подписа на подредбата. Ако врата или предмет бъде преместен в нивото, старите записи остават в списъка, но са изключени: „От по-стара версия на играта“.
- Нов вид предмет със състояние: `ISaveable` (`Core/Saveable.h`). Нова загадка: `HandleRestored` и `OnPuzzleRestored`.
- Нова загадка иска и стъпки с подсказки: `EStep`, `IsDone` и `GetHint` в `Core/HintSubsystem`.
- Ниво на графиката в тест: `-NereyGraphics=0` до `3` към `Nerey.Photo`, `Nerey.Steam`, `Nerey.Radio` или `Nerey.Bypass`.

### Бързо стигане до загадка 4
За проба на радиорубката, без да се решава всичко преди нея:
1. Бушони 20, 35 и 45, после лоста.
2. Сейф 1409, вземи картата за достъп.
3. Вентили А, Б, А, Б (или А, Б, Б, А).
4. Лентата е в средното чекмедже на бюрото в радиорубката. Филтърът е ясен на 4. Кодът за ЦЕРБЕР е 725.

### Бързо стигане до загадка 5
Първо загадки 1 до 4 (горе), после обходният проход, вратата на ракетния отсек и вратата на реактора срещу шахтите. Всеки запис след загадка 4 от същата подредба стига дотам направо: „Продължи“ в менюто.

До вратата: вземи картата (горното чекмедже на бюрото в радиорубката), опри я на таблото и набери MORE.

Решението е Б на 4, А на 4, В на 3. Щом клапанът откаже, В на 5.

### Бързо стигане до загадка 6
От меню „Продължи“ избери „След загадка 5: Реактор“ от билда от 27.12.2026, 23:46 или по-нов. По-старите записи не се зареждат. С автоматичния играч: тестът `Nerey.Missile`.

### Бързо стигане до загадка 7
Старите записи не се зареждат: нивото е сменено на 28.12.2026. Мини загадки 1 до 6 веднъж в новата версия, после „Продължи“ и „След загадка 6: Ракетен отсек“. С автоматичния играч: тестът `Nerey.Ballast`.

Люкът е зад решетката, до ключ 1. Стъпи в него и героят слиза сам. Решение: 1, 4, 2, 3 с изравняване след всяка.

### Как се настройва баластът
| Какво | Къде |
|---|---|
| Деления на ракета, граница на помпите | `FBallastRule` в `Puzzles/BallastRule.h` |
| Кога се отваря капакът, кога излиза ракетата, кога се сменя камерата, кога е ударът | `FReleaseTimeline` в `Puzzles/BallastRule.h` |
| 3 сек лост, 2 сек помпа, 30 сек аварийно изравняване, градуси за деление | началото на `BallastConsole.h` |
| Най-голям наклон и колко остава при „намалено тресене“ | `FHullTilt` в `Core/HullSubsystem.h` |
| Колко тежко се накланя корпусът | `HullStiffness`, `HullDamping` в `HullSubsystem.cpp` |
| Местата по пулта | `BallastConsole.cpp` и `Tools/models/ballast_layout.py`, заедно |
| Местата на камерите, прожекторите, пътят на ракетата | `World/OuterSea.cpp` |
| Мътна вода и видимост | `water_material()` в `build_prototype.py` (`LeftAfter10m`, `Water`) |
| Екранът: редове, зърно, капки, прекъсване | `camera_material()` и `World/CameraScreen.cpp` |
| Частици, мехурчета, тиня | `World/SeaParticles.cpp`, `sea_particle_material()` |
| Колко често се рисува картината и колко е голяма | `PictureRate`, `PictureSize` в `OuterSea.h` |

### Как се настройва ракетният пулт
| Какво | Къде |
|---|---|
| Редът на ракетите, 3-те секунди и 60-те секунди | `FLaunchRule` и `FLaunchLock` в `MissileConsole.h` |
| Кодът и блокирането при грешка | `Code` и `ErrorTime` в конструктора на `AMissileConsole` |
| Колко държат каишът и отвертката, колко бързо се върти ключът, силата на алармата | началото на `MissileConsole.cpp` |
| Тишината след отмяната | `SilenceDuration` в `MissileConsole.h` |
| Местата на ключалките, превключвателите и парапета | `MissileConsole.cpp` и `Tools/models/missile_layout.py`, заедно |
| Силата на бръмченето, ехото и димът | `World/MissileHall`, ехото и обхватът са в `build_sounds()` (`RE_Missile`, `SA_Missile`) |
| Силата и цветът на лампите | `build_missile_room()` в `build_prototype.py` |
| Позата и фуражката на помощник-капитана | `POSE` и `CAP` в `Tools/models/story.py` |

### Как се настройва реакторът
| Какво | Стойност | Къде |
|---|---|---|
| Формули, зелени зони, прегряване, отказ | виж GDD.md | `FReactorRule` и `GreenZones` в `Puzzles/ReactorConsole` |
| Броене 30 сек, отказ на 15, нулиране след 10 | `HoldTime`, `FaultTime`, `GraceTime` | `FReactorHold` в `ReactorConsole.h` |
| Стрелките стигат за 3 сек | `GaugeTravelTime` | `ReactorConsole.cpp` |
| Блокиране след прегряване 10 сек | `BlockDuration` | `ReactorConsole.h` |
| Скалите (от 0 до 120) | `GaugeMaximum` и `DIAL_MAXIMUM` трябва да са еднакви | `ReactorConsole.cpp`, `reactor_layout.py` |
| Светлина и бръмчене според мощността | `UpdateReactor` | `ReactorConsole.cpp` |
| Колко бързо посяга ръката | `GrabSpeed`, `LetGoSpeed` | `WristWatchComponent.cpp` |
| Откъде идва ръката и колко се извива китката | `ShoulderFromEyes`, `HandSkew`, `WristSkew` | `WristWatchComponent.cpp` |
| Средата на дръжката в дланта | `GripCenter`: числото „GRIP handle center“ от `make_arm.py -- --grip` | `WristWatchComponent.cpp` |
| Кога светва всяка лампа | `solved_delay` | `build_reactor()` и `build_missile_room()` в `build_prototype.py` |
| Кога се отваря решетката | `unlock_delay` 5 сек | `Grille_Door` в `build_missile_room()` |
| Кога идва съобщението на ЦЕРБЕР | `MessageDelay` 6 сек | `ReactorConsole.h` |
| Думата за вратата на реактора | `Word` MORE | `ReactorLock.h` |

Смяна на думата: `Word` в `ReactorLock.h`, цифрите `Cipher` в `TapeRecorder.cpp`, репликите `S_Captain_B_*` в `make_voice.py` (после `make_voice.py Captain_B` и стъпка `sounds`) и подсказката `Hint5c3`. Тестът `Nerey.Puzzle5.Lock` пада, ако цифрите и думата не съвпадат.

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

Бързи тестове (216-те комбинации на реактора, броенето и пултът му, подсказки, аларма, намалено мигане, връщане от запис, комбинации, табло, сейф, врата с карта, налягане и вентили, морзов ритъм, филтър, магнетофон, терминал, инвентар, таймер, загуба):
```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\Nerey\Nerey.uproject" -ExecCmds="Automation RunTests Nerey.Puzzle1+Nerey.Puzzle2+Nerey.Puzzle3+Nerey.Puzzle4+Nerey.Puzzle5+Nerey.Puzzle6+Nerey.Puzzle7+Nerey.Systems+Nerey.Game+Nerey.Story" -TestExit="Automation Test Queue Empty" -unattended -nullrhi -nosound -log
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
| `Nerey.Radio` | загадка 4, загадка 5 и пътят до края на прототипа. Чете кода по лампичката и таблицата | `Playthrough` |
| `Nerey.Bypass` | от тамбура през прохода, ракетния отсек и загадка 5 до края | `Playthrough` |
| `Nerey.Reactor` | само загадка 5, от ракетния отсек до края на прототипа, с трите подсказки. Около 2 минути. В лога излиза `Reactor FPS` | `Playthrough` |
| `Nerey.Missile` | само загадка 6, от ракетния отсек до люка, с всички грешки и едно изтичане на 60-те секунди. Около 2 минути. В лога излиза `Missile console FPS`. Снимките са `b1` до `b16` | `Playthrough` |
| `Nerey.Ballast` | само загадка 7 с реда 1, 2, 4, 3 (две аварийни изравнявания): люкът, наклонът, аварийното изравняване, двете камери, записите по средата, пътят до мостика и краят. Около 4 минути. В лога излиза `Ballast with cameras FPS`. Снимките са `c1` до `c14` | `Playthrough` |
| `Nerey.Playthrough` | цялата игра. Пуска се сам или пръв: предупреждението за мигащи светлини е само веднъж на пускане | `Playthrough` |
| `Nerey.Menu` | менюто, настройките, подсказките, записите (и след загадка 5), връщането към по-стар запис и алармата, около 2 минути. Снимките са `s01` до `s15` | `Playthrough` |
| `Nerey.Intro` | цялото интро без прескачане, трите края, важните предмети. Звукът е в `Intro.wav` | `Playthrough` |
| `Nerey.Watch` | ръката на червена и нормална светлина и с фенер, подсказка, код, последните минути, средата на движението. Проверява, че текстът се побира и ръката не минава през стени. В лога излиза `Watch FPS` | `Watch` |
| `Nerey.Held` | телефонът на бюрото и в ръката: на светло, на тъмно, с фенер, отблизо, отстрани, гърбът, до стени и врати. Проверява, че нищо не минава през стена или камерата. Около минута. В лога излиза `Held FPS` | `Held` |
| `Nerey.Turn` | поредни кадри при въртене на камерата | `Turn` |
| `Nerey.Icons` | предметите за инвентара | `Icons` |

Снимки на отсека от избрани места, без ток и с ток, в `Nerey/Saved/Screenshots/Photo`: същата команда с `Nerey.Photo` вместо `Nerey.Playthrough`. С `-PhotoOnly=_steam_` снима само местата с това в името и само с ток. Няколко се делят с `+`. С `-PhotoReactor` и загадка 5 е решена.

Звукът от `Nerey.Radio` е в `Nerey/Saved/BouncedWavFiles/Radio.wav`.

Коя част от кадъра колко време отнема в парата: `-ProfileSteam` към теста `Nerey.Steam`, с `r.ProfileGPU.ShowUI 0, ` пред `Automation RunTests`. Таблицата излиза в лога.

Докато се минава играта, звукът се записва в `Nerey/Saved/BouncedWavFiles/Playthrough.wav`. За проверка на цял екран: `-fullscreen` вместо `-windowed -ResX=1920 -ResY=1080`.

### Скорост (RTX 4060 Laptop, без ограничение на кадрите)
| Екран | Средно | Най-бавният 1% |
|---|---|---|
| 1920x1080, двете загадки | 91 FPS | 74 FPS |
| 1920x1080, трите загадки | 84 FPS | 64 FPS |
| 1920x1080, шестте загадки (последен билд) | 86 FPS | 66 FPS |
| 1920x1080, само ракетният пулт | 86 FPS | 68 FPS |
| 1920x1080, петте загадки (стар билд) | 90 FPS | 66 FPS |
| 1920x1080, само реакторът | 85 FPS | 79 FPS |
| 1920x1080, четирите загадки (стар билд) | 90 FPS | 64 FPS |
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
Шестте загадки са в билда Shipping от 27.12.2026, 23:46. Пускане:
```powershell
& "$PWD\Builds\Shipping\Windows\Nerey.exe"
```
Играта трябва да е затворена, иначе файловете са заключени и билдът чака безкрайно. За друга папка смени `-archivedirectory`.

С `-clientconfig=Development` и `-archivedirectory="$PWD\Builds\Development"` излиза билд, в който работят и автоматичните тестове. Така се проверява играта извън редактора:
```powershell
& "$PWD\Builds\Development\Windows\Nerey.exe" -windowed -ResX=1920 -ResY=1080 -unattended -ExecCmds="Automation RunTests Nerey.Playthrough+Nerey.Cabinets" -TestExit="Automation Test Queue Empty" -log
```
Снимките и логът са в `Builds/Development/Windows/Nerey/Saved`.

Колко отнема, ако е променено малко: един билд около 1 минута, цялата игра с автоматичния играч около 10 минути (една е чакане на 60-те секунди на пулта), `Nerey.Missile` около 3, `Nerey.Radio` около 4, само загадка 3 около 1 минута. Двата билда и всички тестове един след друг: около 25 минути.

Готовата игра няма вградени тестове. Това я пуска, натиска истински бутони и снима (около 40 секунди, не пипай мишката):
```powershell
uv run --with pillow python Nerey\Tools\check_shipping.py Builds\Shipping\Windows\Nerey\Binaries\Win64\Nerey-Win64-Shipping.exe $env:TEMP
```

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
uv run --with pillow --with numpy python Nerey\Tools\models\reactor_signs.py "C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
```
```powershell
uv run --with pillow --with numpy python Nerey\Tools\models\missile_signs.py "C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
```
```powershell
uv run --with pillow --with numpy python Nerey\Tools\models\access_signs.py "C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
```
```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -P Nerey\Tools\models\make_models.py
```
Служебният телефон: първо повърхността, после моделът (предишната команда с `-- --only "SM_Phone"` накрая). Ако са сменени размерите му, след това и ръката (`--hold`, долу).
```powershell
uv run --with pillow --with numpy python Nerey\Tools\models\phone_signs.py "C:\Program Files\Epic Games\UE_5.9\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
```
После `build_prototype.py` с `NEREY_STEPS = "textures,access_materials,models,items"` и `NEREY_ONLY = "^T_Phone|^SM_Phone"`.

```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\Nerey\Nerey.uproject" -run=pythonscript -script="$PWD\Nerey\Tools\build_prototype.py" -unattended -AllowCommandletRendering
```

Ръката с часовника е отделно: първо камуфлажът, драскотините и каишката, после моделът и кожата (около 1 минута, от които 15 секунди е симулацията на ръкава):
```powershell
uv run --with pillow --with numpy python Nerey\Tools\models\arm_textures.py
```
```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -P Nerey\Tools\models\make_arm.py
```

Само ръката, която стиска лостовете (около 40 секунди). Не пипа одобрената ръка и текстурите ѝ. После `build_prototype.py` с `NEREY_ONLY = "^SM_Grip"` и `NEREY_STEPS = "models"`:
```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -P Nerey\Tools\models\make_arm.py -- --grip
```

Само дясната ръка с телефона (около 40 секунди). Пръстите сами се сгъват, докато опрат в кутията `HELD_BOX`, а кожата се притиска в нея. После `build_prototype.py` с `NEREY_ONLY = "^SM_Hold"` и `NEREY_STEPS = "models,items"`:
```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -P Nerey\Tools\models\make_arm.py -- --hold
```

### Предмет в дясната ръка
Системата е обща (`Player/HeldItemComponent`), засега я ползва само телефонът. За нов предмет:
1. Моделът му да е с лице по +X и нула в средата.
2. Ръка в неговата поза: в `make_arm.py` размерите `HELD_BOX`, мястото на дланта `PALM`, палецът `THUMB_PAD` и името на модела в `hold()`. Скриптът пише оста на китката („HOLD twist axis“).
3. В `build_items()` в `build_prototype.py`: `hold=struct(unreal.HoldPose, ...)` с ръката, местата, оста и бележката. Текстът за четене остава празен.
4. Снимай го с теста `Nerey.Held`.

| Какво | Къде |
|---|---|
| Мястото в ръката, отблизо и гърбът (`place`, `close_place`, `back_turn`) | `build_items()` в `build_prototype.py` |
| Колко бързо се вдига, приближава и върти | началото на `HeldItemComponent.cpp` |
| Слабата светлина за четене на тъмно и тази за кожата | `EyeLightIntensity`, `HandLightIntensity` в `HeldItemComponent.h` |
| Фенерът, докато се носи и гледа предмет | `FlashlightHoldPlace`, `FlashlightClosePlace`, `FlashlightCloseShare` в `NereyCharacter.cpp` |

Само звуците на реактора: същата команда за `make_sounds.py` с `reactor` накрая. Само на ракетния отсек: `missile`.

След всяко местене на мебел, врата или предмет трябва да пише „0 проблема“. Освен проблемите излизат и „бележки“ (12 на 27.12.2026): допирания, които не са грешка, например уплътнения и закопчалки.

Проверка дали врати, капаци, чекмеджета и предмети влизат едни в други (чете нивото от последната стъпка `level`):
```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" -b --factory-startup -P Nerey\Tools\check_layout.py
```

Гласът на капитана (Piper, около 10 секунди):
```powershell
uv run --with piper-tts --with soundfile --with numpy --with scipy python Nerey\Tools\make_voice.py
```
За истински запис: сложи двата файла върху `Nerey/SourceAssets/Audio/S_Captain_1.wav` („ЦЕРБЕР слуша гласовете ни.“) и `S_Captain_2.wav` („Затова ще го кажа на стария език.“), после пусни `build_prototype.py` с `$env:NEREY_STEPS = "sounds"` и `$env:NEREY_ONLY = "^S_Captain"`. Субтитрите и началото на морзовия код сами се нагаждат по дължината. След това не пускай `make_voice.py`: той ги презаписва.

Нов предмет в инвентара прави старите записи негодни: подписът на подредбата се сменя. Кажи на автора.

Нов предмет в инвентара има нужда от картинка: `build_prototype.py` със стъпка `items`, после играта с теста `Nerey.Icons`, после командата долу и пак `build_prototype.py` със стъпки `icons,items`.
```powershell
uv run --with pillow --with numpy python Nerey\Tools\make_icons.py
```

Само част от етапите: преди последната команда задай `$env:NEREY_STEPS = "items,ui,blueprints,level"`. След `ui` винаги пускай и `blueprints`. Етап `steam_materials` прави само материалите на коридора с пара, а `radio_materials` тези на радиорубката. `passage_materials` е за табелите на отсеците, `reactor_materials` за скалите на реактора, `missile_materials` за табелите на ракетния отсек, `ballast_materials` за водата и екрана с камерите (а `ballast_blueprints` прави само Blueprints на загадка 7), `access_materials` за телефона, картата и таблото, а `arm_materials` за ръката и часовника. Само някои ресурси: `$env:NEREY_ONLY = "^SM_Cabin"` (за textures, models и sounds), а в Blender: `-- --only "Cabin"`. Етапите `sounds` и `blueprints` презаписват и файлове, които не си променял: преди commit ги върни с Git, за да не расте LFS.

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
- [ ] Да играе човек, който не знае решенията: така се вижда трудността.
- [ ] По желание: коренът на замръзването след насилствено прекъсване (виж „Известни проблеми“).
- [x] Загадка 4, етап А: с прости форми.
- [x] Загадка 4, етап Б: вид, звук, глас и билд.
- [x] Поправено след бележките на автора: гласът не се чуваше, а копчето на филтъра изглеждаше на 5, когато е на 4.
- [x] Голямата поправка, етапи 1 до 5, и новият билд от 26.12.2026, 22:59.
- [x] Загадки 1 до 4 са решени и в готовата игра (27.12.2026).
- [ ] Авторът казва за загадка 4: чува ли се капитанът, ясен ли е кодът на позиция 4, лампичката, трудността.
- [ ] Само ако авторът каже, че кодът още е труден: по-бавен код или знаците да се изписват на магнетофона. Това сменя дизайна и иска неговото „да“.
- [ ] При следваща промяна по нивото: пак `check_layout.py` и `Nerey.Cabinets`.
- [ ] Авторът да отговори на въпроси 7, 9 и 10 в [GDD.md](GDD.md). За загадка 5 е важен 10 (мощност 60 е на ръба).
- [ ] Авторът да каже за: името си в „Автори“, клавиша H, силата на алармата според времето, текстовете на интрото и краищата, камуфлаж и за помощник-капитана, червената лампа зад парата.
- [ ] По желание: точното място в Git LFS за целия профил, в GitHub > Settings > Billing.
- [x] Загадка 5, етап А: с прости форми.
- [x] Загадка 5, етап Б: вид, звук, ръка върху лостовете, обходният проход, билд.
- [x] Вратата на реактора се отваря с карта и дума.
- [x] Думата MORE е потвърдена от автора.
- [x] Загадка 5 е решена и в готовата игра (билдът от 02:01).
- [x] Авторът мина през новата врата на реактора.
- [ ] Авторът казва за нея: ясен ли е шифърът, чува ли се втората лента, стига ли времето между числата.
- [x] Телефонът е истински предмет в ръката и е в билда.
- [x] Авторът прие телефона в ръката.
- [ ] Авторът казва за загадка 5: ръката, силата на бръмченето и сигнала, сиянието, трудността.
- [ ] С прости форми остава само стълбището. За него няма задача.
- [ ] Загадка 8: камерите ѝ са само записани в [GDD.md](GDD.md) и [ROADMAP.md](ROADMAP.md). Не се започва без изрична задача.
- [x] Загадка 6, етап А: с прости форми.
- [x] Загадка 6, етап Б: вид, ръка, звук и билд.
- [x] Шестте загадки са решени и в готовата игра (28.12.2026).
- [ ] Авторът казва за загадка 6: шахтите, помощник-капитанът, ръката, силата на алармата, тишината, намират ли се ключът в дланта и пружината, стигат ли 60-те секунди.
- [ ] Авторът да отговори на въпроси 11 (одеялото), 12 (петте заключени шкафа) и 13 (ключ 2 преди реактора) в [GDD.md](GDD.md).
- [x] Загадка 7, етап А: с прости форми.
- [ ] Загадка 7, етап Б: само след „да“ от автора. Въпроси 14, 15 и 16 в [GDD.md](GDD.md).

## Известни проблеми
- **Python скрипт спира с `OSError: [Errno 22] Invalid argument` при запис:** друга програма държи файла за миг. Нищо не е повредено. Пробвай пак след половин секунда и провери дали предишните промени в същия скрипт са минали.
- **Тестът в билда изглежда, че не прави нищо:** първо виж дали не е замръзнал на старта (процесор 0%, логът не расте), преди да търсиш грешка в командата.
- **Ръката пуска нещо, което играчът държи:** друга част от апарата вика `Grab` или `Release` по същото време. Първо провери дали ръката е свободна (`bHandFree` в `MissileConsole.cpp`).
- **Дълъг текст на екран се реже отстрани:** надписът не се смалява сам. Намали шрифта в `Setup` и виж снимката.
- **Игра гърми с „Array index out of bounds“ в пулт или друг апарат веднага след смяна на части в C++:** старият Blueprint помни махнатите имена. Изтрий неговия `.uasset` и пусни стъпки `blueprints,level`.
- **Ръката пуска ключа сама в бърз тест:** героят „се събужда“ на 9-ата секунда и вдига часовника. Изчакай го в началото на теста.
- **Бърз тест гърми с `IsValidIndex` в `UObjectArray.h`:** дълъг тест държи предмети, направени с `NewObject`, и чистенето на паметта ги изтрива. Пази ги с `TStrongObjectPtr`.
- **Тест не уцелва малка част след ходене:** героят още спира, докато тестът се прицелва. Сложи `Wait(0.4)` след `WalkTo`.
- **Играчът прекрачва отвор в пода:** отворът е по-тесен от около 80 см и капсулата се качва на отсрещния ръб (`WELL` в `passage_layout.py`).
- **Бутоните Install Engine и + в Epic Launcher не реагират:** познат проблем. Помогна пълно затваряне и ново пускане на Launcher-а.
- **Epic Launcher предлага нова версия (Upgrade Now):** ползваме Legacy, защото новата е Preview. Не я обновявай, докато се тегли нещо. winget също може да показва грешно обновяване за Launcher-а.
- **MSVC 14.51 не се поддържа от Unreal 5.9** според Epic. Затова 14.50 трябва да остане инсталиран. Папката му е 14.50.35717, а самият компилатор е 19.50.35741.
- **Обновяването на Git спира с грешка, ако е отворен Git Bash** или друга програма, която го ползва. Затвори я и пробвай пак.
- **Билдът чака безкрайно накрая:** играта е отворена и `Nerey-Win64-Shipping.exe` държи файловете. Затвори я или прави билда в друга папка.
- **„Error saving“ при `build_prototype.py`:** в същото време върви тест или игра през Unreal и държи файла. Пусни сглобяването само.
- **Автоматичният тест спира на паузата или гледа накриво:** истинската мишка и клавиатура стигат до прозореца на теста. Не пипай, докато върви. Ако в лога има `Player bShowMouseCursor Changed, False -> True` там, където тестът не натиска Esc, паузата е отворена от човек.
- **Героят се събужда в мрак, под пода:** предмет със сблъсък допира мястото на `Player_Start` и го избутва. Направи предмета само за гледане (`solid=False`) или го отдалечи. Проверява го тестът `Nerey.Intro`.
- **Играчът опира в празен отвор на врата:** моделът е голям и сблъсъкът му идва от опростеното копие на Nanite. Добави началото на името в `EXACT` в `build_prototype.py` и пусни стъпка `models`. В какво опира играчът, пише в лога на теста: `stopped at`.
- **Коридор с много лампи е бавен:** сенките са най-скъпи там, където лампите се застъпват. Намали `attenuation_radius` на лампите (виж `build_steam_hall`).
- **Картинка в инвентара е розова мрежа:** снета е, преди материалът да се е сглобил. Пусни `Nerey.Icons` пак.
- **Тест гърми с `CopyBox.right <= SubresourceWidth`:** прозорецът е бил минимизиран точно при снимка. Пусни го пак и не го минимизирай.
- **`Nerey.Playthrough` пада, ако е пуснат след други тестове:** предупреждението за мигащи светлини е само веднъж на пускане. Пусни го сам или пръв.
- **`Nerey.Radio` веднъж даде 3 грешки за вратата на ракетния отсек:** в билда отпреди телефона. След това не се повтори, причината не е търсена.
- **Тест стои на място, защото е натиснат Esc на истинската клавиатура:** `Nerey.Held` сам продължава след паузата. При другите не пипай, докато вървят.
- **Предмет в ръката е прегорял от фенера:** той е на 20 см от него. Затова лъчът се отмества и отслабва, докато героят държи нещо (`UpdateGaze`).
- **Дясната ръка е много по-тъмна от лявата:** лявата я огрява екранът на часовника. Дясната има своя слаба светлина (`HandLightIntensity`).
- **Парче от модел липсва (дупка в лицето):** многоъгълник с вдлъбнат контур се обръща наопаки. Прави го на ветрило от една точка, както `pad()` в `phone.py`.
- **Червена табела не се чете без ток:** в червената светлина червеното и бялото се сливат. За надпис, нужен преди загадка 5: черно на бяло или светещ екран.
- **Зелена зона или зелена лампа не се вижда в червената светлина:** нужна е собствена слаба бяла светлина, както `DeskLights` в `ReactorConsole`.
- **Врата, която чака да се отвори сама, е затворена след връщане от запис:** записът се прави в мига на решението. `HingedDoor::SaveState` я пише като заключена, а решената загадка я отваря при връщането. Не го махай.
- **Лостът не тръгва веднага при E:** нарочно, първо ръката го стиска. Ако тя не може да стигне, лостът тръгва сам след 1.6 сек (`HandPatience`). В тест чакай лоста, не проверявай веднага.
- **RunUAT от Git Bash бърка пътищата:** сложи `MSYS_NO_PATHCONV=1` отпред и подай пътищата с `cygpath -w`.
- **Табела на стена е огледална:** при `aft()` и `starboard()` оста a сочи наляво за гледащия. `plaque()` в `reactor.py` я обръща сама.
- **Парата е плътна сива стена:** твърде голяма плътност (последното число в `FSteamLook`). Валмата се виждат само докато не са напълно непрозрачни.
- **Надпис върху тръба се къса:** тръбата е с криви (`pipes_right`) и излиза през него. Дебелите тръби са прави.
- **Играта замръзва на черен екран при пускане:** случва се, ако предишното пускане е било прекъснато насилствено (Task Manager, kill). Процесорът и видеокартата стоят на 0%. Измерено: 5 от 16 след насилствено прекъсване, 0 от 36 след нормално затваряне. Същото беше и в билда преди загадка 3. На 26.12.2026 замръзна веднъж и след нормално затваряне, така че прекъсването не е единствената причина. На 27.12.2026 замръзна 2 пъти в билд Development, веднъж след 8 нормални затваряния; `Handled ensure` в лога го има и при нормални пускания и не е причината. Затвори замръзналата игра и я пусни пак. Проверка: `python Nerey\Tools\check_launch.py <път до истинския exe> 16`. Нишките на играта и видеокартата се чакат на първия кадър от нивото, а коренът не е намерен: в Unreal или в драйвера. Не помогнаха `D3D12.ResidencyManagement=0`, `r.D3D12.PresentOnSubmissionThread=1`, `r.RDG.AsyncCompute=0`, `r.LocalFogVolume=0`, `r.AllowOcclusionQueries=0`, `r.FinishCurrentFrame=-1` и `-novsync`.
- **Под 60 FPS в парата на „Най-висока“:** нормално за RTX 4060 (36 средно). Ползвай „Висока“.
- **Червената светлина е различно силна на две снимки:** това е въртящата се лампа, не грешка. Сравнявай няколко поредни кадъра.
- **Съобщението на часовника е отрязано:** шрифтът сам се смалява (`WristWatchComponent.cpp`). След нов текст пусни `Nerey.Watch`, той проверява дали се побира.
- **FPS в теста е подозрително висок:** графиката е била на „Ниска“, останала от друг тест. Сега тестовете сами минават на „Висока“ и накрая връщат настройката. Провери за `Graphics level: 2` в лога.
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
- **Звукозаписът от теста е празен (−180 dB):** прозорецът на играта не е на фокус. Пусни с `-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0`.
- **Светла ивица по ръба при въртене на камерата:** мъглата помни предишните кадри. Затова `r.VolumetricFog.TemporalReprojection=0` в `DefaultEngine.ini`. Проверява се с теста `Nerey.Turn`.
- **Образът се къса хоризонтално при въртене:** VSync е изключен. Включва се в `DefaultGameUserSettings.ini`. На снимка не се вижда.
- **SizeBox не спазва размера:** от Python свойството `width_override` не стига, трябва функцията `set_width_override`.
- **Парата изглежда като черен дим на ниска графика:** облачетата не се осветяват. Нужни са `EffectsQuality` поне 1 и `r.VolumetricFog` 1 (`Core/NereyUserSettings.cpp`).
- **Кожата прегаря:** Subsurface Profile пропуска светлина през ръката, защото тя не хвърля сянка. Затова в `SSP_Skin` пропускането е спряно (`transmission_tint_color` и `extinction_scale`).
- **Платът в Blender пропада през тялото или прилепва като чорап:** стените на тялото гледат навътре. Виж `draped()` в `make_arm.py`.
- **Черният часовник изглежда сив:** екранът го огрява отпред. Рамката и ръката са с отделни светлини (`Glow` и `CaseGlow` в `WristWatchComponent.cpp`).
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
- **В лога на билд Development пише „Handled ensure“ и `FVolumetricFogLightScatteringCS`:** Unreal пресмята един шейдър на мъглата в движение. Игра и тестове не спират.
- **В лога на билда пише „Failed to load VtuneApi.dll“ и подобни:** нормално е, това са инструменти за измерване, които ги няма.
- **Windows може да предупреди за непознато приложение:** билдът няма цифров подпис.
- **Claude Code и AppData:** приложението може да вижда свое копие на нови папки в `%APPDATA%` и `%LOCALAPPDATA%`. Заради това `uv` даде грешка „Missing expected target directory“. Команди, които създават файлове там, се пускат от истински терминал.
