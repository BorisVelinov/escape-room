# Инструменти и настройка

Проверено на 24.12.2026, след рестарт на Windows.

## Компютър
| | Има | Препоръка на Epic за 5.9 |
|---|---|---|
| Windows | 11 Pro, 64-bit | Windows 11 |
| Процесор | Ryzen 9 7945HX, 16 ядра | 4 ядра, 2.5 GHz |
| RAM | 32 GB | 32 GB |
| Видеокарта | RTX 4060 Laptop, 8 GB, драйвер 621.40 | 8 GB или повече, DirectX 12 |
| Свободно място | около 450 GB след инсталацията | |

Видеопаметта е точно на препоръката. Текстурите трябва да се пазят в разумен размер.

## Инсталирано
| Инструмент | Версия | Път |
|---|---|---|
| Git | 2.56.1 | `C:\Program Files\Git` |
| Git LFS | 3.8.1 | идва с Git |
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
| Audacity | 4.0.2 | `C:\Program Files\Audacity 4` |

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

Още не е проверено: отваряне на самия Unreal Editor, компилиране на Unreal C++ проект и връзката с Unreal MCP.

## Blender MCP
- Връзката с Claude Code е в `.mcp.json` в корена на репото.
- Телеметрията е изключена.
- Платените функции (Premium и генериране на модели с AI) не се ползват.
- За работа: отвори Blender, добавката сама пуска сървъра на порт 9876. После Claude Code вижда сървър `blender`.
- Ако Claude Code не намира `uvx`: затвори приложението напълно и го пусни пак.

## Unreal MCP: включва се, когато има Unreal проект
1. Отвори проекта в Unreal Editor.
2. **Edit > Plugins**: провери, че **Unreal MCP** и **All Toolsets** са включени. Рестартирай редактора, ако поиска.
3. **Edit > Editor Preferences > Agentic Workflows > Model Context Protocol**: провери, че **Auto Start Server** е включено. Адресът е `http://127.0.0.1:8000/mcp`.
4. На същото място, в **MCP Client**, избери **Claude Code** и натисни **Generate Client Config**. Създава се `.mcp.json` в папката на Unreal проекта.
5. Ако Claude Code се пуска от корена на репото, а проектът е в подпапка, премести записа `unreal-mcp` в `.mcp.json` в корена, до `blender`.
6. Пусни Claude Code, след като редакторът е отворен, и пробвай с въпрос: „Какви актьори съм избрал?“.

Сървърът няма парола и приема връзки само от същия компютър. Не го отваряй към мрежата.

Документация: https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor

## Оставащи стъпки
- [ ] При първия Unreal C++ проект: провери, че се компилира с MSVC 14.50, а не с 14.52.
- [ ] Unreal MCP: стъпките по-горе, когато има проект.

## Известни проблеми
- **Бутоните Install Engine и + в Epic Launcher не реагират:** познат проблем. Помогна пълно затваряне и ново пускане на Launcher-а.
- **Epic Launcher предлага нова версия (Upgrade Now):** ползваме Legacy, защото новата е Preview. Не я обновявай, докато се тегли нещо. winget също може да показва грешно обновяване за Launcher-а.
- **MSVC 14.51 не се поддържа от Unreal 5.9** според Epic. Затова 14.50 трябва да остане инсталиран. Папката му е 14.50.35717, а самият компилатор е 19.50.35741.
- **Обновяването на Git спира с грешка, ако е отворен Git Bash** или друга програма, която го ползва. Затвори я и пробвай пак.
- **Claude Code и AppData:** приложението може да вижда свое копие на нови папки в `%APPDATA%` и `%LOCALAPPDATA%`. Заради това `uv` даде грешка „Missing expected target directory“. Команди, които създават файлове там, се пускат от истински терминал.
- **Останала папка от Fortnite:** `C:\Program Files\Epic Games\Fortnite`, около 4.8 GB от отказано теглене. Не е част от проекта. Авторът решава дали да я махне.
