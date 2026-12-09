# lab2

В этой лабе нужно было запустить вишлист из lab0 через Docker Compose. В lab0 через Docker запускалась только база. Здесь фронтенд, бэкенд и PostgreSQL запускаются одной командой.

## Архитектура

- **Фронтенд**. Nginx отдаёт HTML, CSS и JS на порту 8080. Запросы к `/api/*` он передаёт бэкенду.
- **Бэкенд**. Crow принимает запросы и обращается к PostgreSQL через libpqxx.
- **БД**. PostgreSQL хранит записи в томе `pgdata`. Фронтенд и бэкенд подключены к сети `web`, а бэкенд и БД к сети `data`. Из контейнера фронтенда к базе напрямую обратиться нельзя.

### 1. Два Dockerfile для бэкенда

В `Dockerfile.bad` сначала копируется весь проект, потом ставятся пакеты и собирается бэкенд. Из-за этого после правки `main.cpp` Docker снова ставит пакеты. Компилятор и файлы сборки остаются внутри образа, а приложение запускается от `root`. Базовый образ указан плавающим тегом `debian:bookworm`.

В `Dockerfile` сборка вынесена в отдельный этап. В итоговый образ попадают бинарник, библиотеки для запуска и статика. В обоих этапах используется `debian:12.12-slim`. Пакеты и CMake-зависимости идут до копирования `main.cpp`, так что при правке кода Docker может взять эти слои из кеша. Индексы APT удаляются после установки пакетов. Приложение запускается от пользователя `wishlist`.

Оба Dockerfile используют `.dockerignore`, чтобы в контекст сборки не попадали локальные сборки, архивы и файлы окружения. Проверка `HEALTHCHECK` вызывает `/api/items`. Чтобы вернуть список, бэкенд должен подключиться к БД.

### 2. Запуск

Команды выполняются из папки `lab2` в PowerShell с Docker в режиме Linux-контейнеров.

```powershell
docker compose up -d --build --wait
docker compose ps
curl.exe -fsS http://localhost:8080/
curl.exe -fsS http://localhost:8080/api/items
docker compose exec -T backend whoami
docker build -f Dockerfile.bad -t wishlist-backend:bad .
docker image inspect wishlist-backend:bad wishlist-backend:good --format '{{json .RepoTags}} {{.Size}} bytes'
```

