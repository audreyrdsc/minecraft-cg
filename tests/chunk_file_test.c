#include "../include/chunk_file.h"
#include "../include/chunk_cache.h"
#include "../include/worldgen.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define criaDiretorio(p) _mkdir(p)
#define removeDiretorio(p) _rmdir(p)
#else
#include <sys/stat.h>
#include <unistd.h>
#define criaDiretorio(p) mkdir(p, 0700)
#define removeDiretorio(p) rmdir(p)
#endif

int main(void)
{
    const char *dir = "tests/.mcg_chunk_file_test";
    const char *arquivo = "tests/.mcg_chunk_file_test/chunk_123_2_-2_3.dat";
    ChunkArquivo ctx = {dir, 123u, 2u};
    ChunkCache *cache;
    unsigned char bloco, dados[CHUNK_BLOCOS], sentinela[CHUNK_BLOCOS];
    FILE *f;
    /* Falha se a pasta existir: nenhum arquivo anterior e sobrescrito. */
    assert(criaDiretorio(dir) == 0);
    defineSementeMundo(ctx.seed); defineVersaoGerador((int)ctx.versaoGerador);
    memset(sentinela, 77, sizeof(sentinela));
    assert(carregaChunkArquivo(&ctx, -2, 3, sentinela) == 0);
    cache = criaChunkCache(1, carregaChunkArquivo, gravaChunkArquivo, geraChunkProcedural, &ctx);
    assert(cache);
    assert(escreveChunkCache(cache, -17, 4, 48, 77));
    assert(leChunkCache(cache, 32, 4, 0, &bloco)); /* grava o chunk modificado */
    assert(leChunkCache(cache, -17, 4, 48, &bloco) && bloco == 77);
    assert(escreveChunkCache(cache, -17, 4, 48, 78));
    f = fopen("tests/.mcg_chunk_file_test/chunk_123_2_-2_3.dat.tmp", "wb");
    assert(f && fclose(f) == 0);
    assert(!destroiChunkCache(cache));
    assert(leChunkCache(cache, -17, 4, 48, &bloco) && bloco == 78);
    assert(carregaChunkArquivo(&ctx, -2, 3, dados) == 1);
    assert(dados[((15 * ALTURA_MUNDO + 4) * CHUNK_LADO)] == 77);
    assert(remove("tests/.mcg_chunk_file_test/chunk_123_2_-2_3.dat.tmp") == 0);
    assert(destroiChunkCache(cache)); /* substitui o arquivo existente */
    assert(carregaChunkArquivo(&ctx, -2, 3, dados) == 1);
    assert(dados[((15 * ALTURA_MUNDO + 4) * CHUNK_LADO)] == 78);
    assert(rename(arquivo, "tests/.mcg_chunk_file_test/chunk_123_2_-2_3.dat.bak") == 0);
    f = fopen("tests/.mcg_chunk_file_test/chunk_123_2_-2_3.dat.tmp", "wb");
    assert(f && fclose(f) == 0);
    assert(carregaChunkArquivo(&ctx, -2, 3, dados) == -1);
    assert(remove("tests/.mcg_chunk_file_test/chunk_123_2_-2_3.dat.tmp") == 0);
    assert(carregaChunkArquivo(&ctx, -2, 3, dados) == 1);
    assert(dados[((15 * ALTURA_MUNDO + 4) * CHUNK_LADO)] == 78);
    assert(gravaChunkArquivo(&ctx, -2, 3, dados)); /* backup foi restaurado */
    f = fopen(arquivo, "r+b"); assert(f);
    assert(fseek(f, 30, SEEK_SET) == 0 && fputc(123, f) != EOF && fclose(f) == 0);
    memset(sentinela, 77, sizeof(sentinela));
    assert(carregaChunkArquivo(&ctx, -2, 3, sentinela) == -1);
    assert(sentinela[0] == 77 && sentinela[CHUNK_BLOCOS - 1] == 77);
    assert(remove(arquivo) == 0);
    assert(removeDiretorio(dir) == 0);
    puts("chunk_file_test: OK");
    return 0;
}
