# Как всё воспроизвести и проверить

Все команды выполняются из корня этого репозитория.

---

## 1. Что нужно установить

| Программа | Зачем нужна |
|---|---|
| **Linux / WSL Ubuntu 22.04 x86_64** (или Windows x64) | Основная среда сборки и запуска |
| **GCC и G++ (с поддержкой C++17)** | Сборка быстрого ядра на C++17 и проверочных утилит |
| **Node.js x64 ≥ 22.13 (рекомендуется 24 LTS)** | Сервер, потоки поиска, SQLite (`node:sqlite`) и `npm test` |
| **Python 3.10+ (без `-O` и без `PYTHONOPTIMIZE`)** | Проверочные скрипты и сборка автономного HTML |

> **Важно про Python:** не используйте флаг `-O` и переменную `PYTHONOPTIMIZE` — проверки опираются на `assert`.

Проверить Node.js:
```bash
node -e "const [M,m]=process.versions.node.split('.').map(Number); console.log(process.versions.node); require('node:sqlite'); if(M<22||(M===22&&m<13)) process.exit(1)"
```
*(В Windows файл [`find_node.cmd`](../find_node.cmd) сам ищет подходящий `node.exe`.)*

---

## 2. Проверка стартовых баз и сборка ядра 7.4.0

В папке `transfer/` уже лежат проверенные архивы запретов и систем уравнений. Убедитесь, что они не повреждены:

```bash
sha256sum transfer/v4.bin transfer/knowledge.gz transfer/deletions64.bin
# Ожидается:
# 4175085538771b68542240f426babb86e78d754ace5a9c3202113fdb02f40a2f  transfer/v4.bin
# ae2c8db88aba551a1885cd52d3c17a2c21e653db78bc4e6e8e971581fe2492ca  transfer/knowledge.gz
# e48b0fa3cdd8a28d750358d935a1daf92e6ec27f374618a63ed1b1e97baff137  transfer/deletions64.bin
```

Сборка нативного модуля C++17 (внешние npm-пакеты не требуются):

```bash
npm run build
```

---

## 3. Запуск тестов

```bash
npm test
```

Ключевые проверки:
- `node lab73/match74.cjs` — сверка Trie-индекса (`apply74::Matcher` и `finalStep`) с эталонным полным перебором всех переименований и порядков добавления 5 пар.
- `node lab73/share74.cjs` — многопоточный тест загрузки из SQLite, публикации нового правила на лету и отката.
- `node lab73/learning.cjs`, `node lab73/test.cjs`, `node lab73/memory.cjs` — обучение, проверка блоков `blocks73` и память.
- `node lab72/smoke.cjs`, `node lab72/test.cjs`, `npm run test:tree`, `node offline/test.cjs`, `node lab7/legacy.cjs` — обход по столбцам, пауза/возобновление и регрессия.

### Проверки без Node.js

```bash
# Независимая проверка фильтра двух смежных классов:
python3 -B lab72/check_cosets.py

# Проверка формул таблицы нижних границ L(s) и градуировок (262 144 маски, 162 687 образцов):
g++ -std=c++17 -O2 -Wall -Wextra -fsanitize=undefined proofs/thresholds64/audit.cpp -o /tmp/kap-audit
/tmp/kap-audit
```

---

## 4. Запуск сервера и веб-панели

**Linux / WSL:**
```bash
./start_cluster.sh
```
Откройте `http://127.0.0.1:8902/`. Чтобы принудительно включить универсальный обход по столбцам, задайте `KAP_FRONTIER=1 ./start_cluster.sh`.

**Windows:** запустите [`start_ram.cmd`](../start_ram.cmd).

**Автономный HTML (без C++ и Node.js):** пересобрать можно командой
```bash
python3 -B offline/build.py /tmp/Kaplansky_Turbo.html
```

---

## 5. Проверка доказательств исключённых размеров

### 5.1. `3×4…3×36`, `4×14`, `4×15` и `5×12`

Быстрая проверка сохранённых журналов:
```bash
python3 -B proofs/thresholds64/check.py
python3 -B proofs/geometry64/check.py
bash proofs/four/check.sh
python3 -B proofs/audit4/check.py
bash proofs/noCommon/check.sh
bash proofs/twoCenters/check.sh
bash proofs/auditCenters/check.sh
python3 -B proofs/auditAP/check.py
python3 -B proofs/auditAP/trace.py
```

Полный повтор вычислений (занимает часы CPU):
- `python3 -B proofs/thresholds64/check.py --repeat --only 14 --workers 3` (повторить `4×14`; без `--only 14` — все 19 размеров).
- `WORKERS=4 bash proofs/twoCenters/check.sh --full` (все `604` орбиты `5×12`).

### 5.2. Аудит `6×10`

Без Node.js — нужны только `python3` и `g++`:
```bash
cd proofs/six_by_ten_audit
python3 -I -B independent.py --root 3.30.030.0030 --output /tmp/audit_6x10
```
*(Подробности остальных режимов и работы с исходным 6-мегабайтным архивом первого прохода — в [`proofs/six_by_ten_audit/README_RU.md`](../proofs/six_by_ten_audit/README_RU.md).)*

---

## 6. Что исключено из git

- `state/` — локальные SQLite-базы очередей и накопленных правил.
- Скомпилированные бинарники (`*.node`, `*.so`, `*.dll`, `*.exe`, `*.o`, `cycles/search64`, `joint64/search64`) — собираются командой `npm run build`.
- Исходный архив первого прохода `6×10` (`Fast5_6x10_20261213.zip`, ~6 МБ).
