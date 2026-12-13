#include "../include/world.h"
#include "../include/chunk_cache.h"
#include "../include/worldgen.h"
#include "../include/blocks.h"
#include "../include/player.h"
#include <assert.h>
#include <stdio.h>

typedef struct { ChunkCache *cache; int falha; } Contexto;
void cancelaMontaria(void) {}
static int le(void *ptr, int x, int y, int z, unsigned char *bloco)
{
    Contexto *ctx = ptr;
    return !ctx->falha && leChunkCache(ctx->cache, x, y, z, bloco);
}
static int escreve(void *ptr, int x, int y, int z, unsigned char bloco)
{
    Contexto *ctx = ptr;
    return !ctx->falha && escreveChunkCache(ctx->cache, x, y, z, bloco);
}
static int grava(void *ptr, int x, int z, const unsigned char *dados)
{
    (void)ptr; (void)x; (void)z; (void)dados;
    return 1;
}

int main(void)
{
    Contexto ctx = {0};
    unsigned int revisao;
    defineSementeMundo(12345u);
    ctx.cache = criaChunkCache(4, NULL, grava, geraChunkProcedural, NULL);
    assert(ctx.cache);
    assert(!dentroDoMundo(-1, 3, 0));
    colocaBloco(VIDRO, 1, 3, 1);
    inicializaChunks();
    gravaFacesCache(0, 3, 0, 7);
    assert(cacheFacesValido(0, 3, 0));
    defineMundoExterno(le, escreve, &ctx);
    assert(!cacheFacesValido(0, 3, 0));
    assert(dentroDoMundo(-1, 3, 0) && dentroDoMundo(128, 3, 0));
    assert(!dentroDoMundo(-1, -1, 0) && !dentroDoMundo(10000001, 3, 0));
    assert(blocoNoMundo(1, 3, 1) == VIDRO);
    revisao = revisaoMundo;
    colocaBloco(VIDRO_AZUL, -1, 15, 0);
    assert(blocoNoMundo(-1, 15, 0) == VIDRO_AZUL && revisaoMundo == revisao + 1);
    assert(blocoTopoMapa(-1, 0, NULL) == VIDRO_AZUL);
    ctx.falha = 1;
    limpaErroMundoExterno();
    assert(blocoNoMundo(128, 4, 0) == PEDRA);
    assert(mundoExternoTeveErro());
    assert(blocoSolido(128, 4, 0));
    revisao = revisaoMundo;
    colocaBloco(AGUA, 128, 4, 0);
    assert(revisaoMundo == revisao);
    ctx.falha = 0;
    limpaErroMundoExterno();
    assert(!mundoExternoTeveErro());
    assert(mundoExternoTemAlerta()); /* a renderizacao limpa apenas o erro temporario */
    limpaAlertaMundoExterno();
    assert(!mundoExternoTemAlerta());
    gravaFacesCache(0, 3, 0, 7);
    defineMundoExterno(NULL, NULL, NULL);
    assert(!cacheFacesValido(0, 3, 0));
    assert(!dentroDoMundo(-1, 3, 0) && blocoNoMundo(1, 3, 1) == VIDRO);
    assert(destroiChunkCache(ctx.cache));
    puts("world_external_test: OK");
    return 0;
}