Сайт открывается на [localhost:8080](http://localhost:8080/). Если порт занят, перед запуском можно задать `$env:WEB_PORT = '8081'` и дальше использовать 8081 в запросах. Для отчёта нужны вывод `docker compose ps`, размеры двух образов и результат `whoami`. В хорошем контейнере ожидается `wishlist`.

### 3. Пересборка после правки

Для замера сначала собираются оба образа командами выше. Затем скрипт меняет одну строку лога в `main.cpp`, замеряет обе пересборки и возвращает исходный файл.

```powershell
$path = (Resolve-Path backend/main.cpp).Path
$original = [IO.File]::ReadAllBytes($path)
$source = [Text.Encoding]::UTF8.GetString($original)
$edited = $source.Replace('server listening on', 'server now listening on')
if ($edited -eq $source) { throw 'Benchmark line missing' }
try {
    [IO.File]::WriteAllText($path, $edited)
    foreach ($variant in @('bad', 'good')) {
        $dockerfile = if ($variant -eq 'bad') { 'Dockerfile.bad' } else { 'Dockerfile' }
        $elapsed = Measure-Command {
            docker build --progress=plain -f $dockerfile -t "wishlist-backend:${variant}-edited" . | Out-Host
            if ($LASTEXITCODE -ne 0) { throw "Build failed for $variant" }
        }
        '{0}: {1:N2} s' -f $variant, $elapsed.TotalSeconds
    }
} finally {
    [IO.File]::WriteAllBytes($path, $original)
}
```

В выводе сборки нужно посмотреть, где появился `CACHED`. У хорошего образа кеш должен сработать для установки пакетов и настройки CMake. У плохого эти шаги идут после `COPY . .`, поэтому выполняются снова. В отчёт идут оба времени пересборки и скриншот вывода.

### 4. Проверка тома и сетей

Сначала добавляется запись через API. Дальше контейнер PostgreSQL удаляется и создаётся заново. Запись должна остаться в списке, потому что том `pgdata` при удалении контейнера сохраняется.

```powershell
$base = 'http://localhost:8080'
$title = "Lab 2 persistence $(Get-Date -Format s)"
$item = Invoke-RestMethod -Method Post -Uri "$base/api/items" -ContentType 'application/json' -Body (@{title=$title} | ConvertTo-Json)
$item

$old = docker compose ps -q db
docker compose stop db
docker rm $old
docker compose up -d --wait
docker compose ps -q db

$saved = Invoke-RestMethod "$base/api/items" | Where-Object { $_.id -eq $item.id -and $_.title -eq $title }
if (!$saved) { throw 'Record missing after recreation' }
$saved

docker compose exec -T frontend wget -qO- http://backend:8080/api/items
docker compose exec -T frontend nc -w 3 db 5432
"DNS probe exit code: $LASTEXITCODE"

$db = docker compose ps -q db
$dbIp = docker inspect $db --format '{{range .NetworkSettings.Networks}}{{.IPAddress}}{{end}}'
docker compose exec -T frontend nc -w 3 $dbIp 5432
"TCP probe exit code: $LASTEXITCODE"
```

Для проверки сети из фронтенда идёт один запрос к бэкенду и две попытки подключиться к PostgreSQL. Запрос к бэкенду должен пройти. Для БД проверяются и имя `db`, и IP, чтобы проверить само соединение даже в обход DNS. На скриншотах нужны два ID контейнера БД, сохранившаяся запись и вывод сетевых проверок.

## Результаты проверок

По выводу `docker compose ps` все три сервиса работают и имеют статус `healthy`: `frontend`, `backend` и `db`. Фронтенд открыт на `127.0.0.1:8080`.

| Образ | Размер по `docker image inspect` |
|---|---:|
| `wishlist-backend:bad` | 1 477 835 129 байт |
| `wishlist-backend:good` | 132 160 389 байт |

Хороший образ занимает примерно 9% от размера плохого. В финальный этап не попадают компилятор, заголовки и файлы сборки.

После правки одной строки `Dockerfile.bad` пересобрался за **128,56 с**, а `Dockerfile` — за **16,88 с**. В этом замере команда сборки хорошего образа заняла примерно в 7,6 раза меньше времени. Установка пакетов и настройка CMake стоят до копирования `main.cpp`, поэтому изменение файла не сбрасывает эти слои.

`whoami` в контейнере бэкенда вывел `wishlist`. После пересоздания контейнера PostgreSQL API вернул ту же запись с `id=1` и заголовком `Lab 2 persistence 2026-12-08T06:40:03`.

Из контейнера фронтенда запрос к бэкенду вернул эту запись. Обращение к PostgreSQL по имени `db` завершилось ошибкой `nc: bad address 'db'`. Прямое подключение по IP тоже завершилось с кодом 1.

### 5. Перезапуск PostgreSQL (со звёздочкой)

При старте бэкенд ждёт, пока `pg_isready` подтвердит готовность БД. Для проверки PostgreSQL останавливается изнутри контейнера через `pg_ctl`. После выхода процесса Docker перезапускает контейнер по правилу `unless-stopped`. Бэкенд открывает соединение с базой при каждом запросе, поэтому после восстановления базы может ответить без своего перезапуска.

```powershell
$db = docker compose ps -q db
$backend = docker compose ps -q backend
docker inspect $db --format 'before={{.RestartCount}}'
docker compose exec -T -u postgres db pg_ctl -D /var/lib/postgresql/data -m fast -W stop
for ($i = 0; $i -lt 30; $i++) {
    $state = docker inspect $db --format '{{.RestartCount}} {{.State.Health.Status}}'
    $state
    if ($state -match '^[1-9][0-9]* healthy$') {
        curl.exe -fsS --max-time 4 "$base/api/items"
        if ($LASTEXITCODE -eq 0) { break }
    }
    Start-Sleep -Seconds 1
}
docker inspect $db --format 'after={{.RestartCount}}'
"Backend unchanged: $($backend -eq (docker compose ps -q backend))"
```

В выводе нужно сравнить `RestartCount` до и после. Для отчёта также нужны ID бэкенда до и после проверки и ответ `curl` после восстановления.

### 6. Лимиты CPU и памяти (со звёздочкой)

Лимиты вынесены в `compose.limits.yaml`. Для нагрузки можно запустить в другом терминале `hey -z 30s -c 20 http://localhost:8080/api/items`. Сначала проверяется маленький лимит CPU.

```powershell
$env:BACKEND_CPUS = '0.05'
$env:BACKEND_MEMORY = '256m'
docker compose -f compose.yaml -f compose.limits.yaml up -d --wait
$container = docker compose ps -q backend
docker exec $container cat /sys/fs/cgroup/cpu.stat
docker stats
```

Если после нагрузки в `cpu.stat` вырос `nr_throttled`, контейнер упирался в лимит CPU. Для проверки памяти в отдельном терминале запускается `docker events --filter event=oom`. Дальше нужно задать `$env:BACKEND_MEMORY = '16m'` и повторить запуск Compose и нагрузку. Если OOM не появился, лимит можно понизить ещё.

Для повторного прогона можно начать с `$env:BACKEND_CPUS = '0.50'` и `$env:BACKEND_MEMORY = '256m'`. В отчёт идут фактические лимиты, `docker stats` под нагрузкой и результаты обоих прогонов.

#### Результаты проверок со звёздочкой

- **Перезапуск PostgreSQL.** Счётчик перезапусков вырос с 0 до 1, база вернулась в состояние `healthy`. Скрипт проверил, что ID контейнера бэкенда остался прежним. API снова вернул сохранённую запись с `id=1`.

![Вывод проверки](imgs/03-postgres-restart.png)

- **Лимит CPU.** При лимите 0,05 CPU счётчик `nr_throttled` вырос с 36 до 201. Все 96 запросов получили HTTP 200.

![Вывод проверки](imgs/04-cpu-limit.png)

- **Лимит памяти.** В первом прогоне при 16, 8 и 6 МиБ событий OOM не было. В отдельном прогоне Docker зарегистрировал `container oom` 8 декабря в 17:58:38 МСК. В серии из десяти HTTP-ответов был один 502, после которого все семь ответов были 200. Точное значение лимита для этого события в доступном фрагменте вывода отсутствует.

![Проверка лимитов памяти и финальная нагрузка](imgs/05-memory-and-final-load.png)

![Фрагмент с OOM и HTTP-кодами](imgs/06-oom-and-http-recovery.png)

- **Финальная нагрузка.** При лимитах 0,50 CPU и 256 МиБ все 576 запросов получили HTTP 200. После прогона все три сервиса были `healthy`.

![Статус Compose](imgs/02-compose-status.png)

PNG содержат фрагменты сохранённого вывода. Основные проверки показаны ниже.

![Результаты основных проверок](imgs/01-basic-checks.png)

