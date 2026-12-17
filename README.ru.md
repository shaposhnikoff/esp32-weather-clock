<h1 align="center">ESP32-S3 Weather Clock</h1>

<p align="center"><b>Крупные цифровые часы с датой, погодой и уровнем Wi-Fi для платы Waveshare ESP32-S3 с RGB-дисплеем 1024 x 600.</b></p>

<p align="center">
  <img src="https://img.shields.io/badge/MCU-ESP32--S3-E7352C?logo=espressif&logoColor=white" alt="ESP32-S3">
  <img src="https://img.shields.io/badge/ESP--IDF-5.5.0-E7352C?logo=espressif&logoColor=white" alt="ESP-IDF 5.5.0">
  <img src="https://img.shields.io/badge/PlatformIO-6.1.18-F5822A?logo=platformio&logoColor=white" alt="PlatformIO 6.1.18">
  <img src="https://img.shields.io/badge/LVGL-8.3.11-343839" alt="LVGL 8.3.11">
  <img src="https://img.shields.io/badge/Python-3.12-3776AB?logo=python&logoColor=white" alt="Python 3.12">
</p>

<p align="center">
  <a href="README.md">EN</a> | <b>RU</b> | <a href="README.ua.md">UA</a>
  &nbsp;·&nbsp; <a href="#оборудование">Оборудование</a>
  &nbsp;·&nbsp; <a href="#быстрый-старт">Быстрый старт</a>
  &nbsp;·&nbsp; <a href="#настройка">Настройка</a>
  &nbsp;·&nbsp; <a href="#тесты">Тесты</a>
  &nbsp;·&nbsp; <a href="docs/board-reference.md">Заметки о плате</a>
</p>

![Циферблат, отрисованный нативным превью LVGL](docs/screenshots/clock-digital.png)

<p align="center"><sub>Снимок настоящего LVGL-интерфейса из нативного рендерера, а не фото платы. Тестовые данные: пятница, 20 ноября 2026, 20:11:13, 4° и пасмурно.</sub></p>

## Почему эти часы

- **Один файл настроек, никаких настроек во время работы.** Параметры Wi-Fi, времени, дисплея и погоды задаются в одном TOML-файле. Он проверяется перед каждой сборкой и превращается в неизменяемые C-константы. Меню настроек, переопределения через NVS, команд по serial и удалённой настройки нет.
- **Утилиты не раскрывают секреты.** Ошибки валидации не выводят пароль, а приватный TOML, сгенерированные заголовки и образы прошивки исключены из git.
- **Интерфейс не ждёт сеть.** Wi-Fi, NTP и HTTPS-запросы погоды работают в отдельных задачах FreeRTOS. После первой синхронизации NTP часы продолжают идти при пропадании Wi-Fi.
- **Превью и тесты на компьютере.** Тот же код интерфейса LVGL рендерится на хосте, а пиксельные проверки покрывают шкалу секунд, сброс минуты, полночь и оба формата времени.
- **Зафиксированные версии.** Версии Python, PlatformIO, платформы espressif32, ESP-IDF и LVGL закреплены, `uv.lock` и `dependencies.lock` лежат в репозитории.

## Возможности

