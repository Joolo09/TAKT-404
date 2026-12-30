# TAKT • сборка и проверка

Исходники приложения в Takt31/ распространяются под MPL-2.0. Файл words.tsv взят из шаблона fm1-base, словарь нужен для сборки системных сообщений. Полноценная голосовая навигация приложения не реализована. Код платформы в base/ соответствует charlesvestal/fm1-base 290bd39f75600e425d662f7c448562bc080bf5a1 с одной поправкой. В include/fastmath.h сдвиг отрицательного целого заменён умножением на 8388608 для определённого поведения C в fm_exp2_nf. Плата в base/bsp/ соответствует hugelton/felucca-bsp 033f8279df35af942973964fae01872be12759a1. Авторы и лицензии указаны в base/LICENSING.md и base/bsp/NOTICE. В пакете есть три компонента SDK JieLi по Apache-2.0. Текст лицензии прилагается.

Для пересборки нужен исходный файл d_eurostileboldextended_2_bold.ttf. Его SHA-256 равен 75ee0f360537370939d71af585be30e81a984b381d6af943166e81b83d7c2913. Положите свой экземпляр в Takt31/ либо задайте абсолютный путь к файлу через переменную окружения TAKT_FONT. Прошивка уже содержит растровые символы. Для установки готовой сборки файл шрифта не нужен.

Для компиляции используйте Linux x86-64, Python 3.11 или новее с Pillow и NumPy, Git, curl, tar, xz, Bash и GCC. Проверено с Python 3.12 и Pillow 13.0.0. Запустите из source/. Сначала создайте симулятор и сыграйте тестовые сценарии. Эти команды не обращаются к устройству. Для тестов fixture.py создаёт временные звуки и образ FAT32 в build/host. В прошивке нет встроенного банка семплов.

```sh
set -e
cd Takt31
python3 ../base/tools/build.py . --host
python3 tests/studio24.py
python3 tests/fixture.py
python3 tests/probe.py
python3 tests/check28.py
python3 tests/keys29.py
python3 tests/menu30.py
python3 tests/system31.py
build/host/takt-404_host tests/panel29.txt build/host
python3 tests/lab27.py
python3 tests/stems27.py
python3 tests/piano26.py
python3 tests/play25.py
python3 tests/long.py
python3 tests/edge.py
for suite in controls drive visual poly compressed folders cue tracks signal kit bounce long listen full
do
    build/host/takt-404_host "tests/$suite.txt" build/host
done
python3 tests/meter.py --verify
FM1B_HOST_USB_BLOCK_US=2500 FM1B_HOST_USB_CMD_US=1500 build/host/takt-404_host tests/slow.txt build/host
python3 tests/spectrum.py build/host --verify
python3 tests/parallel.py
for suite in mute navigation pattern edge hold groups tempo vinyl
do
    build/host/takt-404_host "tests/$suite.txt" build/host
done
TAKT_TEST_READ_ERROR=1 build/host/takt-404_host tests/rollback.txt build/host
FM1B_HOST_USB_BLOCK_US=2500 FM1B_HOST_USB_CMD_US=1500 build/host/takt-404_host tests/rapid.txt build/host
python3 tests/dj_meter.py
python3 tests/dj_demo.py
python3 tests/live.py
python3 tests/projects.py
python3 tests/stress.py
cp build/host/cal.img build/host/fx.img
build/host/takt-404_host tests/mfx.txt build/host
python3 tests/fx_audio.py
cp build/host/cal.img build/host/bank.img
build/host/takt-404_host tests/bank.txt build/host
python3 tests/seq_audio.py
python3 tests/seq_stress.py
python3 tests/performance13.py
build/host/takt-404_host tests/edit14.txt build/host
python3 tests/response14.py
python3 tests/pressure14.py
cp build/host/cal.img build/host/studio15.img
build/host/takt-404_host tests/studio15.txt build/host
python3 tests/session15.py
python3 tests/stage15.py
build/host/takt-404_host tests/first16.txt build/host
python3 tests/session16.py
python3 tests/sweep16.py
python3 tests/compare16.py
cd ..
```

Сборка для FM-1 требует отдельной загрузки компилятора и файлов SDK по версиям base/tools/toolchain.lock. Скрипт проверяет контрольные суммы и коммит. stack_ir_copy.py оставляет промежуточный код без изменений для проверки глубины стека.

```sh
set -e
bash base/tools/setup_toolchain.sh --only jieli,ac79-sdk
python3 base/tools/build.py Takt31
python3 Takt31/tests/package.py Takt31/build/takt-404.fwsc
```

Для установки предназначен только .fwsc. Это локальная dev-сборка. Предупреждение о незаполненных данных каталога прошивок относится к публичной публикации. Пакет нигде не опубликован. В списке компонентов «USB MIDI host» и «USB disk mode» выключены. Чтение и запись внешнего накопителя включаются отдельно параметром usb_drive в fm1.toml. Параметр sd нужен для слоя FatFs. Модификация платы под microSD для TAKT не нужна.


