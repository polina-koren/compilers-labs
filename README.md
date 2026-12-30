# Лабораторная работа №6: «Внимание, чёрный ящик!»

В данной ветке хранятся исходные файлы задания, результаты декомпиляции Android-приложения и отчёт к лабораторной работе №6 (вариант `java-apk`).

- `Lab-6_Отчёт.pdf` — итоговый отчёт с описанием хода анализа, декомпилированным кодом, восстановленным условием проверки пароля, скриншотами проверки на Android и выводами.
- `lab6_apk/` — рабочая папка с исследуемым приложением и результатами статического анализа:
  - `MyApp6_1.0.apk` — исследуемый исполняемый файл Android-приложения.
  - `decompiled/` — результат декомпиляции APK с помощью JADX:
    - `resources/` — декодированный `AndroidManifest.xml`, метаданные подписи (`META-INF/`) и ресурсы приложения (`res/`).
    - `sources/` — декомпилированный Java-код (логика проверки ключа находится в `com/example/crackme/MainActivity.java`).
- `crackme_apk.zip` — исходный архив с Android-приложением (`MyApp6_1.0.apk`).
- `crackme.zip` — исходный архив с альтернативным бинарником (C++ ELF).
- `Платформы_и_среды_ЯП_задание_006.md` — файл с исходным текстом задания.

## Декомпиляция и просмотр кода

```bash
unzip crackme_apk.zip -d lab6_apk
cd lab6_apk
jadx -d decompiled MyApp6_1.0.apk
cat decompiled/resources/AndroidManifest.xml
cat decompiled/sources/com/example/crackme/MainActivity.java