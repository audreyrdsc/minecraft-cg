#ifndef MINECRAFT_CG_WORLDGEN_H
#define MINECRAFT_CG_WORLDGEN_H

#include "config.h"

extern unsigned int sementeMundo;

void defineSementeMundo(unsigned int semente);
/* A versao 0 conserva o relevo dos saves ate a versao 8. */
void defineVersaoGerador(int versao);
int versaoGerador(void);
/* Borda imutavel da regiao migrada, na ordem esquerda, direita, fundo, frente. */
int defineBordaGerador(int lado, const unsigned char borda[4][LADO]);
int obtemBordaGerador(unsigned char borda[4][LADO]);
/* Exclusivo da comparacao segura com mundos gerados pela versao 6. */
void defineGeracaoLegada(int ativa);
int alturaProcedural(int x, int z);
int biomaProcedural(int x, int z);
int cavernaProcedural(int x, int y, int z);
int minerioProcedural(int x, int y, int z);
/* Flores decorativas distintas; nao ocupam blocos nem alteram saves. */
typedef enum {
    PLANTA_NENHUMA = 0,
    FLOR_VERMELHA,
    FLOR_LILAS,
    FLOR_AMARELA
} TipoPlanta;
TipoPlanta tipoPlantaProcedural(int x, int z);

/* Callback para ChunkCache: gera terreno e vegetacao em coordenadas globais.
   A semente e a versao do gerador devem permanecer fixas enquanto a cache existir. */
int geraChunkProcedural(void *contexto, int chunkX, int chunkZ, unsigned char *dados);

#endif
