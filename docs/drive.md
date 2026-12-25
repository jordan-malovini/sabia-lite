# Envio do registro ao Google Drive

O SABIÁ LITE pode mandar o registro de cada dia para uma planilha no Google Drive. Quem recebe é um pequeno programa (Google Apps Script) que roda na sua conta do Google, de graça: o **script único do sítio**, [`comum/drive/Sitio.gs`](../comum/drive/Sitio.gs), o mesmo dos outros módulos.

**Estado:** o envio foi testado com uma conta de verdade em 03/12/2026 (botão "Enviar agora"), ainda com o script antigo, só do Lite. Com o script único e com o e-mail de alerta, falta o teste numa conta de verdade.

## Como funciona

- Depois da meia-noite, o controlador envia o arquivo do dia que acabou (chuva, clima, regas e eventos).
- O script grava as linhas numa planilha por semana (`SABIA-LITE 2026-S46`, por exemplo), na pasta `SITIO/SABIA-LITE` do seu Drive (ou na `SABIA-LITE` antiga, se ela já existir).
- O controlador só considera o dia enviado quando o script responde que gravou. Enquanto não responde, o arquivo fica no cartão e o envio é tentado de novo (por até 60 dias).
- Reenviar o mesmo dia não duplica linhas.
- Sem internet nada se perde: a irrigação não depende do envio, e os arquivos ficam esperando.

## Instalar o script (uma vez)

Siga o passo a passo de [`comum/drive/README.md`](../comum/drive/README.md): um script só, para todos os módulos. Se você já usava o script antigo do Lite, a pasta `SABIA-LITE` continua valendo.

## Ligar no controlador

Na página do SABIÁ LITE, em **Ajustes → Registro e nuvem**:

1. Cole o endereço em "Endereço do Apps Script".
2. Ligue "Enviar ao Google Drive".
3. Escolha de quantas em quantas horas o controlador confere se há dias a enviar (aceita fração: 0,1 h = 6 min).
4. Salve.
5. Para testar na hora, toque em **Enviar agora**: vai o registro de hoje até o momento.

O toque em "Tudo certo", no topo da página, mostra até que dia o registro já foi enviado, ou o motivo da última falha.

## E-mail de alerta

Pelo mesmo script, o SABIÁ LITE manda um e-mail quando:

- uma rega da agenda não acontece: a energia voltou tarde demais, a rega interrompida não foi retomada ou o setor caiu fora da janela de horário;
- o controlador fica **3 horas sem dar sinal** (falta de energia, internet fora ou defeito), e de novo quando ele volta;
- uma rega fica pausada além do limite e é parada;
- o controlador reinicia por erro do programa, a bateria do relógio está fraca ou um firmware novo falha e o anterior volta.

Pulos de propósito (solo com água, chuva, previsão de chuva, pausa) não geram e-mail.

### Ligar (uma vez)

1. Autorize o envio de e-mail no script: seção "E-mail de alerta" de [`comum/drive/README.md`](../comum/drive/README.md).
2. Na página do SABIÁ LITE, em **Ajustes → Registro e nuvem**, ligue "E-mail de alerta" e salve.
3. Toque em **Mandar e-mail de teste**.

## Painel no computador

Para ver as planilhas em gráficos, use [`tools/painel`](../tools/painel/README.md).

## Cuidados

- **O endereço é a chave.** Quem tiver o endereço consegue gravar linhas na sua planilha (não consegue ler nada). Não publique o endereço. Se vazar, crie uma nova implantação e troque nos ajustes.
- O controlador não confere o certificado do Google ao enviar. Os dados não são sigilosos, mas é bom saber.
- Se mudar o código do script, é preciso criar uma **nova versão** da implantação para valer.

## Formato da planilha

| Coluna | Conteúdo |
| --- | --- |
| dia | data do registro |
| tipo | `chuva`, `clima`, `rega` ou `evento` |
| hora | hora do acontecimento |
| valor1 a valor5 | chuva: mm no intervalo de 10 min. Clima: máxima, mínima, umidade, pressão e luz da hora. Rega: setor e segundos. Evento: o texto. |
