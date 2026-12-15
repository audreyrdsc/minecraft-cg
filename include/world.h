#ifndef MINECRAFT_CG_WORLD_H
#define MINECRAFT_CG_WORLD_H

#include "game_types.h"
#include "chunks.h"

#include "config.h"
#include <stdio.h>

#define MAPA_ESCALA 4
#define MAPA_RESOLUCAO (LADO * MAPA_ESCALA)

extern unsigned int revisaoMundo;
extern unsigned char mundo[LADO][ALTURA_MUNDO][LADO];

/* Backend opcional para regioes fora da area historica. As funcoes retornam
   zero em falha; o dono do contexto deve mante-lo valido ate desativacao. */
typedef int (*MundoExternoLe)(void *contexto, int x, int y, int z, unsigned char *bloco);
typedef int (*MundoExternoEscreve)(void *contexto, int x, int y, int z, unsigned char bloco);
typedef void (*MundoBlocoAlterado)(int x, int y, int z);
void defineObservadorBloco(MundoBlocoAlterado observador);
void defineMundoExterno(MundoExternoLe le, MundoExternoEscreve escreve, void *contexto);
int mundoExternoAtivo(void);
void limpaErroMundoExterno(void);
int mundoExternoTeveErro(void);
int mundoExternoTemAlerta(void);
void limpaAlertaMundoExterno(void);
void registraErroMundoExterno(void);
int dentroDoMundo(int x, int y, int z);
void colocaBloco(int tipo, int x, int y, int z);
int blocoNoMundo(int x, int y, int z);
/* Serializacao da regiao historica, independente do armazenamento interno. */
int gravaMundoBase(FILE *arquivo);
int restauraMundoBase(const unsigned char *dados, int ladoOrigem);
void limpaMundoBase(void);
int blocoTopoMapa(int x, int z, int *altura);
void geraPixelsMapa(unsigned char *pixels);
void geraPixelsMapaRegiao(unsigned char *pixels, int origemX, int origemZ);

#endif
