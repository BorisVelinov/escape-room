# Инструменти и настройка

Проверено на 24.12.2026.

## Компютър
| | Има | Препоръка на Epic за 5.9 |
|---|---|---|
| Windows | 11 Pro, 64-bit | Windows 11 |
| Процесор | Ryzen 9 7945HX, 16 ядра | 4 ядра, 2.5 GHz |
| RAM | 32 GB | 32 GB |
| Видеокарта | RTX 4060 Laptop, 8 GB, драйвер 621.40 | 8 GB или повече, DirectX 12 |
| Свободно място | около 430 GB след инсталацията | |

Видеопаметта е точно на препоръката. Текстурите трябва да се пазят в разумен размер.

## Инсталирано
| Инструмент | Версия | Път |
|---|---|---|
| Git | 2.48.1 | `C:\Program Files\Git` |
| Git LFS | 3.6.1 | идва с Git |
| Visual Studio Community 2026 | 18.13.2 | `C:\Program Files\Microsoft Visual Studio\18\Community` |
| MSVC | 14.50.35717 (за Unreal), 14.52.37025 | във Visual Studio |
| Windows SDK | 10.0.26100.0 | `C:\Program Files (x86)\Windows Kits\10` |
| Epic Games Launcher (Legacy) | 20.3.13 | `C:\Program Files\Epic Games\Launcher` |
| Unreal Engine | 5.9.0 | `C:\Program Files\Epic Games\UE_5.9` |
| Unreal MCP | 1.0, експериментален | плъгин в Unreal Engine 5.9 |
| Blender | 5.3.1 | `C:\Program Files\Blender Foundation\Blender 5.3` |
| MCP for Blender | пакет `mcp-for-blender` (бивш `blender-mcp`), добавка 2.11 | `%APPDATA%\Blender Foundation\Blender\5.3\scripts\addons\blender_mcp.py` |
| uv | 0.14.0 | инсталиран с winget |
| GIMP | 3.2.8 | `%LOCALAPPDATA%\Programs\GIMP 3` |
| Audacity | 4.0.2 | `C:\Program Files\Audacity 4` |

Visual Studio Community 2022 (17.12.4) е било на компютъра отпреди. Не се ползва за Unreal: версията му е по-стара от нужната 17.14 и няма C++.

Компоненти на Visual Studio 2026: Game development with C++, Desktop development with C++, .NET desktop, .NET MAUI, C++ profiling tools, C++ AddressSanitizer, Windows 11 SDK 26100, Unreal Engine installer, Visual Studio Tools for Unreal Engine, MSVC 14.50 LTSC.

Части на Unreal Engine: енджин, шаблони, изходен код. Без Starter Content, мобилни платформи, Linux и debug символи.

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
- [ ] Рестарт на Windows, за да довърши инсталацията на Visual Studio.
- [ ] Обновяване на Git до 2.56.1. Не мина, защото друг процес ползва Git Bash. Команда, когато е затворен: `winget install --id Git.Git -e`
- [ ] Unreal MCP: стъпките по-горе, когато има проект.

## Известни проблеми
- **Бутонът Install Engine в Epic Launcher не реагира:** рестарт на Launcher-а го оправи.
- **MSVC 14.51 не се поддържа от Unreal 5.9** според Epic. Затова 14.50 трябва да остане инсталиран. Папката му е 14.50.35717, а самият компилатор е 19.50.35741. Проверката на Unreal за Win64 минава.
