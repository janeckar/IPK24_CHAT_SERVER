# IPK24CHAT_server
- Autor: Radek Janečka
- email: xjanec34@stud.fit.vutbr.cz
- datum: 22. 4. 2024

##  Obsah
- [1. Teorie](#1-teorie)
  - [1.1. UDP](#11-udp)
  - [1.2. TCP](#12-tcp)
- [2. Návrh](#2-návrh)
- [3. Implementace](#3-implementace)
- [4. Testování](#4-testování)
- [Literatura](#literatura)

## 1. Teorie
Protokol ipk24chat definuje varinty protokolu nad UDP a TCP protokolem transportní vrstvy.
V TCP variantě jsou zprávy posílány textově a UDP varianta zasílá pakety v binární podobě.

Pro správné fungování aplikace je nutné, aby fungovaly všechny vrstvy sítě správně. Například aplikační data na úrovni transportní vrstvy jsou v případě UDP paketů obaleny UDP hlavičkou, 
internetová vrstva přidá IP hlavičku a na fyzické vrstvě jsou pakety zabaleny do tzv. rámců. Zatímco TCP pakety dostanou na transportní vrstvě TCP hlavičku, která je větší než hlavička 
UDP paketu, protože TCP protokol zaručuje mnohem více vlastností přenosu než UDP transportní protokol.
### 1.1. UDP
Udp nezaručuje spolehlivý přenos dat, nekontroluje duplikace paketů, může docházet ke ztrátě paketů, k jejich spřeházení pořadí. Obstarání spolehlivosti doručení ,
kontroly duplicitních paketů a spřeházených paketů si musí aplikace zajistit sama.
### 1.2. TCP
TCP zaručuje spolehlivý přenos mezi dvěmi účastníky komunikace. Je nutné inicializovat spojení 3 way handshakem. TCP zaručuje
doručení zpráv ve správném pořadí. Využívá potvrzovacích zpráv k potvrzení, že daná zpráva dorazila. Data jsou přenášena jako kontinuální
tok bytů.
## 2. Návrh
![image](img/classPacket__inherit__graph.png)
![image](img/classSession__inherit__graph.png)  
Je využito objektového tak i funkcionálního návrhu. Třída _Packet_ zajišťuje základní rozhraní pro odvozené třídy. Třída _TCP_Packet_ 
dědí od třídy Packet a implementuje metody z abstraktní třídy a implementuje další metody pro správnou reprezentaci TCP varianty paketů protokolu
IPK24-CHAT. Dále existuje třída _UDP_Packet_, která dědí od třídy _Packet_. Tato třída rozšiřuje rozhraní pro UDP variantu protokolu IPK24-CHAT
a dále od ní dědí třídy, které reprezentují jednotlivé typy zpráv protokolu IPK24-CHAT.  

Třída Session propojuje dvě třídy TCP_Session a UDP_Session, které slouží pro řízení jednotlivých variant protokolu IPK24-CHAT. Třída Session
implementuje společné vlastnosti obou variant, co si musí udžet za informace klientská aplikace.  

Třídy s označením Transmission a příznačnou předponou s typem transportního protokolu, kterého využívaní. Tak se tyto dvě třídy starají o logiku odesílání 
odesílání a příjímání paketů pro jednotlivé varianty transportních protokolů. Pro UDP variantu jsou zde navíc implementovány mechanismy pro 
znovuzaslání paketů a počítání počtu pokusů o zaslaní.


## 3. Implementace
Pro asynchronní chování serveru bylo využito syst0mov0ho volání epoll z hlavičkového souboru sys/epoll.h. Pomocí kterého je sledován welcome socket a příchozí pakety
v již otevřených spojení. 

Zatím není ošetřen případ kdy by se mohlo stát, že send metoda odešle méně dat než bylo původně zamíšleno a tím může dojít nakonec ke ztrátě dat.

Ukončení serveru pomocí signálu SIGINT. Dojde k ukončení všech spojení a až pak k ukončení serveru.

TCP varianta není implementována.

Server neposílá zprávy ostatním klientům při prvním napojení do kanálu a při odpojení klienta. Při změně kanálu je vše oznámeno.

## 4. Testování
Bylo provedeno minimální testování mezi klientem a serverem.

## Literatura
Kerrisk, M. _poll(2)_ [online]. Revidováno 22. 12. 2023 [cit. 1. 4. 2024]. Dostupné z: https://man7.org/linux/man-pages/man2/poll.2.html

_send(2)_ [online]. Revidováno 27. 4. 2020 [cit. 1. 4. 2024]. Dostupné z: https://man.freebsd.org/cgi/man.cgi?query=send&sektion=2&apropos=0&manpath=FreeBSD+14.0-RELEASE+and+Ports