# Ресурси

Всеки чужд модел, текстура, звук или шрифт се записва тук, преди да влезе в проекта.
Позволени са само безплатни ресурси с лиценз за ползване в игра.

Всичко чуждо се тегли с `Nerey/Tools/fetch_assets.py`. Свалените файлове не са в Git, а готовите копия за играта са в `Nerey/Content/Nerey`.

## Текстури: Poly Haven, CC0
Лиценз: https://polyhaven.com/license

| Ресурс | Къде се ползва |
|---|---|
| [green_metal_rust](https://polyhaven.com/a/green_metal_rust) | боя, стомана, мед, месинг |
| [rusty_metal_04](https://polyhaven.com/a/rusty_metal_04) | къде е олющена боята |
| [rusty_metal_05](https://polyhaven.com/a/rusty_metal_05) | ръжда под боята |
| [rust_coarse_01](https://polyhaven.com/a/rust_coarse_01) | прах, мръсотия, мокри петна |
| [metal_plate](https://polyhaven.com/a/metal_plate) | под |
| [scuffed_cement](https://polyhaven.com/a/scuffed_cement) | гума, керамика, бакелит |
| [denim_fabric_05](https://polyhaven.com/a/denim_fabric_05) | ръкав |

## Модели: Poly Haven, CC0
| Ресурс | Къде е |
|---|---|
| [small_plastic_torch](https://polyhaven.com/a/small_plastic_torch) | фенер |
| [metal_toolbox](https://polyhaven.com/a/metal_toolbox), [retro_multimeter](https://polyhaven.com/a/retro_multimeter), [clipboard](https://polyhaven.com/a/clipboard), [binder_notebook](https://polyhaven.com/a/binder_notebook), [vintage_spacecraft_instrument](https://polyhaven.com/a/vintage_spacecraft_instrument) | върху масата |
| [pipe_wrench](https://polyhaven.com/a/pipe_wrench), [combination_wrench](https://polyhaven.com/a/combination_wrench), [flathead_screwdriver](https://polyhaven.com/a/flathead_screwdriver) | табло с инструменти |
| [old_gas_mask](https://polyhaven.com/a/old_gas_mask) | на пода при героя |
| [metal_stool_02](https://polyhaven.com/a/metal_stool_02), [life_jacket](https://polyhaven.com/a/life_jacket), [metal_jerrycan](https://polyhaven.com/a/metal_jerrycan) | стая |

## Звуци: архив на USC (Craig Smith), Internet Archive, CC0
Лиценз: https://creativecommons.org/publicdomain/zero/1.0/

| Запис | Лента | Звук в играта |
|---|---|---|
| G45-15 Hornlike Sub Alarm | [GOLD TAPE 45](https://archive.org/details/GOLD_TAPE_45_Submarine_Effects) | аларма |
| G45-17 Hum in Conning Tower | същата | бръмчене след връщане на тока |
| G45-21 Submarine Interior General | същата | тих фон |
| G45-30 Submarine Hatch Opening | същата | врата |
| G31-03 Huge Metal Door, G31-15 Small Metal Door | [GOLD TAPE 31](https://archive.org/details/GOLD_TAPE_31_Doors) | врата, шкаф |
| G32-11 Sparks from Panel, G32-17 Electrical Buzz | [GOLD TAPE 32](https://archive.org/details/GOLD_TAPE_32_Electricity) | искри, връщане на тока, грешен код на сейфа |
| METLMvmt-GIRDERS Steel girders wrench and tear | [SSE Library METAL](https://archive.org/details/SSE_Library_METAL) | скърцане на корпуса |
| R16-30 Large Metal Squeak, R16-31 Metal Clank and Ring | [Red Library Metal](https://archive.org/details/Red_Library_Metal) | скърцане, лост |
| R10-56 Footsteps on Metal Staircase | [Red Library Footsteps 2](https://archive.org/details/Red_Library_Footsteps_2) | стъпки |

## Звуци: OpenGameArt, CC0
| Ресурс | Звук в играта |
|---|---|
| [100 CC0 metal and wood SFX](https://opengameart.org/content/100-cc0-metal-and-wood-sfx) | лост, бушон, вземане, копче на фенера, удари във врата и искра |

`Nerey/Tools/make_sounds.py` реже и смесва записите.

## Шрифт и части на Unreal Engine
| Ресурс | Източник | Лиценз |
|---|---|---|
| Шрифт Roboto (интерфейс и табели) | Unreal Engine 5.9 | Apache 2.0 |
| Куб за искрите, дима и простите форми на загадка 2 | Unreal Engine 5.9, `/Engine/BasicShapes` | Unreal Engine EULA |

## Собствена работа
| Ресурс | Как се прави |
|---|---|
| Корпус, врата, табло, бушони, лампи, тръби, кабели, шкафове, маса, сандък, часовник, ръка | `Nerey/Tools/models/make_models.py` (Blender) |
| Табели и скали на уредите | `Nerey/Tools/models/signs.py` |
