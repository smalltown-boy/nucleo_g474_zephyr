# Учебный проект для NUCLEO-G474RE c использованием ОСРВ Zephyr

Данный проект создан для изучения возможностей операционной системы реального 
времени Zephyr. Для создания проекта использовалось расширение IDE for Zephyr (VSCode).

**Обратите внимание!** Все представленные ниже инструкции предназначены для следующего 
расположения проекта:

```
/home/user/zephyr_workspace/minimal
```

Все манипуляции по сборке проекта производятся в ```Ubuntu 24.04```

## Сборка схемы

Для проекта использовались следующие элементы:

- Отладочная плата ```NUCLEO-G474RE```;
- Адаптер USB-UART ```CP2102```;
- Сетевой чип ```W5500``` от ```WizNet``` (используется плата ```W5500 Lite```);
- Чип flash-памяти ```W25Q32``` (используется плата ```W25QXX```);
- Плата прототипирования ```Prototype Shield``` формфактора ```Arduino UNO R3```.

### Подключение к shell

Для взаимодействия с shell используется адаптер USB-UART, основанный на чипе ```CP2102``` или 
 аналогичном:

 ![Адаптер USB-UART](images/CP2102_SHIELD.png)

 Подключение адаптера необходимо выполнить следующим образом:

  | Адаптер    | NUCLEO-G474RE |
  | ---------- | ------------- |
  | RX         | PC11          |
  | TX         | PC10          |
  | GND        | GND           |

Настройки подключения:

- Скорость: 115200
- Количество бит: 8
- Паритет: нет
- Стоп-биты: 1
- Контроль потока: нет


## Сборка проекта

Полную сборку проекта вместе с загрузчиком нужно выполнить из директории ```minimal``` с помощью 
следующей команды:

```
west build -b nucleo_g474re --sysbuild -d build \
  -- -DCONF_FILE=test.conf \
      -DDTC_OVERLAY_FILE=app.overlay \
      -Dmcuboot_EXTRA_DTC_OVERLAY_FILE=/home/user/zephyr_workspace/minimal/mcuboot.overlay
```

В дальнейшем, если правке подвергались только исходники основного приложения, сборку можно выполнить 
командой:

```
west build -d build
```

## Прошивка

### Прошивка проекта через west

Если на чипе ранее не было загрузчика и основной прошивки, либо в них были внесены изменения и 
они были пересобраны, прошивку следует выполнить командой:

```
west flash -d build
```

Прошивку **только** основной программы можно выполнить таким образом:

```
west flash -d build --domain minimal
```

Если нужно прошить **только** ```mcuboot```, используйте команду:

```
west flash -d build --domain mcuboot
```

### Прошивка через W5500 (OTA)

#### Установка утилиты для прошивки через mcumgr

Для начала необходимо выяснить версию ```Go```, установленную в вашей системе:

```
go version
```

Она не должна быть ниже версии ```1.18```. Если интерпретатор не установлен, необходимо выполнить следующие
команды:

```
sudo apt update
sudo apt install golang-go
```

Далее необходимо установить утиоиту ```mcumgr```:

```
go install github.com/apache/mynewt-mcumgr-cli/mcumgr@latest
```

Добавьте каталог ```Go``` в системную переменную ```Path```:

```
echo 'export PATH=$PATH:$(go env GOPATH)/bin' >> ~/.bashrc
source ~/.bashrc
```

Для проверки корректности установки можно выполнить команду:

```
mcumgr --help
```

#### Выполнение процедуры прошивки

Для начала выполните пинг по адресу сетевого чипа:

```
ping 192.168.144.200
```

Если пинг прошёл успешно, можно проверить используемые на данный момент 
версии прошивки:

```
mcumgr --conntype udp --connstring=[192.168.144.200]:1337 image list
```

Примерный вывод будет выглядеть так:

```
image=0 slot=0
   version: 0.5.1
   flags: active confirmed
image=0 slot=1
   version: 0.5.1
   flags:
```

Подготовив новую версию прошивки, не забудьте указать её в файле ```test.conf```, который используется для настройки 
проекта:

```
CONFIG_MCUBOOT_IMGTOOL_SIGN_VERSION="0.5.2"
```

Сделав это, выполните **полную** пересборку проекта:

```
rm -rf build
west build -b nucleo_g474re --sysbuild -d build \
  -- -DCONF_FILE=test.conf \
      -DDTC_OVERLAY_FILE=app.overlay \
      -Dmcuboot_EXTRA_DTC_OVERLAY_FILE=/home/user/zephyr_workspace/minimal/mcuboot.overlay
```

По окончанию сборки можно загрузить образ прошивки (обратите внимание: **загрузка образа происходит на внешнюю
flash-память!**):

```
mcumgr --conntype udp --connstring=[192.168.144.200]:1337 image upload build/minimal/zephyr/zephyr.signed.bin
```

Проверьте, куда была загружена прошивка (она должна попасть в slot 1):

```
mcumgr --conntype udp --connstring=[192.168.144.200]:1337 image list
```

Вывод должен быть примерно таким:

```
image=0 slot=0
   version: 0.5.1
   flags: active confirmed
   hash: <hash_A>
image=0 slot=1
   version: 0.5.2
   flags:
   hash: <hash_B>
```

Загруженный образ прошивки нужно пометить как "тестовый" (pending):

```
mcumgr --conntype udp --connstring=[192.168.144.200]:1337 image test <hash_B>
```

Обязательно проверьте правильность выполнения этого шага следующей командой:

```
mcumgr --conntype udp --connstring=[192.168.144.200]:1337 image list
```

Вывод:

```
image=0 slot=1
   version: 0.5.2
   flags: pending
   hash: <hash_B>
```

Далее необходимо перезагрузить устройство и дождаться окончания процедуры обновления
прошивки:

```
mcumgr --conntype udp --connstring=[192.168.144.200]:1337 reset
```

После обновления выполните команду:

```
mcumgr --conntype udp --connstring=[192.168.144.200]:1337 image list
```

Ожидаемый вывод:

```
image=0 slot=0
   version: 0.5.2
   flags: active confirmed
   hash: <hash_B>
image=0 slot=1
   version: 0.5.1
   flags:
   hash: <hash_A>
```

На этом обновление прошивки можно считать успешным.

