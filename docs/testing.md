# Сборка и проверки

[← README](../README.md)

## Основная проверка

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

CTest запускает два набора. C++-проверки не используют `assert`, поэтому работают
и в Release. Python-сценариям достаточно стандартной библиотеки. Временные базы
и выгрузки создаются за пределами пользовательского журнала и удаляются после теста.

| Набор | Покрытие |
| --- | --- |
| `core_and_storage` | Числа, NaN/inf, русский регистр, UTF-8, CSV, средние и фильтры, порядок попыток, ID, сохранение/загрузка, несовместимые и повреждённые базы, откат SQL-транзакции, старая схема |
| `cli_integration` | Справка и демонстрация без файлов, аргументы, демозаполнение, повторный запуск, CSV и кириллические пути, создание/удаление сущностей, неверный ввод, EOF, ошибки экспорта и базы |

## Санитайзеры: Clang, Linux/macOS

```bash
cmake -S . -B build-sanitize -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build-sanitize --parallel
ctest --test-dir build-sanitize --output-on-failure
```

## Автоматизация

GitHub Actions собирает Release и запускает тесты на Ubuntu, Windows (MSVC)
и macOS. На Windows дополнительно проверяется старый путь `build.bat`.
Отдельная Ubuntu-задача запускает AddressSanitizer и UndefinedBehaviorSanitizer.
Официальные Actions зафиксированы по SHA коммитов.

Каждая успешная платформенная сборка формирует ZIP через CPack. При публикации
тега `v*` релиз создаётся только после успешного завершения всех сборок и
санитайзеров. К архивам прикладывается `SHA256SUMS.txt`.

Локальное создание архива:

```bash
cmake --build build --config Release
cd build
cpack -C Release
```

Готовый архив предназначен для той ОС и архитектуры, на которой он собран;
CPack не выполняет кросс-компиляцию. Linux-архив может зависеть от версии системной
C/C++-библиотеки. Если он не запускается на старой системе, соберите исходники там.

## Обновление примера вывода

```bash
python3 scripts/render_preview.py ./build/cpp-gradebook
```

Скрипт запускает `--demo`, сохраняет текст и строит SVG из фактического вывода.
Проверьте превью после изменения колонок, подписей или демонстрационных данных.
