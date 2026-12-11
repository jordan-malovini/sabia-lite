# SABIÁ LITE

**Controlador de irrigação só com relés e tela**

Versão enxuta do [Sabiá](https://github.com/jordan-malovini/sabia): controla os setores e a bomba, tem a tela na tampa, e recebe o clima e o solo da central [NINHO](https://github.com/jordan-malovini/ninho) em vez de medir sozinho.

Autor: Jordan · Projeto futuro (só ideia, nada comprado) · Dezembro de 2026

---

## Sabiá ou Sabiá Lite?

| | Sabiá (Completo) | Sabiá Lite |
| --- | --- | --- |
| Repositório | [sabia](https://github.com/jordan-malovini/sabia) | este |
| Relés, bomba, tela e encoder | sim | sim |
| Estação meteorológica | dentro da caixa | não; vem do [Bem-te-vi](https://github.com/jordan-malovini/bem-te-vi) pela central |
| Rede | Wi-Fi da casa e Google Drive | LoRa até o NINHO; o Drive fica só no NINHO |
| Para quem | lugar com Wi-Fi, tudo numa caixa só | ecossistema completo, Wi-Fi longe |

## Por que existe

- **Libera pinos:** sem os sensores de clima, os pinos sobram para mais setores e para o rádio LoRa.
- **Mais setores:** com um expansor I2C MCP23017 (16 saídas por chip, até 8 chips no mesmo barramento), uma placa de 16 relés inteira cabe em dois pinos. Hoje são 8 setores e a bomba; um lugar com 15 setores também cabe.
- **Caixa menor e circuito mais simples:** ESP, tela, relés e rádio.

## Papel no ecossistema

- Fica sempre na tomada, então fica ligado o tempo todo: manda o estado das regas ao NINHO e recebe dele as ordens, a chuva, a temperatura e a umidade do solo.
- **Continua regando sozinho se o NINHO cair**, pela agenda guardada nele, como o Sabiá já faz sem rede.
- A lógica de rega (agenda, fila, um setor por vez, balanço hídrico que só economiza) vem do Sabiá.

## Ideia inicial de hardware

| Peça | Observação |
| --- | --- |
| ESP32-S3 (o mesmo do Sabiá) | Reaproveita o firmware |
| Placa de relés (8 ou 16) | Via MCP23017 no I2C quando forem muitos setores |
| Tela ST7920 e encoder | Iguais ao Sabiá |
| RTC DS3231 | A agenda não pode depender da central |
| Módulo LoRa 915 MHz | SPI, igual ao do NINHO |

## Estado

Só ideia, registrada em 11/12/2026. **As peças só serão compradas depois que o João-de-Barro estiver pronto.** O mapa geral do ecossistema está em [joao-de-barro/docs/ecossistema.md](https://github.com/jordan-malovini/joao-de-barro/blob/main/docs/ecossistema.md).

## Licença

- **Firmware, ferramentas e documentação:** MIT
- **Hardware:** CC BY-SA 4.0
