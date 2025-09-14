#include <stdio.h>
#include "pico/stdlib.h"
#include "bh1750.h"
#include <string.h>
#include "main.h"

extern "C"{
    #include "ssd1306.h"
    #include "servo.h"
}

// Variável global para a instância do display
static ssd1306_t disp;

int lux_to_servo_value(int x, int in_min, int in_max, int out_min, int out_max) {
    long result = (long)(x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
    
    //Garante que o resultado final esteja dentro da faixa de saída esperada
    if (result < out_min) return out_min;
    if (result > out_max) return out_max;
    
    return (int)result;
}

void setup()
{
    stdio_init_all();

    // Inicializa a comunicação I2C do BH1750
    i2c_init(I2C_PORT, 400*1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    // Inicializa a comunicação I2C do SSD1306
    i2c_init(I2C_PORT_OLED, 400 * 1000);
    gpio_set_function(I2C_SDA_PIN_OLED, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN_OLED, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN_OLED);
    gpio_pull_up(I2C_SCL_PIN_OLED);

    bh1750_init();

    servo_init(SERVO_PIN);

    // Inicializa o display SSD1306
    disp.external_vcc = false;
    ssd1306_init(&disp, 128, 64, OLED_ADDR, I2C_PORT_OLED);
    ssd1306_clear(&disp);
}

int main()
{
    setup();

    while (1) {
        uint16_t raw_lux = bh1750_read_lux();
        float current_lux = bh1750_raw_to_lux(raw_lux);

        int servo_value = lux_to_servo_value(current_lux, MIN_LUX, MAX_LUX, 0, 180);
        servo_set_value(servo_value);
        printf("Luminance: %.2f lux | Servo value: %d\n", current_lux, servo_value);

        // Lógica para empilhar o histórico de mensagens
        strncpy(command_history[2], command_history[1], 31);
        command_history[2][31] = '\0';
        strncpy(command_history[1], command_history[0], 31);
        command_history[1][31] = '\0';
        snprintf(command_history[0], sizeof(command_history[0]), "%.2f lux | %d", current_lux, servo_value);

        ssd1306_clear(&disp);
        ssd1306_draw_string(&disp, 32, LINHA_TITULO_Y, 1, "DATA LOG");
        ssd1306_draw_string(&disp, 0, LINHA_1_Y, 1, command_history[0]);
        ssd1306_draw_string(&disp, 0, LINHA_2_Y, 1, command_history[1]);
        ssd1306_draw_string(&disp, 0, LINHA_3_Y, 1, command_history[2]);
        ssd1306_show(&disp);

        sleep_ms(200);
    }
}
