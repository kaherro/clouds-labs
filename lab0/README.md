# lab0

Простое приложение, позволяющее добавлять различные предметы в список желаемого (вишлист). При добавлении указываются название, ссылка, цена и возможна заметка. Также предметы можно удалять из списка. 

Весь функционал и интерфейс приложения можно увидеть на одном скриншоте: 
![Альтернативный текст](/lab0/imgs/demo.png)


## Архитектура

```
Браузер (frontend/index.html + script.js)
        │  fetch('/api/items')  — относительные пути
        ▼
Бэкенд Crow (backend/main.cpp)  :8080
        │  libpqxx (SQL)
        ▼
PostgreSQL (сервис db в docker-compose.yml)
```

- **Фронтенд** обращается к API по относительным путям `/api/*`. 
- **Бэкенд** создаёт таблицу `items` при старте (`CREATE TABLE IF NOT EXISTS`) и
  предоставляет REST API. Конфигурация целиком берётся из переменных окружения.
- **БД** — PostgreSQL (в `docker-compose.yml`).

Таблица `items`:

| поле       | тип                        |
|------------|----------------------------|
| id         | SERIAL PRIMARY KEY         |
| title      | TEXT NOT NULL              |
| url        | TEXT                       |
| price      | NUMERIC(10,2)              |
| note       | TEXT                       |
| created_at | TIMESTAMPTZ DEFAULT now()  |

## Структура проекта

```
lab0/
├── backend/
│   ├── main.cpp          # весь бэкенд
│   └── CMakeLists.txt    # сборка, зависимости, путь до frontend
├── frontend/
│   ├── index.html        
│   ├── style.css         
│   └── script.js         
├── docker-compose.yml    # только PostgreSQL 
├── .env.example          # шаблон конфигурации
├── .gitignore
└── README.md
```

## Зависимости

- Компилятор C++17, CMake 3.16+.
- **libpqxx** (клиент PostgreSQL для C++) и **libpq**.
- **Crow** (HTTP-фреймворк) и **nlohmann/json**.
- Docker и Docker Compose - для запуска PostgreSQL.

Установка на Ubuntu 24.04:

```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config libpqxx-dev libpq-dev
```

## Конфигурация

Все параметры берутся из переменных окружения. Скопируйте шаблон и при
необходимости измените значения:

```bash
cp .env.example .env
```

| Переменная   | По умолчанию | Назначение          |
|--------------|--------------|---------------------|
| `DB_HOST`    | 127.0.0.1    | хост PostgreSQL     |
| `DB_PORT`    | 5433         | порт PostgreSQL     |
| `DB_NAME`    | wishlist     | имя базы данных     |
| `DB_USER`    | wishlist     | пользователь БД     |
| `DB_PASSWORD`| wishlist     | пароль БД           |
| `APP_PORT`   | 8080         | порт бэкенда        |




## Запуск

### 1. Поднять PostgreSQL

```bash
docker compose up -d
```


### 2. Собрать бэкенд

```bash
cd backend
mkdir build && cd build
cmake .. 
make
```

При первой сборке CMake скачает Crow, asio и nlohmann/json.

### 3. Запустить бэкенд

Загрузите переменные из `.env` в окружение и запустите бинарник:

```bash
cd lab0
./backend/build/wishlist_backend
```


### 4. Открыть фронтенд

Откройте в браузере:

```
http://localhost:8080/
```

Бэкенд сам раздаёт `frontend/index.html`, `style.css` и `script.js`.
