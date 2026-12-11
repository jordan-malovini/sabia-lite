# Origem

Copiado do [Sabiá](https://github.com/jordan-malovini/sabia) (`firmware/lib/Irrigacao`, commit `24a906a`, 11/12/2026),
com os testes (`firmware/test/test_*`). É a mesma lógica de rega: agenda A/B/C, fila com um setor por vez,
bomba sincronizada, balanço hídrico que só economiza, retomada depois de queda de energia e espera pelo vento.

Por enquanto é uma cópia. Quando o Sabiá Lite estiver andando, a ideia é mover esta pasta para `comum/`
e os dois Sabiás usarem a mesma, para uma correção valer nos dois.
