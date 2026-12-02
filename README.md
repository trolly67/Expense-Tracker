# Expense Tracker

Десктопное приложение для учёта личных доходов и расходов одного локального пользователя. Регистрация и авторизация не используются.

Приложение позволяет:

- добавлять, просматривать, редактировать и удалять доходы и расходы;
- создавать и удалять категории;
- видеть общий баланс, доходы и расходы на главном экране;
- смотреть последние операции и полную историю;
- строить статистику за выбранный месяц, включая расходы по категориям.

Данные хранятся в PostgreSQL. Суммы сохраняются без округления: в программе это целые копейки, в базе — `NUMERIC(12,2)`.

Месячная статистика запрашивается синхронно через сервис приложения. Фоновые потоки не используются.

Сборка и запуск рассчитаны на Ubuntu с графической сессией. В исходниках нет жёстко заданных путей Windows и локальных каталогов разработчика. Параметры подключения читаются из окружения и из файла `.env` в текущем каталоге.

## Технологии

- C++20
- FLTK 1.3 (`fltk-config`, пакет `libfltk1.3-dev`)
- PostgreSQL
- libpqxx 8
- CMake 3.16 или новее
- pkg-config
- Git

Исходное задание ориентировано на C++17. Код обращается к API libpqxx 8 (`pqxx::params`, `pqxx::row_ref`, `pqxx::field_ref`), а эта версия библиотеки требует C++20. Поэтому `CMakeLists.txt` включает C++20 и модуль pkg-config `libpqxx>=8`.

В Ubuntu 24.04 и 26.04 пакет `libpqxx-dev` из репозитория universe — это libpqxx 7.x. Его недостаточно. Ниже указано, откуда поставить libpqxx 8.

## Пакеты Ubuntu

