/*
 * nRF7002 UART Button Application
 *
 * This application demonstrates UART communication and GPIO button handling.
 * When button 1 or 2 is pressed on the nRF7002dk board:
 * - The corresponding LED toggles ON/OFF
 * - A message is sent via UART to the serial terminal
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/uart.h>

#define SLEEP_TIME_MS 1000

/* Get LED device specifications from device tree */
static const struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
static const struct gpio_dt_spec led1 = GPIO_DT_SPEC_GET(DT_ALIAS(led1), gpios);

/* Get button device specifications from device tree */
static const struct gpio_dt_spec button0 = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);
static const struct gpio_dt_spec button1 = GPIO_DT_SPEC_GET(DT_ALIAS(sw1), gpios);

/* Get UART device from device tree */
const struct device *uart = DEVICE_DT_GET(DT_NODELABEL(uart0));

/* Startup message displayed on serial terminal */
static uint8_t startup_msg[] = {
    "nRF7002dk UART Application\r\n"
    "Press Button 1 or Button 2 on the board to toggle LEDs and send data\r\n"
};

/* Callback data structures for button interrupts */
static struct gpio_callback button0_cb_data;
static struct gpio_callback button1_cb_data;

/* Messages sent when buttons are pressed */
static const uint8_t button0_msg[] = "Button 1 pressed!\r\n";
static const uint8_t button1_msg[] = "Button 2 pressed!\r\n";

/*
 * Button 1 interrupt callback
 * Called when button 1 is pressed - toggles LED 1 and sends message via UART
 */
void button0_pressed(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	gpio_pin_toggle_dt(&led0);
	uart_tx(uart, button0_msg, sizeof(button0_msg) - 1, SYS_FOREVER_US);
}

/*
 * Button 2 interrupt callback
 * Called when button 2 is pressed - toggles LED 2 and sends message via UART
 */
void button1_pressed(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	gpio_pin_toggle_dt(&led1);
	uart_tx(uart, button1_msg, sizeof(button1_msg) - 1, SYS_FOREVER_US);
}
int main(void)
{
	int ret;

	/* Verify UART device is ready for communication */
	if (!device_is_ready(uart)) {
		printk("Error: UART device not ready\r\n");
		return 1;
	}

	/* Verify LED GPIO controller is ready */
	if (!device_is_ready(led0.port)) {
		printk("Error: LED GPIO port not ready\r\n");
		return 1;
	}

	/* Verify button GPIO controller is ready */
	if (!device_is_ready(button0.port)) {
		printk("Error: Button GPIO port not ready\r\n");
		return 1;
	}

	/* Initialize LED 1 as output */
	ret = gpio_pin_configure_dt(&led0, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		printk("Error: Failed to configure LED 1\r\n");
		return 1;
	}

	/* Initialize LED 2 as output */
	ret = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		printk("Error: Failed to configure LED 2\r\n");
		return 1;
	}

	/* Initialize Button 1 as input */
	ret = gpio_pin_configure_dt(&button0, GPIO_INPUT);
	if (ret < 0) {
		printk("Error: Failed to configure Button 1\r\n");
		return 1;
	}

	/* Initialize Button 2 as input */
	ret = gpio_pin_configure_dt(&button1, GPIO_INPUT);
	if (ret < 0) {
		printk("Error: Failed to configure Button 2\r\n");
		return 1;
	}

	/* Enable interrupt on Button 1 - trigger on press (edge to active) */
	ret = gpio_pin_interrupt_configure_dt(&button0, GPIO_INT_EDGE_TO_ACTIVE);
	if (ret < 0) {
		printk("Error: Failed to configure Button 1 interrupt\r\n");
		return 1;
	}

	/* Enable interrupt on Button 2 - trigger on press (edge to active) */
	ret = gpio_pin_interrupt_configure_dt(&button1, GPIO_INT_EDGE_TO_ACTIVE);
	if (ret < 0) {
		printk("Error: Failed to configure Button 2 interrupt\r\n");
		return 1;
	}

	/* Set up Button 1 callback and register it with the GPIO driver */
	gpio_init_callback(&button0_cb_data, button0_pressed, BIT(button0.pin));
	gpio_add_callback(button0.port, &button0_cb_data);

	/* Set up Button 2 callback and register it with the GPIO driver */
	gpio_init_callback(&button1_cb_data, button1_pressed, BIT(button1.pin));
	gpio_add_callback(button1.port, &button1_cb_data);

	/* Send startup message to serial terminal */
	ret = uart_tx(uart, startup_msg, sizeof(startup_msg), SYS_FOREVER_US);
	if (ret) {
		printk("Error: Failed to send startup message\r\n");
		return 1;
	}

	/* Main loop - button presses are handled by interrupts */
	while (1) {
		k_msleep(SLEEP_TIME_MS);
	}
}