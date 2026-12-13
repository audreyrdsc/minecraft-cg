#include "../include/world_chunks.h"
#include "../include/world.h"
#include "../include/worldgen.h"
#include "../include/blocks.h"
#include <assert.h>
#include <stdio.h>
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
    const char *dir = "tests/.mcg_world_chunks_test";
    const char *f1 = "tests/.mcg_world_chunks_test/chunk_333_2_-1_0.dat";
    const char *f2 = "tests/.mcg_world_chunks_test/chunk_333_2_-2_0.dat";
    const char *tmp = "tests/.mcg_world_chunks_test/chunk_333_2_-1_0.dat.tmp";
    MundoChunks *m;
    FILE *f;
    assert(criaDiretorio(dir) == 0);
    defineSementeMundo(333u); defineVersaoGerador(2);
    colocaBloco(VIDRO, 1, 1, 1);
    m = abreMundoChunks(dir, 1); assert(m);
    assert(!abreMundoChunks(dir, 1));
    colocaBloco(VIDRO_AZUL, -1, 15, 1);
    assert(blocoNoMundo(-1, 15, 1) == VIDRO_AZUL);
    colocaBloco(TOCHA, -17, 15, 1); /* grava o primeiro chunk */
    assert(blocoNoMundo(-1, 15, 1) == VIDRO_AZUL);
    assert(descarregaMundoChunks(m));
    assert(fechaMundoChunks(m));
    assert(!dentroDoMundo(-1, 15, 1));
    m = abreMundoChunks(dir, 1); assert(m);
    assert(blocoNoMundo(-17, 15, 1) == TOCHA);
    assert(blocoNoMundo(-1, 15, 1) == VIDRO_AZUL);
    assert(blocoNoMundo(1, 1, 1) == VIDRO);
    colocaBloco(NEVE, -1, 15, 1);
    f = fopen(tmp, "wb"); assert(f && fclose(f) == 0);
    assert(!fechaMundoChunks(m));
    assert(blocoNoMundo(-1, 15, 1) == NEVE);
    assert(remove(tmp) == 0);
    defineSementeMundo(334u);
    assert(blocoNoMundo(-1, 15, 1) == PEDRA);
    assert(!fechaMundoChunks(m));
    defineSementeMundo(333u);
    assert(fechaMundoChunks(m));
    assert(remove(f1) == 0 && remove(f2) == 0);
    assert(removeDiretorio(dir) == 0);
    puts("world_chunks_test: OK");
    return 0;
}
