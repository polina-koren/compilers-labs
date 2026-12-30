# Лабораторная работа №5: «Reduce, Reuse, Recycle»

В данной ветке хранятся исходные коды, конфигурация сборки и отчет к лабораторной работе №5.

- `Lab-5_Отчёт.pdf` — итоговый отчет со скриншотом запуска тестов, описанием реализации, ответами на вопросы и выводами.
- `1_mark_and_sweep_gc_c.cpp` — исходный код для Задачи A, Этап 1 (сборщик мусора Mark-and-Sweep).
- `2_copying_gc_cheney_c.cpp` — исходный код для Задачи A, Этап 2 (копирующий сборщик мусора на основе алгоритма Cheney).
- `3_generational_gc_c.cpp` — исходный код для Задачи A, Этап 3 (поколенческий сборщик мусора: Nursery + Old Generation, Promotion, Write Barrier и Remembered Set).
- `CMakeLists.txt` — конфигурация CMake для сборки всех этапов и запуска тестов через CTest.
- `Платформы_и_среды_ЯП_задание_005.md` — файл с исходным текстом задания.

## Сборка и запуск тестов

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure -V