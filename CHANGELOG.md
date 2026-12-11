# Changelog

## [0.1] - em desenvolvimento

### Adicionado
- Estrutura do repositório no padrão do Sabiá e do João-de-Barro.
- Base comum (`comum/`): página com a mesma cara do Sabiá (barra lateral, guias embaixo, Ajustes com senha,
  modo demonstração), gráfico Dia/Semana/Mês, rede própria + Wi-Fi da casa, hora, atualizar pelo Wi-Fi e a
  mensagem de rádio de 16 bytes do ecossistema.
- Controlador de setores e bomba do Sabiá (`lib/Irrigacao`, copiada com os testes); ligar e parar pela página;
  envio do estado ao Ninho por ESP-NOW.