Нужны компилятор, CMake, FLTK, клиентская библиотека PostgreSQL и сам сервер:

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config libfltk1.3-dev libpq-dev postgresql
```

`libfltk1.3-dev` ставит `fltk-config`, который использует `find_package(FLTK)`. Если в конкретном выпуске Ubuntu этого пакета нет, поставьте `libfltk1.4-dev`: CMake ищет ту же утилиту `fltk-config`.

Приложению нужен графический сеанс (`DISPLAY`). На машине без рабочего стола окно FLTK не откроется.

### libpqxx 8

Проверьте версию, которую видит pkg-config:

```bash
pkg-config --modversion libpqxx
```

Если команда сообщает `8` или выше, отдельный репозиторий не нужен. В Ubuntu 26.10 пакет universe уже содержит libpqxx 8. В Ubuntu 24.04 и 26.04 universe содержит 7.x, поэтому подключите репозиторий PostgreSQL (PGDG) и поставьте оттуда `libpqxx-dev`:

```bash
sudo apt install -y postgresql-common
sudo /usr/share/postgresql-common/pgdg/apt.postgresql.org.sh
sudo apt update
sudo apt install libpqxx-dev
pkg-config --modversion libpqxx
```

Ожидаемая версия — `8.x`. Пакет `libpqxx-dev` из PGDG заменяет заголовки 7.x и отдаёт модуль pkg-config `libpqxx`, который ищет CMake.

## PostgreSQL

Запустите сервер:

```bash
sudo service postgresql start
```

Создайте отдельную роль с паролем и базу, владельцем которой будет эта роль. Пароль придумайте локально. В команды ниже подставьте его вместо `choose_a_password`. Этот пароль не записывается в git.

```bash
sudo -u postgres psql -c "CREATE ROLE expense_user LOGIN PASSWORD 'choose_a_password';"
sudo -u postgres psql -c "CREATE DATABASE expense_tracker OWNER expense_user;"
```

На PostgreSQL 15 и новее создавать таблицы в схеме `public` может владелец базы. Поэтому `sql/init.sql` применяйте от имени `expense_user`, а не от `postgres`. `psql` спросит пароль:

```bash
psql -h localhost -U expense_user -d expense_tracker -f sql/init.sql
```

Скрипт рассчитан на пустую базу. Он создаёт:

- таблицу `categories` с проверкой непустого имени, типа `income`/`expense` и уникальности пары имя+тип;
- таблицу `transactions` с положительной суммой `NUMERIC(12,2)`, типом `income`/`expense` и внешним ключом на категорию (`ON DELETE RESTRICT`);
- индексы `transactions_date_idx` и `transactions_category_id_idx`;
- начальные категории: Salary, Other income, Scholarship, Food, Transport, Entertainment, Shopping, Utilities, Health, Other.

Повторный запуск на уже созданной схеме завершится ошибкой «relation already exists».

Проверка начальных данных:

```bash
psql -h localhost -U expense_user -d expense_tracker -c "SELECT name, type FROM categories ORDER BY type, name;"
```

Подключение приложения идёт по TCP (`DB_HOST=localhost`). В стандартном `pg_hba.conf` Ubuntu строка для `127.0.0.1/32` использует пароль (`scram-sha-256`). Пустой пароль приложение не принимает.

## Переменные окружения

Из корня репозитория:

```bash
cp .env.example .env
```

В `.env` укажите тот же пользователь, базу и пароль, которые создали выше:

```text
DB_HOST=localhost
DB_PORT=5432
DB_NAME=expense_tracker
DB_USER=expense_user
DB_PASSWORD=choose_a_password
```

`.env` записан в `.gitignore` и не должен попадать в коммит. `.env.example` содержит только имена переменных и заглушки.

При запуске программа читает `.env` из текущего каталога и переносит значения в окружение, если переменная ещё не задана. Уже заданные переменные окружения имеют приоритет. Обязательны все пять: `DB_HOST`, `DB_PORT`, `DB_NAME`, `DB_USER`, `DB_PASSWORD`.

## Сборка

Из корня проекта:

```bash
cmake -S . -B build
cmake --build build -j
```

Исполняемый файл: `build/expense_tracker`. Каталог `build/` в git не входит.

Если CMake пишет, что не найден `libpqxx>=8`, в системе стоит libpqxx 7. Вернитесь к разделу про PGDG и снова проверьте `pkg-config --modversion libpqxx`.

## Запуск

Запускайте из корня проекта, чтобы открылся файл `.env`:

```bash
./build/expense_tracker
```

Если PostgreSQL недоступен, пароль неверный или обязательная переменная не задана, приложение показывает диалог с текстом ошибки и завершается с кодом 1.

## Возможности интерфейса

- **Dashboard** — баланс, общие доходы, общие расходы, последние операции, кнопки добавления дохода и расхода.
- **Transactions** — таблица операций, добавление, редактирование, удаление и обновление списка.
- **Categories** — список категорий, создание и удаление. Категорию с существующими операциями удалить нельзя.
- **Statistics** — доходы, расходы, баланс и расходы по категориям за выбранные месяц и год.

После каждого изменения соответствующие разделы обновляются. Некорректный ввод и ошибки операций показываются диалогом FLTK.

## Что проверить на Ubuntu

1. `pkg-config --modversion libpqxx` печатает версию 8 или выше.
2. `cmake -S . -B build` и `cmake --build build -j` завершаются без ошибок.
3. После `sql/init.sql` в базе есть обе таблицы, ограничения, оба индекса и десять начальных категорий.
4. Приложение, запущенное из корня репозитория, открывает окно и показывает эти категории.
5. Добавление, изменение и удаление дохода и расхода обновляют баланс и список операций.
6. Новая категория сохраняется. Категория, на которую ссылается операция, не удаляется.
7. Статистика за текущий месяц учитывает добавленные операции.
8. Неверный `DB_PASSWORD` даёт диалог ошибки и код выхода 1, без аварийного завершения.
9. В git нет файла `.env`, каталога `build/` и локального пароля.
