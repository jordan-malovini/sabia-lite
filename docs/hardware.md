# Hardware do Sabiá Lite

O Sabiá sem a estação do tempo: as mesmas peças de rega, a mesma placa e os mesmos pinos (`sabia/docs/hardware.md` e `sabia/docs/mapa-de-pinos.md`). O clima vem do Bem-te-vi, direto pelo rádio ou repassado pelo Ninho, e o solo vem dos João-de-Barro.

## Peças

| Função | Peça | Ligação | Precisa? |
| --- | --- | --- | --- |
| Placa | ESP32-S3 N16R8 | – | Sim |
| Setores e bomba | Placa de relés 5 V, ativa em nível baixo (8 setores + bomba = 9 relés) | 9 saídas | Sim |
| Sinal dos relés | Conversores de nível 3,3 V → 5 V (9 sinais) | – | Sim |
| Bomba | Contatora, se a corrente de partida passar do que o relé aguenta | Pelo relé da bomba | Depende da bomba |
| Hora | RTC DS3231, com pilha | I²C | Sim |
| Tela | LCD gráfico 128x64 ST7920, em modo serial | SPI (FSPI) | Sim |
| Botões | Encoder rotativo com botão | 3 entradas | Sim |
| Registro longo | Cartão microSD | SPI próprio (HSPI) | Opcional |
| Rádio | Módulo LoRa SX1262, 915 MHz, com antena | Divide o SPI da tela + 3 pinos | Opcional |
| Energia | Fonte 5 V (10 A, como no Sabiá), fusível de 3 A e TVS | – | Sim |
| Caixa | Impressa em 3D, com a rede separada do resto | – | Sim |

O que **não** tem, comparado ao Sabiá: BME280, VEML7700, pluviômetro e anemômetro. Os pinos 13 e 14, que eram da estação, ficaram para o rádio.

## Mapa de pinos (ESP32-S3)

| GPIO | Ligado em | Observação |
| --- | --- | --- |
| 4, 5, 6, 7, 15, 16, 17, 18 | Relés dos setores 1 a 8 | Ativos em nível baixo |
| 47 | Relé da bomba | |
| 10 | CS da tela (RS) | |
| 11 | MOSI: tela (R/W) **e** rádio | Barramento dividido |
| 12 | SCK: tela (E) **e** rádio | Barramento dividido |
| 21, 9 | SDA e SCL do I²C | RTC |
| 1, 2, 42 | Encoder: A, B e botão | 100 nF em cada pino |
| 38, 39, 40, 41 | Cartão SD: CS, SCK, MISO, MOSI | HSPI, separado da tela |
| 13 | MISO do rádio | A tela não usa MISO |
| 43 | CS do rádio | É saída do ESP; o serial vai pelo USB nativo |
| 3 | DIO1 do rádio | É pino de boot, mas de fábrica o ESP ignora o nível dele |
| 14 | BUSY do rádio | |
| – | RESET do rádio | Sem pino livre: fica solto (o rádio funciona sem ele; só não dá para reiniciá-lo pelo fio) |
| 48 | LED RGB da própria placa | |

Todos os pinos da placa ficam usados, menos os evitados abaixo. Os pinos do rádio são o padrão do firmware. Dá para trocar em **Ajustes › Rádio LoRa**.

### Por que o rádio divide os fios da tela

Sem a estação, sobraram só o 13 e o 14, e o rádio precisa de 6 ou 7 fios. Dividir o barramento é o jeito normal de ligar dois aparelhos SPI: o SCK e o MOSI vão para os dois, e cada um tem o seu CS. O ESP fala com um de cada vez. O firmware liga o rádio **antes** da tela, porque é ele que traz o MISO.

### Serial pelo USB nativo

Para usar o 43, a placa real (`esp32s3-n16r8`) usa o serial pelo **USB nativo**, como o Ninho e o Bem-te-vi. O monitor serial fica na porta USB marcada como "USB" (não na "UART"). Gravar continua funcionando pelas duas.

O 44 fica **sem ligar nada**: nas placas DevKitC ele está preso ao chip da porta "UART", que empurra o nível do pino e briga com qualquer sinal de fora.

### Pinos evitados

| GPIO | Motivo |
| --- | --- |
| 0, 45, 46 | Pinos de boot (strapping) |
| 44 | Preso ao chip do USB da porta "UART" |
| 8 | Não lê na placa da Rev A (teste de pinos do Sabiá) |
| 19, 20 | USB nativo |
| 26 a 32 | Memória flash |
| 33 a 37 | PSRAM octal (placa N16R8) |

## Ligações

Relés, tela, encoder, RTC, SD e alimentação ligam como no Sabiá (`sabia/docs/hardware.md`). No rádio:

| Módulo LoRa | ESP |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| SCK | GPIO 12 (junto com o E da tela) |
| MOSI | GPIO 11 (junto com o R/W da tela) |
| MISO | GPIO 13 |
| NSS (CS) | GPIO 43 |
| DIO1 | GPIO 3 |
| BUSY | GPIO 14 |
| NRST | solto |
| Antena | **sempre ligada** antes de transmitir |
