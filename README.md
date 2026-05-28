# a2s-protocol

Implementação simples em C (header-only) do protocolo **A2S (Source Engine Server Queries)**.

Veja a documentação oficial:  
https://developer.valvesoftware.com/wiki/Server_queries

---

## O que é o A2S?

O **A2S (Application to Server)** é o protocolo usado por servidores da Source Engine para responder consultas via **UDP**.

Ele permite obter informações de servidores multiplayer como:

- Nome do servidor
- Mapa atual
- Jogadores online
- Slots máximos
- Lista de jogadores
- Regras do servidor

---

## Como o protocolo funciona

Segundo os docs, todas as queries A2S usam UDP e seguem um formato binário:

- Todos os pacotes começam com um **header de 32-bit (-1 ou -2)**  
- Dados são enviados em **little-endian**
- Strings são **UTF-8 terminadas em `\0`**
- Respostas podem ser **single-packet ou multi-packet**

---

## Tipos de Request suportados

A biblioteca implementa os principais queries descritos no protocolo oficial:

### A2S_INFO
Retorna informações gerais do servidor.

Exemplo de dados retornados:
- Nome
- Mapa
- Jogo
- Players / Max players
- Bots
- VAC status

Header: `0x54 ('T')`

---

### A2S_PLAYER
Retorna lista de jogadores conectados.

Fluxo:
1. Envia request com `-1` (challenge)
2. Recebe `S2C_CHALLENGE`
3. Reenvia request com challenge

Header: `0x55 ('U')`  
Response: `0x44 ('D')`

---

## Challenge System

Conforme a Valve documenta:

> “ANY A2S query may return a S2C_CHALLENGE response”

O cliente deve repetir a query com o token recebido

---

## Exemplo de uso

```c
#define A2S_IMPLEMENTATION
#include "a2s.h"

A2SInfo info;

if (a2s_info("127.0.0.1", 27015, &info) == 0)
{
    printf("Server: %s\n", info.name);
    printf("Map: %s\n", info.map);
    printf("Players: %d/%d\n",
        info.players,
        info.max_players);
}
