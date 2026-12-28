# Changelog

## [0.1] - em desenvolvimento

### Trazido do Sabiá (24/12/2026, até o commit `4af2f96`)
- Volta automática: um firmware novo que reinicia nos primeiros 5 minutos volta sozinho para o anterior.
- A internet (Drive, e-mail, previsão e hora) roda numa tarefa própria: rede ruim não trava a página.
- Rega perdida numa queda de energia é refeita (até 3 h depois; dá para desligar) e a pausa tem limite de 60 min.
- Caixa-preta da última reinicialização, alertas por e-mail (desligados de fábrica), evaporação pela internet como
  padrão, calculadora de taxa do setor e aviso de chuva que o Bem-te-vi não marcou. Saiu o `/teste-pinos`.

### Mudado e corrigido (24/12/2026)
- O sensor de solo decide cada setor **na hora em que ele vai começar**, e não só quando a agenda chama; sensor do
  rádio sem limites próprios usa a faixa que ele mesmo informa.
- Depois de uma queda de energia, o que veio da agenda volta marcado assim (ainda espera o vento e confere o solo).
- Sem entrar, a página não mostra o endereço do Drive, o nome do Wi-Fi nem a localização.
- A atualização pelo Wi-Fi recusa o firmware de outro módulo.
- Relógio: leitura sem sentido (fio solto, sem bateria) não vale; usa a hora da internet e acerta o relógio.
- LoRa: o DIO1 saiu do GPIO 44 (preso ao chip da porta USB) para o 3. Quem já salvou os pinos troca em Ajustes.
- Rótulos ligados aos campos nos Ajustes.
- O Drive usa o script único de todos os módulos (`comum/drive/Sitio.gs`); saiu `tools/drive`.
- Plataforma do PlatformIO com versão fixa, e o CI confere se a volta automática está no firmware.
- O fuso vale desde que a placa liga: um reinício sem Wi-Fi não adianta mais o relógio em 3 h quando a hora vem
  da internet.
- Sensor sem notícia há muito tempo não volta a parecer novo.

### Atualizado (13/12/2026)
- Base comum 0.4.0: ajustes pelo rádio em pedaços (`ComumLogica/src/Ajustes.h`, com testes) e o lado do módulo
  (`ComumRede/src/AjustesRadio.h`); `lerConfig()` e `aplicarConfig()` na base, usados pela página e pelo rádio.
- O Sabiá Lite ainda não tem rádio: quando o LoRa dele existir, basta ligar `ajustesRadioReceber()` como no Bem-te-vi.

### Mudado (13/12/2026)
- Página pronta para aparecer dentro do Ninho: endereços relativos ("./api/...", funcionam direto e pelo Ninho em
  `/m/<n>/`) e `?embutido` no endereço mostra só os Ajustes, sem menu. O Ninho usa isso em Ajustes de cada módulo,
  com a mesma tela daqui, em vez de um formulário próprio.
- Os Ajustes são redesenhados quando a sessão muda na primeira resposta do controlador.

### Adicionado (13/12/2026)
- Comando `climaNinho` no `/api/comando`: é por ele que o Ninho entrega o clima do Bem-te-vi (antes o clima só
  entrava pelo comando `ninho` do monitor serial). Clima vazio é recusado e não conta como estação.

### Mudado (13/12/2026)
- Sem Bem-te-vi a página fica só com a irrigação: os números do clima (chuva, temperatura, chuva no mês, evaporação
  e vento), a barra "Água no solo" de cada setor e a guia Clima só aparecem quando chegou clima do Ninho nas últimas 24 h (`sistema.temEstacao` no
  `/api/estado`). Na demonstração, `?sem-estacao` no fim do endereço mostra como fica sem a estação.

### Atualizado (13/12/2026)
- Base comum 0.3.0: o gráfico comum ganhou pontos soltos (um por leitura), troca de forma na Semana e no Mês,
  séries só na dica e cartões que somem; a guia Clima ganhou o gráfico de raios (só aparece com detector).

### Atualizado (13/12/2026)
- Pasta `comum/` na versão 0.2.0 (gráficos do Clima). A página do Sabiá Lite não muda.

### Adicionado (12/12/2026)
- `tools/drive`, `tools/painel`, `tools/painel-drive` e `docs/drive.md` copiados do Sabiá, com o nome SABIA-LITE
  (pasta `SABIA-LITE` no Drive). O firmware já envia ao Drive igual ao Sabiá; faltava o script que recebe.

### Mudado (11/12/2026)
- O firmware passou a ser o do Sabiá inteiro (commit `24a906a`), sem a estação meteorológica: saíram BME280/BMP280,
  sensor de luz, pluviômetro e anemômetro (pinos 13 e 14 livres para o LoRa).
- O clima (temperatura, umidade, pressão, chuva e vento) passa a vir do Ninho: `climaNinhoReceber` em
  `src/clima_ninho.cpp`. A chuva vira "basculadas" para o registro e o balanço hídrico continuarem iguais.
  Comando serial `ninho` para testar sem a comunicação.
- Página: marca SABIÁ LITE, endereço sabialite.local, rede SABIA-LITE. Saíram os ajustes da estação e do anemômetro;
  ficou "Clima e solo" e "Usar o vento do Ninho". Status mostra se o clima do Ninho está chegando.
- A página voltou a ser a do Sabiá (`data/index.html`), não a montada de `comum/`. O envio do estado ao Ninho
  por ESP-NOW da primeira versão saiu e volta junto com a comunicação.
- Workflow copiado do Sabiá: testes, compilação das duas placas (esp32s3 e esp32s3-n16r8) e Releases.

### Adicionado
- Estrutura do repositório no padrão do Sabiá e do João-de-Barro.
- Base comum (`comum/`): página com a mesma cara do Sabiá (barra lateral, guias embaixo, Ajustes com senha,
  modo demonstração), gráfico Dia/Semana/Mês, rede própria + Wi-Fi da casa, hora, atualizar pelo Wi-Fi e a
  mensagem de rádio de 16 bytes do ecossistema.
- Controlador de setores e bomba do Sabiá (`lib/Irrigacao`, copiada com os testes); ligar e parar pela página;
  envio do estado ao Ninho por ESP-NOW.
