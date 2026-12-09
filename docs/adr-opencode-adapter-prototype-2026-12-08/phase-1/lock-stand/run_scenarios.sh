#!/bin/bash
# run_scenarios.sh — сценарии испытания протокола взаимного исключения.
# Фаза 1, артефакт 3 (PROTOTYPE-PLAN.md §3.4, §6).
#
# Рабочие артефакты (директории, журналы, блокировки) создаются во временном
# каталоге вне репозитория; в репозиторий сохраняются только сценарий и логи
# результатов (results/).
#
# Запуск: ./run_scenarios.sh [results-dir]
# По умолчанию results-dir = <каталог скрипта>/results

set -u
cd "$(dirname "$0")"
RESULTS="${1:-$(pwd)/results}"
BIN="$(pwd)/lock_stand"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/lock-stand-work.XXXXXX")"
mkdir -p "$RESULTS"
trap 'rm -rf "$WORK"' EXIT

log() { echo "$@" | tee -a "$CURRENT_LOG"; }

run_scenario() {
    CURRENT_LOG="$RESULTS/$1.log"
    : > "$CURRENT_LOG"
    log "=== Сценарий $1: $2"
    log "=== время: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
}

record() { # record <команда...> — печать и запуск с кодом возврата
    log "\$ $*"
    "$@" >> "$CURRENT_LOG" 2>&1
    local rc=$?
    log "код возврата: $rc"
    return $rc
}

# ---------------------------------------------------------------- S1
run_scenario S1 "взаимное исключение: два претендента на одну директорию"
S1D="$WORK/s1"; mkdir -p "$S1D/work"; S1J="$S1D/journal.txt"
"$BIN" holder "$S1D/work" "$S1J" 3 >> "$CURRENT_LOG" 2>&1 &
HP=$!
sleep 0.6
record "$BIN" instance "$S1D/work" "$S1J"
log "--- журнал во время удержания:"; cat "$S1J" >> "$CURRENT_LOG" 2>&1 || echo "(журнал пуст)"
wait $HP; log "holder код возврата: $?"
log "--- журнал после освобождения:"; cat "$S1J" >> "$CURRENT_LOG" 2>&1 || echo "(журнал пуст)"

# ---------------------------------------------------------------- S2
run_scenario S2 "аварийное завершение держателя: блокировка освобождается ядром"
S2D="$WORK/s2"; mkdir -p "$S2D/work"; S2J="$S2D/journal.txt"
"$BIN" holder "$S2D/work" "$S2J" 10 >> "$CURRENT_LOG" 2>&1 &
HP=$!
sleep 0.6
log "\$ kill -9 $HP (аварийное завершение держателя)"
kill -9 $HP; wait $HP; log "holder код возврата: $? (ожидается 137)"
log "--- журнал после краша (осталась устаревшая запись):"; cat "$S2J" >> "$CURRENT_LOG" 2>&1
record "$BIN" instance "$S2D/work" "$S2J"
log "--- журнал после старта нового экземпляра:"; cat "$S2J" >> "$CURRENT_LOG" 2>&1

# ---------------------------------------------------------------- S3
run_scenario S3 "подмена файла блокировки при активном держателе: сверка держателя"
S3D="$WORK/s3"; mkdir -p "$S3D/work"; S3J="$S3D/journal.txt"
"$BIN" holder "$S3D/work" "$S3J" 8 >> "$CURRENT_LOG" 2>&1 &
HP=$!
sleep 0.6
log "--- inode до подмены: $(stat -f %i "$S3D/work/.adr-lock")"
log "\$ rm .adr-lock && touch .adr-lock  (внешнее действие: удаление и пересоздание)"
rm "$S3D/work/.adr-lock"; touch "$S3D/work/.adr-lock"
log "--- inode после пересоздания: $(stat -f %i "$S3D/work/.adr-lock")"
wait $HP; log "holder код возврата: $? (ожидается 4 — эскалация)"

