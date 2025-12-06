// Usando DMA

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/dma.h"
#include "lib/ssd1306.h" 

// Configuração de Pinos
#define LED_PIN         13
#define PIN_SENSOR      16 

// Definindo os I2C
#define I2C_MPU         i2c0
#define PIN_MPU_SDA     0
#define PIN_MPU_SCL     1
#define MPU_ADDR        0x68
#define I2C_OLED        i2c1
#define PIN_OLED_SDA    14
#define PIN_OLED_SCL    15
#define OLED_ADDR       0x3C
#define OLED_WIDTH      128
#define OLED_HEIGHT     64


// Buffers doo DMA
// Oled
uint16_t oled_dma_buffer[OLED_WIDTH * OLED_HEIGHT / 8];

// MPU
uint8_t mpu_rx_buffer[6];

// Variáveis Globais
int dma_chan_oled;   
int dma_chan_mpu;   
ssd1306_t ssd;

// DMA do OLED
void config_dma_oled() {
    dma_chan_oled = dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config(dma_chan_oled);
    
    channel_config_set_transfer_data_size(&c, DMA_SIZE_16);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, i2c_get_dreq(I2C_OLED, true));

    dma_channel_configure(
        dma_chan_oled, &c,
        &i2c_get_hw(I2C_OLED)->data_cmd,
        NULL, 0, false
    );
}

// DMA do MPU6050
void config_dma_mpu() {
    dma_chan_mpu = dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config(dma_chan_mpu);

    // Configura para receber 1 byte por vez, 4 bits não funciona direito
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_read_increment(&c, false);
    channel_config_set_write_increment(&c, true);
    
    // DREQ de RX
    channel_config_set_dreq(&c, i2c_get_dreq(I2C_MPU, false));

    dma_channel_configure(
        dma_chan_mpu, 
        &c,
        mpu_rx_buffer,                  // Destino: Buffer na RAM
        &i2c_get_hw(I2C_MPU)->data_cmd, // Origem: Registrador de Dados do I2C
        6,                              // Tamanho: 6 bytes
        false                           
    );
}

// Update do Oled
void oled_update_dma() {
    size_t pixel_count = ssd.width * ssd.pages;
    
    uint8_t cmd = 0x40;
    i2c_write_blocking(I2C_OLED, OLED_ADDR, &cmd, 1, true);
    
    for (size_t i = 0; i < pixel_count; i++) {
        oled_dma_buffer[i] = (uint16_t)ssd.ram_buffer[i];
    }
    oled_dma_buffer[pixel_count - 1] |= I2C_IC_DATA_CMD_STOP_BITS;
    
    dma_channel_abort(dma_chan_oled);
    dma_channel_set_read_addr(dma_chan_oled, oled_dma_buffer, false);
    dma_channel_set_trans_count(dma_chan_oled, pixel_count, true);
    
    dma_channel_wait_for_finish_blocking(dma_chan_oled);
    
    while (!(i2c_get_hw(I2C_OLED)->status & I2C_IC_STATUS_TFE_BITS)) {
        tight_loop_contents();
    }
}

// Leitura do MPU via DMA
void read_mpu_dma(int16_t *ax, int16_t *ay) {
    // Definindo registrador
    uint8_t reg = 0x3B;
    i2c_write_blocking(I2C_MPU, MPU_ADDR, &reg, 1, true);

    // Configurando o DMA
    dma_channel_set_write_addr(dma_chan_mpu, mpu_rx_buffer, false);
    dma_channel_set_trans_count(dma_chan_mpu, 6, true);

    // Acionando o MPU para leitura de 6 bytes
    for (int i = 0; i < 6; i++) {
        bool last = (i == 5);
        uint32_t cmd = I2C_IC_DATA_CMD_CMD_BITS;
        if (last) cmd |= I2C_IC_DATA_CMD_STOP_BITS;
        
        i2c_get_hw(I2C_MPU)->data_cmd = cmd;
    }

    // Esperando o DMA completar
    dma_channel_wait_for_finish_blocking(dma_chan_mpu);

    // Converter dados brutos
    *ax = (mpu_rx_buffer[0] << 8) | mpu_rx_buffer[1];
    *ay = (mpu_rx_buffer[2] << 8) | mpu_rx_buffer[3];
}

void mpu_init() {
    uint8_t buf[] = {0x6B, 0x00};
    i2c_write_blocking(I2C_MPU, MPU_ADDR, buf, 2, false);
    sleep_ms(100);
}

int main() {
    stdio_init_all();
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, 1);

    sleep_ms(3000); 
    printf("\n=== Sistema Iniciado ===\n");

    // Init I2C0 (MPU)
    printf("[1/5] I2C MPU6050... ");
    i2c_init(I2C_MPU, 400 * 1000);
    gpio_set_function(PIN_MPU_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_MPU_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_MPU_SDA);
    gpio_pull_up(PIN_MPU_SCL);
    mpu_init();
    printf("OK\n");

    // Init I2C1 (OLED)
    printf("[2/5] I2C OLED... ");
    i2c_init(I2C_OLED, 400 * 1000); 
    gpio_set_function(PIN_OLED_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_OLED_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_OLED_SDA);
    gpio_pull_up(PIN_OLED_SCL);
    printf("OK\n");
    
    // Init SSD1306
    printf("[3/5] Display SSD1306... ");
    ssd1306_init(&ssd, OLED_WIDTH, OLED_HEIGHT, false, OLED_ADDR, I2C_OLED);
    ssd1306_config(&ssd);
    ssd1306_fill(&ssd, false);
    ssd1306_send_data(&ssd);
    sleep_ms(200);
    printf("OK\n");

    // Init Sensor
    printf("[4/5] Sensor TCRT5000... ");
    gpio_init(PIN_SENSOR);
    gpio_set_dir(PIN_SENSOR, GPIO_IN);
    gpio_pull_up(PIN_SENSOR);
    printf("OK\n");

    // Init DMAs
    printf("[5/5] Configurando DMAs... ");
    config_dma_oled();
    config_dma_mpu(); // Nova função
    printf("OK\n\n");

    // Teste inicial
    ssd1306_fill(&ssd, false);
    ssd1306_draw_string(&ssd, "SYSTEM READY", 20, 25);
    oled_update_dma();
    sleep_ms(1000);
    
    int16_t ax, ay;
    char buffer_msg[32];
    int count = 0;

    while (true) {
        count++;
        
        // Ler sensores
        bool sensor_on = !gpio_get(PIN_SENSOR); 
        read_mpu_dma(&ax, &ay);

        // Desenhar no OLED
        ssd1306_fill(&ssd, false);
        
        ssd1306_draw_string(&ssd, "MODE DMA", 15, 0);
        
        sprintf(buffer_msg, "X: %d", ax);
        ssd1306_draw_string(&ssd, buffer_msg, 0, 16);
        
        sprintf(buffer_msg, "Y: %d", ay);
        ssd1306_draw_string(&ssd, buffer_msg, 0, 28);
        
        if(sensor_on) {
            ssd1306_draw_string(&ssd, "SENSOR: ON", 0, 40);
        } else {
            ssd1306_draw_string(&ssd, "SENSOR: OFF", 0, 40);
        }

        // Atualizar Display
        oled_update_dma();

        // Led vermelho contínuo de veerificação
        if (count % 20 == 0) {
            gpio_put(LED_PIN, !gpio_get(LED_PIN));
            printf("Loop %d | Sensor:%d | X:%d (DMA Read)\n", count, sensor_on, ax);
        }
        
        sleep_ms(50);
    }
}