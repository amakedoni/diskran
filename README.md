# Лабораторная работа № 1. Красно-чёрное дерево

## В Терминале macOS

```sh
cd "$HOME/Documents/защита"                          # Переходит в папку проекта.
open -a Docker                                      # Открывает Docker Desktop.
docker version                                      # Дождитесь раздела Server.
docker build --platform linux/arm64 -t mai-da-lab1 . # Собирает образ Ubuntu.
docker run --rm -it --platform linux/arm64 -v "$PWD:/work:ro" mai-da-lab1 bash # Открывает контейнер.
```

## В контейнере

```sh
make BUILD=/tmp/lab1/bin original all contest invariants profile # Собирает librbtree.a и программы.
/tmp/lab1/bin/dictionary                       # Читает команды словаря, выход по Ctrl+D.
python3 generate_tests.py /tmp/lab1/data        # Готовит четыре входных файла.
cd /tmp/lab1                                   # Переходит в папку сборок.
python3 /work/tests/check.py data bin/original bin/original-contest bin/dictionary bin/contest # Сверяет ответы с Python.
bin/invariants-original                        # Проверяет исходное дерево.
bin/invariants                                 # Проверяет исправленное дерево.
```

Для демонстрации сохранения введите в словаре `! Save /tmp/demo.bin`. Путь должен быть доступен для записи, поскольку папка проекта подключена к контейнеру только для чтения.

## Сравнение версий

```sh
for version in original dictionary; do
    valgrind --leak-check=full --error-exitcode=99 "bin/$version" < data/1000.in > /dev/null
done # Проверяет обращения к памяти и утечки.

for version in original dictionary; do
    "bin/$version-prof" < data/1000000.in > /dev/null && gprof -b -p "bin/$version-prof"
done # Показывает время по функциям.

for version in original dictionary; do
    /usr/bin/time -v "bin/$version" < data/100000.in > /dev/null
done # Сравнивает время и пиковую память на одном входе.

tail -n 10 /work/logs/time.log # Показывает сохранённые медианы пяти замеров.
python3 /work/tests/measure.py data bin # Делает по пять замеров времени и пиковой памяти для каждой версии на каждом наборе.
```

## Сбой при удалении из пустого дерева

```sh
gcc -std=c11 -g -I/work/original -x c - /work/original/rbtree.c -o bin/repro <<'C' # Собирает пример с исходной библиотекой.
#include <stddef.h>
#include "rbtree.h"

int main(void) {
    removeKey(NULL, "missing");
    return 0;
}
C
ulimit -c 0       # Отключает создание дампа.
valgrind bin/repro # Ожидаются Invalid read и SIGSEGV.
```