# ---------------------------------------------------------------- S4
run_scenario S4 "предотвращение при целом журнале: второй экземпляр отказывается"
S4D="$WORK/s4"; mkdir -p "$S4D/work"; S4J="$S4D/journal.txt"
"$BIN" holder "$S4D/work" "$S4J" 8 >> "$CURRENT_LOG" 2>&1 &
HP=$!
sleep 0.6
log "--- inode держателя (журнал): $(stat -f %i "$S4D/work/.adr-lock")"
rm "$S4D/work/.adr-lock"; touch "$S4D/work/.adr-lock"
log "--- inode после пересоздания: $(stat -f %i "$S4D/work/.adr-lock")"
record "$BIN" instance "$S4D/work" "$S4J"
log "--- ожидание эскалации держателя по его сверке:"
wait $HP; log "holder код возврата: $? (ожидается 4 — эскалация)"

# ---------------------------------------------------------------- S5
run_scenario S5 "гонка регистрации: подмена в окне захват → запись журнала"
S5D="$WORK/s5"; mkdir -p "$S5D/work"; S5J="$S5D/journal.txt"
"$BIN" holder "$S5D/work" "$S5J" 10 --gap 3 >> "$CURRENT_LOG" 2>&1 &
HP=$!
sleep 1.0   # держатель захватил блокировку, находится в окне регистрации, журнал пуст
log "--- журнал в окне регистрации (должен быть пуст):"; cat "$S5J" >> "$CURRENT_LOG" 2>&1 || echo "(пуст)"
log "--- inode держателя: $(stat -f %i "$S5D/work/.adr-lock")"
rm "$S5D/work/.adr-lock"; touch "$S5D/work/.adr-lock"
log "--- inode после пересоздания в окне: $(stat -f %i "$S5D/work/.adr-lock")"
"$BIN" instance "$S5D/work" "$S5J" --hold 5 >> "$CURRENT_LOG" 2>&1 &
IP=$!
sleep 0.4
log "--- журнал после старта экземпляра в окне:"; cat "$S5J" >> "$CURRENT_LOG" 2>&1
log "--- экземпляр ещё работает (удерживает новый inode), держатель в этот момент:"
wait $HP; log "holder код возврата: $? (ожидается 4 — позднее обнаружение подмены сверкой)"
log "--- журнал после эскалации держателя:"; cat "$S5J" >> "$CURRENT_LOG" 2>&1 || echo "(пуст)"
wait $IP; log "instance код возврата: $? (стартовал в окне гонки — раздвоение демонстрируется)"

# ---------------------------------------------------------------- S6
run_scenario S6 "канонизация: симлинк на ту же директорию — та же блокировка"
S6D="$WORK/s6"; mkdir -p "$S6D/real"; S6J="$S6D/journal.txt"
ln -s "$S6D/real" "$S6D/sym"
"$BIN" holder "$S6D/real" "$S6J" 3 >> "$CURRENT_LOG" 2>&1 &
HP=$!
sleep 0.6
log "--- attempt через симлинк (канонический путь тот же):"
record "$BIN" instance "$S6D/sym" "$S6J"
wait $HP; log "holder код возврата: $?"

# ---------------------------------------------------------------- S7
run_scenario S7 "устойчивая идентичность файла блокировки: создание один раз"
S7D="$WORK/s7"; mkdir -p "$S7D/work"; S7J="$S7D/journal.txt"
"$BIN" holder "$S7D/work" "$S7J" 1 >> "$CURRENT_LOG" 2>&1
log "первый цикл holder код возврата: $?"
INO1=$(stat -f %i "$S7D/work/.adr-lock")
log "--- inode после первого цикла: $INO1"
"$BIN" holder "$S7D/work" "$S7J" 1 >> "$CURRENT_LOG" 2>&1
log "второй цикл holder код возврата: $?"
INO2=$(stat -f %i "$S7D/work/.adr-lock")
log "--- inode после второго цикла: $INO2"
if [ "$INO1" = "$INO2" ] && [ -f "$S7D/work/.adr-lock" ]; then
    log "S7-PASS: файл тот же, не удалялся и не пересоздавался"
else
    log "S7-FAIL: идентичность не сохранена"
fi

# ---------------------------------------------------------------- итог
SUMMARY="$RESULTS/summary.txt"
: > "$SUMMARY"
echo "сценарии завершены; результаты в $RESULTS; рабочая копия удалена" | tee "$SUMMARY"
for f in "$RESULTS"/S*.log; do
    echo "--- $(basename "$f")" | tee -a "$SUMMARY"
    grep -E -e "REFUSED|STARTED|ESCALATE|BROKEN|PASS|FAIL" -e "код возврата" "$f" | tee -a "$SUMMARY"
done
