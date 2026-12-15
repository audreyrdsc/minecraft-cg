#include "../include/chunk_cache.h"
#include "../include/chunks.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int x, z, ativo, alterado;
    uint64_t acesso;
    unsigned char blocos[CHUNK_BLOCOS];
} EntradaChunk;

struct ChunkCache {
    EntradaChunk *entradas;
    EntradaChunk *ultima;
    size_t capacidade, quantidade;
    uint64_t relogio;
    ChunkCarrega carrega;
    ChunkGrava grava;
    ChunkGera gera;
    void *contexto;
};

ChunkCache *criaChunkCache(size_t capacidade, ChunkCarrega carrega, ChunkGrava grava,
                           ChunkGera gera, void *contexto)
{
    ChunkCache *cache;
    if (!capacidade || !grava || !gera || capacidade > SIZE_MAX / sizeof(EntradaChunk)) return NULL;
    cache = (ChunkCache *)calloc(1, sizeof(*cache));
    if (!cache) return NULL;
    cache->entradas = (EntradaChunk *)calloc(capacidade, sizeof(*cache->entradas));
    if (!cache->entradas) { free(cache); return NULL; }
    cache->capacidade = capacidade;
    cache->carrega = carrega; cache->grava = grava; cache->gera = gera;
    cache->contexto = contexto;
    return cache;
}

static int gravaEntrada(ChunkCache *cache, EntradaChunk *entrada)
{
    if (!entrada->ativo || !entrada->alterado) return 1;
    if (!cache->grava(cache->contexto, entrada->x, entrada->z, entrada->blocos)) return 0;
    entrada->alterado = 0;
    return 1;
}

int descarregaChunkCache(ChunkCache *cache)
{
    size_t i;
    if (!cache) return 0;
    for (i = 0; i < cache->capacidade; i++)
        if (!gravaEntrada(cache, &cache->entradas[i])) return 0;
    memset(cache->entradas, 0, cache->capacidade * sizeof(*cache->entradas));
    cache->quantidade = 0;
    return 1;
}

int descarregaChunksDistantes(ChunkCache *cache, int centroX, int centroZ, unsigned raio)
{
    size_t i;
    int ok = 1;
    if (!cache) return 0;
    for (i = 0; i < cache->capacidade; ++i) {
        EntradaChunk *e = &cache->entradas[i];
        int64_t dx, dz;
        if (!e->ativo) continue;
        dx = (int64_t)e->x - centroX; dz = (int64_t)e->z - centroZ;
        if (dx >= -(int64_t)raio && dx <= (int64_t)raio &&
            dz >= -(int64_t)raio && dz <= (int64_t)raio) continue;
        if (!gravaEntrada(cache, e)) { ok = 0; continue; }
        memset(e, 0, sizeof(*e));
        --cache->quantidade;
    }
    return ok;
}

int destroiChunkCache(ChunkCache *cache)
{
    if (!cache) return 1;
    if (!descarregaChunkCache(cache)) return 0;
    free(cache->entradas);
    free(cache);
    return 1;
}

static EntradaChunk *obtemEntrada(ChunkCache *cache, int x, int z)
{
    size_t i;
    EntradaChunk *alvo = NULL;
    unsigned char dados[CHUNK_BLOCOS];
    int resultado;
    if (cache->ultima && cache->ultima->ativo &&
        cache->ultima->x == x && cache->ultima->z == z) {
        cache->ultima->acesso = ++cache->relogio;
        return cache->ultima;
    }
    for (i = 0; i < cache->capacidade; i++) {
        EntradaChunk *e = &cache->entradas[i];
        if (e->ativo && e->x == x && e->z == z) {
            e->acesso = ++cache->relogio;
            cache->ultima = e;
            return e;
        }
        if (!e->ativo) alvo = e;
        else if (!alvo || (alvo->ativo && e->acesso < alvo->acesso)) alvo = e;
    }
    /* Carregar primeiro evita perder a entrada anterior se o arquivo novo
       estiver corrompido ou o gerador falhar. */
    resultado = cache->carrega ? cache->carrega(cache->contexto, x, z, dados) : 0;
    if (resultado < 0) return NULL;
    if (resultado == 0 && !cache->gera(cache->contexto, x, z, dados)) return NULL;
    if (!gravaEntrada(cache, alvo)) return NULL;
    if (!alvo->ativo) cache->quantidade++;
    memcpy(alvo->blocos, dados, CHUNK_BLOCOS);
    alvo->x = x; alvo->z = z; alvo->ativo = 1; alvo->alterado = 0;
    alvo->acesso = ++cache->relogio;
    cache->ultima = alvo;
    return alvo;
}

static size_t indiceLocal(int x, int y, int z)
{
    return ((size_t)coordenadaLocalChunk(x) * ALTURA_MUNDO + (size_t)y) * CHUNK_LADO +
           (size_t)coordenadaLocalChunk(z);
}

int leChunkCache(ChunkCache *cache, int x, int y, int z, unsigned char *bloco)
{
    EntradaChunk *e;
    if (!cache || !bloco || y < 0 || y >= ALTURA_MUNDO) return 0;
    e = obtemEntrada(cache, coordenadaChunk(x), coordenadaChunk(z));
    if (!e) return 0;
    *bloco = e->blocos[indiceLocal(x, y, z)];
    return 1;
}

int escreveChunkCache(ChunkCache *cache, int x, int y, int z, unsigned char bloco)
{
    EntradaChunk *e;
    size_t indice;
    if (!cache || y < 0 || y >= ALTURA_MUNDO) return 0;
    e = obtemEntrada(cache, coordenadaChunk(x), coordenadaChunk(z));
    if (!e) return 0;
    indice = indiceLocal(x, y, z);
    if (e->blocos[indice] != bloco) { e->blocos[indice] = bloco; e->alterado = 1; }
    return 1;
}

int leChunkInteiro(ChunkCache *cache, int chunkX, int chunkZ, unsigned char *dados)
{
    EntradaChunk *entrada;
    if (!cache || !dados) return 0;
    entrada = obtemEntrada(cache, chunkX, chunkZ);
    if (!entrada) return 0;
    memcpy(dados, entrada->blocos, CHUNK_BLOCOS);
    return 1;
}

int escreveChunkInteiro(ChunkCache *cache, int chunkX, int chunkZ, const unsigned char *dados)
{
    EntradaChunk *entrada;
    if (!cache || !dados) return 0;
    entrada = obtemEntrada(cache, chunkX, chunkZ);
    if (!entrada) return 0;
    if (memcmp(entrada->blocos, dados, CHUNK_BLOCOS) != 0) {
        memcpy(entrada->blocos, dados, CHUNK_BLOCOS);
        entrada->alterado = 1;
    }
    return 1;
}

size_t quantidadeChunksCache(const ChunkCache *cache)
{
    return cache ? cache->quantidade : 0;
}
