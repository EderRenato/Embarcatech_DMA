# Embarcatech DMA - Sistema de Monitoramento com Raspberry Pi Pico

Sistema embarcado desenvolvido para Raspberry Pi Pico W que utiliza DMA (Direct Memory Access) para comunicação eficiente com sensores MPU6050 e display OLED SSD1306.

## 📋 Descrição

Este projeto implementa um sistema de monitoramento em tempo real que lê dados de um acelerômetro MPU6050 e sensor TCRT5000, exibindo as informações em um display OLED. A principal característica é o uso de DMA para transferências de dados, liberando o processador para outras tarefas e aumentando a eficiência do sistema.

## ✨ Funcionalidades

- **Leitura via DMA do MPU6050**: Captura dos eixos X e Y do acelerômetro sem bloqueio da CPU
- **Atualização via DMA do Display OLED**: Transferência rápida do buffer de vídeo para o display
- **Monitoramento de Sensor Reflexivo**: Leitura do sensor TCRT5000 para detecção de objetos
- **Interface Visual**: Exibição em tempo real dos valores dos sensores no display OLED
- **Indicador LED**: LED de status que pisca a cada 20 iterações
- **Comunicação Serial**: Log via USB para debug e monitoramento

## 🔧 Hardware Necessário

- Raspberry Pi Pico W
- Display OLED SSD1306 (128x64)
- Sensor Acelerômetro MPU6050
- Sensor Reflexivo TCRT5000
- LED (conectado ao pino 13)
- Resistores pull-up para I2C (se necessário)

## 📌 Pinagem

### I2C0 - MPU6050
- **SDA**: GPIO 0
- **SCL**: GPIO 1
- **Endereço I2C**: 0x68

### I2C1 - OLED SSD1306
- **SDA**: GPIO 14
- **SCL**: GPIO 15
- **Endereço I2C**: 0x3C

### Outros Pinos
- **LED**: GPIO 13
- **Sensor TCRT5000**: GPIO 16

## 🚀 Compilação e Upload

### Pré-requisitos

- Pico SDK instalado
- CMake (versão 3.13 ou superior)
- Toolchain ARM GCC (14_2_Rel1)
- Visual Studio Code com extensão Raspberry Pi Pico (opcional)

### Passos para Compilar

```bash
# Clone o repositório
git clone <seu-repositorio>
cd Embarcatech_DMA

# Crie o diretório de build
mkdir build
cd build

# Configure o projeto
cmake -G "Ninja" ..

# Compile
ninja

# O arquivo .uf2 será gerado na pasta build
```

### Upload para o Pico

1. Pressione e segure o botão BOOTSEL no Pico
2. Conecte o Pico ao computador via USB
3. Solte o botão BOOTSEL (o Pico aparecerá como um drive USB)
4. Copie o arquivo `Embarcatech_DMA.uf2` para o drive
5. O Pico reiniciará automaticamente e executará o programa

## 💻 Estrutura do Projeto

```
Embarcatech_DMA/
├── main.c              # Código principal com lógica DMA
├── CMakeLists.txt      # Configuração do CMake
├── lib/
│   ├── ssd1306.c       # Driver do display OLED
│   ├── ssd1306.h       # Header do driver OLED
│   └── font.h          # Fonte bitmap para o display
└── README.md           # Este arquivo
```

## 🔍 Como Funciona

### DMA para OLED
O sistema utiliza DMA para transferir o buffer de vídeo (1024 bytes) do display OLED sem intervenção da CPU. Isso permite atualizações rápidas e suaves da tela.

### DMA para MPU6050
A leitura dos 6 bytes do acelerômetro (X, Y, Z - 2 bytes cada) é feita via DMA, permitindo que o processador execute outras tarefas enquanto os dados são transferidos.

### Fluxo de Execução
1. Inicialização dos periféricos (I2C, GPIOs, DMA)
2. Loop principal:
   - Leitura do sensor TCRT5000
   - Leitura via DMA do MPU6050
   - Preparação do buffer do display
   - Atualização via DMA do OLED
   - Espera de 50ms

## 📊 Saída Serial

O sistema envia informações de debug via USB Serial (115200 baud):

```
=== Sistema Iniciado ===
[1/5] I2C MPU6050... OK
[2/5] I2C OLED... OK
[3/5] Display SSD1306... OK
[4/5] Sensor TCRT5000... OK
[5/5] Configurando DMAs... OK

Loop 20 | Sensor:0 | X:1234 (DMA Read)
Loop 40 | Sensor:1 | X:5678 (DMA Read)
...
```

## 👥 Autores

| Nome | GitHub |
|------|--------|
| **Eder Renato** | [@EderRenato](https://github.com/EderRenato) |
| **Matheus Pereira** | [@Beroradin](https://github.com/Beroradin) |
| **Bruna Alves** | [@Brunis1108](https://github.com/Brunis1108) |
| **Mariana Silva** | [@marifariasz](https://github.com/marifariasz) |

## 📝 Licença

Este projeto foi desenvolvido como parte do programa Embarcatech.

## 🤝 Contribuições

Contribuições são bem-vindas! Sinta-se à vontade para abrir issues ou pull requests.

## 📚 Referências

- [Raspberry Pi Pico SDK Documentation](https://www.raspberrypi.com/documentation/pico-sdk/)
- [MPU6050 Datasheet](https://invensense.tdk.com/products/motion-tracking/6-axis/mpu-6050/)
- [SSD1306 Datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf)

---

⚡ Desenvolvido com DMA para máxima eficiência!