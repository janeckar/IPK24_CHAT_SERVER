## Stručné informace implementovaných funkcí
- byla implementována pouze UDP varianta
- není ošetřen případ při použití send, kdy by mohlo dojít k odeslání méně bytů než klientská aplikace požaduje
- pro asynchronní chování bylo využito systémové volání epoll(...)
- server neposílá při prvotním připojení do default kanálu a odpojení z kánálu (úplné odpojení od serveru) zprávu ostatním klientům
- naopak při join zprávě je vše v pořádku, server dává vědět i ostatním klientům
