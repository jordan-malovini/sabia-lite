# Origem

Copiado do [Sabiá](https://github.com/jordan-malovini/sabia) (`firmware/lib/Irrigacao`, commit `24a906a`, 11/12/2026),
junto com o resto do firmware e os testes (`firmware/test/test_*`), e atualizado até o commit `4af2f96` em 24/12/2026. É a mesma lógica de rega: agenda A/B/C, fila com
um setor por vez, bomba sincronizada, balanço hídrico que só economiza, retomada depois de queda de energia e espera
pelo vento.

Por enquanto é uma cópia. A ideia é mover esta pasta para `comum/` e os dois Sabiás usarem a mesma, para uma
correção valer nos dois.

Só no Lite:

- `Solo.h` / `Solo.cpp`: decisão pelos sensores de solo (João-de-Barro).
- `Controlador`: um revisor é consultado quando cada setor da agenda vai começar (o solo pode tirar ou encurtar).
- `Retomada`: a marca "veio da agenda" passa pela queda de energia. No Sabiá ela se perde, então o que volta depois de
  uma queda não espera mais o vento; vale corrigir lá também.
