# Firmware do Sabiá Lite

É o firmware do [Sabiá](https://github.com/jordan-malovini/sabia/tree/main/firmware) (commit `24a906a`) sem a
estação meteorológica. Compila, grava e funciona do mesmo jeito; o que muda está abaixo.

## O que é diferente do Sabiá

| Sabiá | Sabiá Lite |
| --- | --- |
| BME280/BMP280 e sensor de luz no I2C | não tem; temperatura, umidade e pressão vêm do Ninho |
| Pluviômetro no GPIO 14 | não tem; a chuva do dia vem do Ninho e vira basculadas (`ajustes.mmPorBasculada`) |
| Anemômetro no GPIO 13 | não tem; "Usar o vento do Ninho" em Ajustes troca o vento da previsão pelo da estação |
| sabia.local, rede SABIA | sabialite.local, rede SABIA-LITE |
| Memória (NVS) "sabia" | "sabialite" |

O clima entra por uma função só, `climaNinhoReceber(leitura, chuvaHojeMm)` em `src/clima_ninho.cpp`. É ali que a
comunicação com o Ninho vai chegar. Sem notícia por 15 minutos, o clima conta como "sem leitura" (o Sabiá faz o
mesmo quando o sensor some) e o vento volta para a previsão.

## Testar sem o Ninho

No monitor serial (115200):

```
ninho 27.5 64 1011 3.2 2.1 4.0
```

= temperatura °C, umidade %, pressão hPa, chuva de hoje mm, vento m/s, rajada m/s.

## Compilar

Igual ao Sabiá: `pio run -e esp32s3` (ou `esp32s3-n16r8`) e `pio test -e native`. O GitHub Actions faz isso a cada
push e publica o firmware em Releases quando entra na main.
