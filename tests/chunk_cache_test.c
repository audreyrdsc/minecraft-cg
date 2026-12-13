#include "../include/chunk_cache.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int x, z, existe;
    unsigned char blocos[CHUNK_BLOCOS];
} Gravado;
typedef struct {
    Gravado dados[8];
    int falhaGravacao, falhaLeitura, gerados, gravados;
} Contexto;

static int carrega(void *ptr, int x, int z, unsigned char *dados)
{
    Contexto *c = ptr;
    int i;
    if (c->falhaLeitura) return -1;
    for (i = 0; i < 8; i++)
        if (c->dados[i].existe && c->dados[i].x == x && c->dados[i].z == z) {
            memcpy(dados, c->dados[i].blocos, CHUNK_BLOCOS); return 1;
        }
    return 0;
}
static int grava(void *ptr, int x, int z, const unsigned char *dados)
{
    Contexto *c = ptr;
    int i;
    if (c->falhaGravacao) return 0;
    for (i = 0; i < 8; i++)
        if (!c->dados[i].existe || (c->dados[i].x == x && c->dados[i].z == z)) {
            c->dados[i].existe = 1; c->dados[i].x = x; c->dados[i].z = z;
            memcpy(c->dados[i].blocos, dados, CHUNK_BLOCOS); c->gravados++; return 1;
        }
    return 0;
}
static int gera(void *ptr, int x, int z, unsigned char *dados)
{
    Contexto *c = ptr;
    c->gerados++;
    memset(dados, (unsigned char)((unsigned int)x * 37u ^ (unsigned int)z * 19u), CHUNK_BLOCOS);
    return 1;
}

int main(void)
{
    Contexto c = {0};
    ChunkCache *cache = criaChunkCache(2, carrega, grava, gera, &c);
    unsigned char b;
    unsigned char dados[CHUNK_BLOCOS];
    assert(cache);
    assert(escreveChunkCache(cache, -1, 3, -17, 42));
    assert(leChunkCache(cache, -1, 3, -17, &b) && b == 42);
    assert(leChunkInteiro(cache, -1, -2, dados));
    assert(dados[((15 * ALTURA_MUNDO + 3) * CHUNK_LADO) + 15] == 42);
    dados[((15 * ALTURA_MUNDO + 3) * CHUNK_LADO) + 15] = 43;
    assert(escreveChunkInteiro(cache, -1, -2, dados));
    assert(leChunkCache(cache, -1, 3, -17, &b) && b == 43);
    /* Liberacao por distancia grava antes de descartar, inclusive em x/z negativos. */
    assert(escreveChunkCache(cache, -1, 3, -17, 44));
    c.falhaGravacao = 1;
    assert(!descarregaChunksDistantes(cache, 100, -100, 1));
    assert(leChunkCache(cache, -1, 3, -17, &b) && b == 44);
    c.falhaGravacao = 0;
    assert(descarregaChunksDistantes(cache, 100, -100, 1));
    assert(quantidadeChunksCache(cache) == 0);
    assert(leChunkCache(cache, -1, 3, -17, &b) && b == 44);
    assert(escreveChunkCache(cache, -1, 3, -17, 43));
    assert(escreveChunkCache(cache, 0, 3, 0, 99));
    assert(quantidadeChunksCache(cache) == 2);
    c.falhaGravacao = 1;
    assert(!leChunkCache(cache, 32, 3, 0, &b));
    assert(quantidadeChunksCache(cache) == 2);
    assert(leChunkCache(cache, -1, 3, -17, &b) && b == 43);
    assert(!destroiChunkCache(cache));
    c.falhaGravacao = 0;
    assert(leChunkCache(cache, 32, 3, 0, &b));
    assert(leChunkCache(cache, 0, 3, 0, &b) && b == 99);
    c.falhaLeitura = 1;
    assert(!leChunkCache(cache, 64, 3, 0, &b));
    c.falhaLeitura = 0;
    assert(leChunkCache(cache, -1, 3, -17, &b) && b == 43);
    assert(!leChunkCache(cache, 0, -1, 0, &b));
    assert(descarregaChunkCache(cache));
    assert(quantidadeChunksCache(cache) == 0);
    assert(leChunkCache(cache, -1, 3, -17, &b) && b == 43);
    {
        int i;
        for (i = -5000; i <= 5000; ++i) {
            assert(leChunkCache(cache, i * CHUNK_LADO, 3, -i * CHUNK_LADO, &b));
            assert(descarregaChunksDistantes(cache, i, -i, 2));
            assert(quantidadeChunksCache(cache) <= 2);
        }
        assert(leChunkCache(cache, -1, 3, -17, &b) && b == 43);
    }
    assert(destroiChunkCache(cache));
    puts("chunk_cache_test: OK");
    return 0;
}
