#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/zbus/zbus.h>

#include <zephyr/init.h>
#include <zephyr/kernel.h>

#include "tasks.h"

// Для создания новой задачи
#define COMMONS_TASK_STACK_SIZE 	2048																		// Размер стека указывается в байтах
#define COMMONS_TASK_PRIORITY		7																			// Номер приоритета

LOG_MODULE_REGISTER(main_app, LOG_LEVEL_INF);																	// Регистрируем модуль логирования

static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);								// Кнопка уже описана в оверлее изначально
static struct gpio_callback button_cb_data;

ZBUS_CHAN_DEFINE(button_chan, struct button_msg, NULL, NULL, ZBUS_OBSERVERS_EMPTY, ZBUS_MSG_INIT(0));			// Создаём канал zbus

ZBUS_SUBSCRIBER_DEFINE(sub_task_1, 4);																			// Определение наблюдателей (подписчиков)
ZBUS_SUBSCRIBER_DEFINE(sub_task_2, 4);

ZBUS_CHAN_ADD_OBS(button_chan, sub_task_1, 1);																	// Добавление наблюдателей к каналу
ZBUS_CHAN_ADD_OBS(button_chan, sub_task_2, 1);

static int my_custom_banner(void)
{
    printk("\n");
    printk("  #####  #####  #####  #   #  #   #  #####  \n");
    printk("     #   #      #   #  #   #  #   #  #   #  \n");
    printk("    #    ####   #####  #####  #####  #####  \n");
    printk("   #     #      #      #   #      #  #  #   \n");
    printk("  #####  #####  #      #   #  #####  #   #  \n");
    printk("\n*** Добро пожаловать в систему! ***\n");
    return 0;
}

SYS_INIT(my_custom_banner, APPLICATION, 0);

void button_pressed(const struct device *dev, struct gpio_callback *cb, uint32_t pins)							// Обработчик прерывания кнопки
{
	struct button_msg msg = { .pressed = true };

	int ret = zbus_chan_pub(&button_chan, &msg, K_NO_WAIT);

	/*
		Отправляем публикацию с параметром K_NO_WAIT.

		Механизм отправки использует мьютексы, поэтому чтобы всё 
		было возвращено корректно, отправляем без задержки.
	*/

    if (ret != 0) {
		LOG_INF("[z_bus] transfer error.");
    }
}

void task_1(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1); 
	ARG_UNUSED(p2); 
	ARG_UNUSED(p3);

	LOG_INF("[task_1] has been started.");

	const struct zbus_channel *chan;
    struct button_msg msg;

    while (1) {
		if (zbus_sub_wait(&sub_task_1, &chan, K_FOREVER) == 0) {
            /*
				Ожидание поступления сообщения происходит с параметром K_FOREVER.
				Задача находится в бесконечном ожидании, из-за чего её ресурсы не 
				тратятся. 
			*/
            zbus_chan_read(chan, &msg, K_NO_WAIT);
            LOG_INF("[task_1] Button pressed: %d", msg.pressed);
        }
    }
}

void task_2(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1); 
	ARG_UNUSED(p2); 
	ARG_UNUSED(p3); 

	LOG_INF("[task_2] has been started.");

	const struct zbus_channel *chan;
    struct button_msg msg;

    while (1) {
		if (zbus_sub_wait(&sub_task_2, &chan, K_FOREVER) == 0) {
            // Чтение сообщения из канала
            zbus_chan_read(chan, &msg, K_NO_WAIT);
            LOG_INF("[task_2] Button pressed: %d", msg.pressed);
        }
    }
}

int system_init()
{
	int ret;

	// По заветам бизнес-логики надо чекнуть драйвер
    if (!gpio_is_ready_dt(&button)) {
        LOG_ERR("Error: GPIO device %s is not ready", button.port->name);
        return -ENODEV;
    }

	// Кноака настраивается на вход
	ret = gpio_pin_configure_dt(&button, GPIO_INPUT);
    if (ret != 0) {
        LOG_ERR("Error %d: failed to configure %s pin %d", ret, button.port->name, button.pin);
        return ret;
    }

	// Настраиваем генерацию прерывания при нажатии кнопки
	ret = gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_TO_ACTIVE);
    if (ret != 0) {
        LOG_ERR("Error %d: failed to configure interrupt on pin %d", ret, button.pin);
        return ret;
    }

	// Привязывем функцию к прерыванию (то есть делем функцию button_pressed)
	// функцией обратного вызова
	gpio_init_callback(&button_cb_data, button_pressed, BIT(button.pin));
    gpio_add_callback(button.port, &button_cb_data);

    LOG_INF("GPIO Button initialized successfully.");
    return 0;
}

// Объявляем задачу с обозначенным ранее стеком и приоритетом
// Обратите внимание, что это СТАТИЧЕСКИЙ способ инициалиции, т.е.
// ДО компиляции
K_THREAD_DEFINE(task_id_1, 
				COMMONS_TASK_STACK_SIZE, 
				task_1, 
				NULL, 
				NULL, 
				NULL, 
				COMMONS_TASK_PRIORITY, 
				0, 
				100);

K_THREAD_DEFINE(task_id_2, 
				COMMONS_TASK_STACK_SIZE, 
				task_2, 
				NULL, 
				NULL, 
				NULL, 
				COMMONS_TASK_PRIORITY, 
				0, 
				100);