# OS Lab 8 - Threads: синхронізація (семафори, умовні змінні)

## Мета
Дослідити механізми синхронізації потоків: семафори і умовні змінні (monitors). Реалізувати Producer/Consumer.

## Файли
- src/producer_sem.c  - Завдання 1: буфер з семафорами (підтримка кількох виробників)
- src/producer_cond.c - Завдання 2: буфер + умовні змінні (monitor-style)
- Makefile
- .gitignore

## Компіляція
make

## Приклади запуску
- Семафори (task1): `./bin/producer_sem <buffer_size> <producers> <consumers> <runtime_sec>`
- Умовні змінні (task2): `./bin/producer_cond <buffer_size> <producers> <consumers> <runtime_sec>`