- Крупные цифры ЧЧ:ММ (Barlow Condensed Light, 448 px) и неподвижное оранжевое двоеточие.
- Аналоговый циферблат по выбору (`face = "analog"`): прямоугольный циферблат на весь экран под верхней строкой, часовая, минутная и оранжевая секундная стрелки в той же палитре. Нижней шкалы и счётчика секунд в этом режиме нет.
- Три текстовых циферблата: `calendar` (листок отрывного календаря с восходом, закатом и долготой дня, рассчитанными по координатам из конфига, и временем цифрами и словами «как говорят»), `poster` (время прописью крупными буквами, вместе с секундами) и `terminal` (сеанс в консоли: `date`, крупные часы `watch` и погода). Слова на языке из `locale`: русском, украинском или английском.
- Шкала из 60 делений: на секунде N ровно N делений оранжевые, на :00 шкала очищается. Справа отдельный счётчик секунд.
- День недели и дата на русском, украинском или английском.
- Текущая температура и описание погоды от [Open-Meteo](https://open-meteo.com/) (описания на английском).
- Индикатор Wi-Fi по реальному RSSI.
- Анимация перелистывания 350 мс для изменившихся цифр часов; цифры минут меняются сразу.
- 24- или 12-часовой формат (в 12-часовом режиме показываются 01..12).
- Яркость 0..100. Значения между 0 и 100 реализованы программным ШИМ около 100 Гц на ключе подсветки.
- До получения времени по NTP на экране прочерки; вместо отсутствующей или устаревшей погоды тоже прочерки.

<table>
  <tr>
    <td align="center"><img src="docs/screenshots/clock-waiting.png" alt="Ожидание NTP" width="400"><br><sub>Ожидание NTP</sub></td>
    <td align="center"><img src="docs/screenshots/clock-midnight.png" alt="Полночь, украинская локаль" width="400"><br><sub>Полночь, украинская локаль</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/flip-upper.png" alt="Перелистывание часа, верхняя фаза" width="400"><br><sub>Перелистывание часа, верхняя фаза</sub></td>
    <td align="center"><img src="docs/screenshots/flip-lower.png" alt="Перелистывание часа, нижняя фаза" width="400"><br><sub>Перелистывание часа, нижняя фаза</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/clock-analog.png" alt="Аналоговый циферблат" width="400"><br><sub><code>face = "analog"</code></sub></td>
    <td align="center"><img src="docs/screenshots/clock-calendar.png" alt="Отрывной календарь" width="400"><br><sub><code>face = "calendar"</code></sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/clock-poster.png" alt="Плакат" width="400"><br><sub><code>face = "poster"</code></sub></td>
    <td align="center"><img src="docs/screenshots/clock-terminal.png" alt="Терминал" width="400"><br><sub><code>face = "terminal"</code></sub></td>
  </tr>
</table>

## Оборудование

- Плата семейства Waveshare ESP32-S3-Touch-LCD-5 с RGB-панелью **1024 x 600**. На проверенной плате маркировка ESP32-S3-Touch-LCD-5, но её панели нужен режим 1024 x 600; в режиме 800 x 480 появлялись вертикальные полосы.
- Используйте профиль платы `waveshare-esp32-s3-touch-lcd-5b` (он задан по умолчанию в `platformio.ini` и в примере конфигурации). Имя обозначает режим панели, а не отдельно проверенную ревизию PCB.
- 16 МБ flash и октальная PSRAM, как указано в `platformio.ini` и `sdkconfig.defaults`.
- Расширитель ввода-вывода CH422G (I2C на SDA 8 / SCL 9) управляет сбросом LCD и подсветкой.
- Сенсор и RTC не используются. При каждой загрузке часы ждут NTP.

Тайминги панели, источники распиновки и настройки кэша описаны в [docs/board-reference.md](docs/board-reference.md).

## Быстрый старт

Нужны [uv](https://docs.astral.sh/uv/) и компилятор C (для нативных тестов). uv ставит Python 3.12, PlatformIO Core 6.1.18 и остальные утилиты из `uv.lock`. Первая сборка скачивает espressif32 6.12.0, ESP-IDF 5.5.0 и LVGL 8.3.11. Сгенерированные шрифты уже в репозитории, npm нужен только для их перегенерации.

```sh
uv sync --frozen
cp clock.config.example.toml clock.config.toml
chmod 600 clock.config.toml
# Впишите в clock.config.toml данные своей сети Wi-Fi.
make validate
make build
```

Прошивка и просмотр лога:

```sh
make ports
make deploy PORT=/dev/cu.usbmodem21211201
make monitor PORT=/dev/cu.usbmodem21211201
```

Замените порт из примера на порт своего устройства. `deploy` проверяет конфигурацию, собирает и загружает прошивку; `build` сам по себе плату не трогает, а `deploy` требует явно указанного порта. В логе обновления Wi-Fi, NTP и погоды видны раздельно. Первое валидное время и каждая смена минуты появляются сразу; последующие смены цифр часа анимируются.

`make help` показывает все цели. `CONFIG=path/to/file.toml` выбирает другой файл конфигурации.

> [!WARNING]
> Результаты сборки содержат ваши данные Wi-Fi. Никогда не публикуйте приватный TOML, сгенерированные заголовки, образы прошивки и дампы flash.

## Настройка

Все параметры приложения задаются в `clock.config.toml` (начните с [clock.config.example.toml](clock.config.example.toml)). Проверка выполняется перед сборкой и загрузкой. Любое изменение требует пересборки и повторной загрузки.

| Раздел | Параметры |
| --- | --- |
| корень | `board`: проверенный программный профиль 5B |
| `wifi` | `ssid`, `password`; пустой пароль означает открытую сеть |
| `time` | `ntp_servers`: 1..3 хоста; `sync_interval_seconds`: 60..86400 |
| `time` | `timezone`: `Europe/Kyiv`, `Etc/UTC` или `UTC`; `format`: `24h` или `12h` |
| `time` | `locale`: `ru_RU`, `uk_UA` или `en_US`; язык дня недели и месяца |
| `display` | `brightness`: целое 0..100; автоматического отключения экрана нет. `face`: `digital` (по умолчанию), `analog`, `calendar`, `poster` или `terminal` |
| `weather` | `latitude`: -90..90; `longitude`: -180..180 |
| `weather` | `update_seconds`: 60..86400; `request_timeout_ms`: 1000..60000 |
| `weather` | `stale_after_seconds`: 60..604800 |

Замечания:

- По умолчанию погода для Киева, 50.45 / 30.523. Запросы начинаются только после готовности Wi-Fi и NTP.
- Если запрос не удался, прежнее значение остаётся на экране, пока оно не старше `stale_after_seconds`; потом вместо погоды показываются прочерки.
- Яркость 0 означает выключено, 100 означает постоянно включено. Промежуточные значения дают программный ШИМ через ключ CH422G; реальное мерцание и скважность на железе не измерялись.

## Как это работает

```text
clock.config.toml -> validate -> private C header -> PlatformIO build -> explicit deploy
                                                                            |
boot -> panel + backlight -> dashes on screen
     -> Wi-Fi/NTP worker -> UTC valid -> local time -> UI updates (flip, seconds scale)
                         -> weather task (HTTPS, Open-Meteo) -> snapshot -> UI
```

- **Время.** Отдельная задача переподключает Wi-Fi (задержка 1, 2, 4 ... 60 с, сброс после получения IP) и перезапускает SNTP. Время считается валидным только после настоящего колбэка синхронизации SNTP; затем интерфейс переводит UTC в местное время по заданной POSIX-зоне.
- **Погода.** Отдельная задача ждёт Wi-Fi и NTP, затем обращается к Open-Meteo по HTTPS и проверяет сервер через пакет сертификатов ESP. Ответ ограничен 4095 байтами и проверяется: температура, целый код WMO, целая метка времени UTC. Погода не сохраняется в NVS.
- **Интерфейс.** LVGL перерисовывает только изменившиеся поля. Глифы в RGB565 кэшируются, по одному холсту на цифру; при перелистывании часа старая верхняя половина складывается за 175 мс, новая нижняя раскрывается за 175 мс.

Подробнее: [запуск и фоновые задачи](docs/diagrams/clock-flow.md), [переходы циферблата](docs/diagrams/digital-face-flow.md), [служба времени](docs/time-service.md), [геометрия интерфейса и шрифты](docs/ui-design.md). Документы в `docs/` на английском.

## Структура проекта

```text
src/
  main.c                 запуск и цикл LVGL
  board.c                панель, сброс через I2C/CH422G и подсветка
  network_time.c         фоновое переподключение Wi-Fi и NTP
  clock_ui.c, flip_digit.c   циферблат и перелистывание часа
  clock_faces.c          calendar, poster, terminal
  clock_words.c, clock_sun.c числа словами и фразы; восход и закат
  clock_weather*.c       HTTPS-задача погоды и ограниченный разбор JSON
  fonts/                 сгенерированные шрифты LVGL и их лицензии OFL
tools/
  clockctl.py, config.py проверка конфигурации, приватный заголовок, сборка и загрузка
  verify_build.py        проверка чистой сборки из копии исходников
  device_check.py        проверка загрузки по USB serial: NTP + погода
  preview/               нативный рендер того же кода интерфейса
  generate_fonts.sh      перегенерация шрифтов (lv_font_conv)
tests/                   тесты конфигурации, часового пояса, сети и погоды
boards/                  описания плат для PlatformIO
docs/                    заметки о плате, дизайн, проверки, диаграммы, скриншоты
```

## Тесты

```sh
make test          # pytest + нативные тесты Wi-Fi/NTP и разбора погоды
make lint          # ruff
make preview       # нативный рендер LVGL с пиксельными проверками
make verify-build  # чистая сборка; проверяет, что изменение TOML пересобирает образ
```

Сначала один раз соберите прошивку, чтобы установились закреплённые SDK и LVGL. Если пакеты PlatformIO лежат в нестандартном месте, для нативного теста погоды задайте `CJSON_DIR` как путь к каталогу `framework-espidf/components/json/cJSON`.

Что проверяется:

- Строгая проверка конфигурации без раскрытия секретов в ошибках, правила часового пояса.
- Восстановление сети на подделке слоя FreeRTOS/ESP-IDF: одного Wi-Fi недостаточно для валидного времени, задержка переподключения, перезапуск SNTP.
- Некорректные ответы погоды через рабочий парсер на cJSON.
- Отрисованные пиксели: растущие секунды, сброс минуты, постоянное двоеточие, полночь, оба формата времени, отсутствие перерисовки при тех же значениях.

Если плата подключена, `uv run python -m tools.device_check <port>` перезагружает её и ждёт в логе serial и синхронизацию NTP, и обновление погоды. Прошивку эта команда не записывает. Полная запись проверок на хосте и на железе: [docs/verification.md](docs/verification.md).

## Благодарности и лицензия

- Данные о погоде: [Open-Meteo](https://open-meteo.com/) ([документация API](https://open-meteo.com/en/docs)), лицензия [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Температура округлена и получена из модели, это не показания местного датчика.
- Шрифты: Barlow Condensed Light и Roboto Condensed, лицензия SIL Open Font License. Тексты лицензий лежат в [src/fonts/](src/fonts/).
- Распиновка платы и тайминги панели взяты из официальных примеров Waveshare для ESP32-S3-Touch-LCD-5; см. [docs/board-reference.md](docs/board-reference.md).

Файла лицензии на собственный исходный код проекта в репозитории пока нет.
