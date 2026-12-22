# TODO

Основная версия — английская: [TODO.md](TODO.md).

## Открыто

- Задать карту GPIO платы iHeater.
- Удалить код RFID, весов HX711, экрана, энкодера и hotplug юнитов.
- Создать меню iHeater: `src/menu/generator/gen_menu_v2.py` с `--num-units 1` и новым значением `--magic`.
- Добавить термистор стола и триггер по температуре стола.
- Выбрать тип устройства и product ID для OTA. Нужна правка `mqtt_contract.yaml` в `idryer-core`.
- Собрать iDryer Link с меню и `version.h` iHeater. Link сверяет свою major-версию с major-версией контроллера.
- Добавить поддержку OTA iHeater в портал и flasher-portal.
- Перед публикацией заменить симлинк `lib/idryer-core` на git submodule.
- Ошибка: смена целевой температуры из приложения не применяется к работающему режиму. Путь `commands/set` в `src/uart/uart_manager.cpp` пишет только в `menu.dry_temp[]` и не меняет цель контроллера.
