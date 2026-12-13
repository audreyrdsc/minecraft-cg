#ifndef MINECRAFT_CG_CHUNK_CACHE_H
#define MINECRAFT_CG_CHUNK_CACHE_H

#include <stddef.h>
#include "config.h"

#define CHUNK_BLOCOS ((size_t)CHUNK_LADO * ALTURA_MUNDO * CHUNK_LADO)

/* Os dados sao indexados por (x local, y, z local), nessa ordem.
   carregar retorna 1 se encontrou dados, 0 se nao existem e -1 em erro. */
typedef int (*ChunkCarrega)(void *contexto, int chunkX, int chunkZ, unsigned char *dados);
typedef int (*ChunkGrava)(void *contexto, int chunkX, int chunkZ, const unsigned char *dados);
typedef int (*ChunkGera)(void *contexto, int chunkX, int chunkZ, unsigned char *dados);
typedef struct ChunkCache ChunkCache;

ChunkCache *criaChunkCache(size_t capacidade, ChunkCarrega carrega, ChunkGrava grava,
                           ChunkGera gera, void *contexto);
/* Retorna 0 se algum chunk alterado nao puder ser gravado. */
int descarregaChunkCache(ChunkCache *cache);
/* Libera entradas fora do quadrado de raio (em chunks). Falhas preservam
   a entrada correspondente; as demais ainda podem ser liberadas. */
int descarregaChunksDistantes(ChunkCache *cache, int centroX, int centroZ, unsigned raio);
/* Libera somente depois de gravar todas as alteracoes. Retorna 0 e preserva
   a cache se ocorrer falha, permitindo ao chamador tentar novamente. */
int destroiChunkCache(ChunkCache *cache);
/* Leituras e escritas carregam ou geram o chunk. Em falha retornam 0.
   A escrita marca o chunk como alterado somente se o valor mudar. */
int leChunkCache(ChunkCache *cache, int x, int y, int z, unsigned char *bloco);
int escreveChunkCache(ChunkCache *cache, int x, int y, int z, unsigned char bloco);
/* Copia integralmente um chunk; os ponteiros nao ficam associados a cache. */
int leChunkInteiro(ChunkCache *cache, int chunkX, int chunkZ, unsigned char *dados);
int escreveChunkInteiro(ChunkCache *cache, int chunkX, int chunkZ, const unsigned char *dados);
size_t quantidadeChunksCache(const ChunkCache *cache);

#endif
