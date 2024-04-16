# IPK24CHAT_server
- Autor: Radek Janečka
- email: xjanec34@stud.fit.vutbr.cz
- datum: 27. 3. 2024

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

Třída Command se stará o zpracování příkazů od uživatele.

## 3. Implementace
Pro asynchronní chování klienta bylo využito volání poll z hlavičkového souboru poll.h. Pomocí kterého je sledován standartní vstup a příchozí pakety,
který je vytvořen před zahájením spojení. V implementaci je zajištěna kompatibilita se vstupem od uživatele, tak i přesměrování
souboru na stdin a dokonce i přesměrování textového souboru pomocí roury. A navíc u TCP komunikace se pomocí toho volání lze dozvědět, že server uzavřel spojení pro
nově příchozí pakety od serveru. 

Zatím není ošetřen případ kdy by se mohlo stát, že send metoda odešle méně dat než bylo původně zamíšleno a tím může dojít nakonec ke ztrátě dat.

Ukončení klienta v chybovém stavu je provedeno s návratovou hodnotou EXIT_FAILURE.

## 4. Testování
Testy byly provedeny s referenčním serverem. V síti FIT VUT, do které jsem se napojil pomocí Open VPN. Každý test níže obsahuje vstupy, které dostal 
klient a co následně klient vypsal na výstup.
### UDP - Běžná komunikace
#### Vstup klienta:
```text
/auth xjanec34 valid-secret-with-some-randomness Temeraire
/join trubadur
zprava pro test
/rename Marigold
/join bard
Na svou loutnu hral.
```
#### Očekávaný i Skutečný výstup:
```text
$ ./ipk24chat-client -t udp -s anton5.fit.vutbr.cz <test/no_error.txt
Success: Authentication successful.
Server: Temeraire joined trubadur.
Success: Channel trubadur successfully joined.
Server: Marigold joined bard.
Success: Channel bard successfully joined.  
```

### UDP - První příkaz AUTH nemá validní secret
#### Vstup klienta:
```text
/auth notvalid invalid_secret Temeraire
/auth xjanec34 valid-secret-with-some-randomness Temeraire
/join trubadur
zprava pro test
/rename Marigold
/join bard
Na svou loutnu hral.
```
#### Očekávaný i Skutečný výstup:
```text
$ ./ipk24chat-client -t udp -s anton5.fit.vutbr.cz <test/invalid_secret.txt
ERR: Type '/help' for supported Commands.
Success: Authentication successful.
Server: Temeraire joined trubadur.
Success: Channel trubadur successfully joined.
Server: Marigold joined bard.
Success: Channel bard successfully joined.  
```

### UDP - První příkaz AUTH má validní, ale špatný secret
#### Vstup klienta:
```text
/auth notvalid invalid0secret Temeraire
/auth xjanec34 valid-secret-with-some-randomness Temeraire
/join trubadur
zprava pro test
/rename Marigold
/join bard
Na svou loutnu hral.
```
#### Očekávaný i Skutečný výstup:
```text
$ ./ipk24chat-client -t udp -s anton5.fit.vutbr.cz <test/bad_secret.txt
Failure: Authentication failed - Provided user secret is not valid.
Success: Authentication successful.
Server: Temeraire joined discord.general.
Server: Temeraire joined trubadur.
Success: Channel trubadur successfully joined.
Server: Marigold joined bard.
Success: Channel bard successfully joined.  
```

### TCP - Běžná komunikace
#### Vstup klienta:
```text
/auth xjanec34 valid-secret-with-some-randomness Temeraire
/join trubadur
zprava pro test
/rename Marigold
/join bard
Na svou loutnu hral.
```
#### Očekávaný i Skutečný výstup:
```text
$ ./ipk24chat-client -t tcp -s anton5.fit.vutbr.cz <test/no_error.txt
Success: Authentication successful.
Server: Temeraire joined discord.general.
Server: Temeraire joined trubadur.
Success: Channel trubadur successfully joined.
Server: Marigold joined bard.
Success: Channel bard successfully joined.
```

### TCP - První příkaz AUTH nemá validní secret
#### Vstup klienta:
```text
/auth notvalid invalid_secret Temeraire
/auth xjanec34 valid-secret-with-some-randomness Temeraire
/join trubadur
zprava pro test
/rename Marigold
/join bard
Na svou loutnu hral.
```
#### Očekávaný i Skutečný výstup:
```text
$ ./ipk24chat-client -t tcp -s anton5.fit.vutbr.cz <test/invalid_secret.txt
ERR: Type '/help' for supported Commands.
Success: Authentication successful.
Server: Temeraire joined discord.general.
Success: Channel trubadur successfully joined.
Server: Temeraire joined trubadur.
Server: Marigold joined bard.
Success: Channel bard successfully joined.
```
## Literatura
Kerrisk, M. _poll(2)_ [online]. Revidováno 22. 12. 2023 [cit. 1. 4. 2024]. Dostupné z: https://man7.org/linux/man-pages/man2/poll.2.html

_send(2)_ [online]. Revidováno 27. 4. 2020 [cit. 1. 4. 2024]. Dostupné z: https://man.freebsd.org/cgi/man.cgi?query=send&sektion=2&apropos=0&manpath=FreeBSD+14.0-RELEASE+and+Ports

