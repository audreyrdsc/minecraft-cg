#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "../include/chunks.h"
#include "../include/chunk_cache.h"
#include "../include/world.h"
#include "../include/worldgen.h"
#include "../include/blocks.h"

static int gravaInalterado(void *contexto, int x, int z, const unsigned char *dados)
{
    (void)contexto; (void)x; (void)z; (void)dados;
    return 1;
}

int main(void)
{
    int alturaA, biomaA, cavernaA, minerioA;
    int alturaB, biomaB, cavernaB, minerioB;
    int diferentes = 0, lagos = 0, cerejeiras = 0;
    int x, z;
    static unsigned char pixels[MAPA_RESOLUCAO * MAPA_RESOLUCAO * 3];
    static unsigned char legado[64 * ALTURA_MUNDO * 64];

    /* Tipos visuais preservam a distribuicao antiga para todas as versoes,
       inclusive nas fronteiras e nos quatro quadrantes. */
    {
        int contagem[4] = {0, 0, 0, 0}, versao;
        defineSementeMundo(20261119u);
        for (x = -64; x <= 64; x++) for (z = -64; z <= 64; z++) {
            unsigned int h = (unsigned int)x * 374761393u ^ (unsigned int)z * 668265263u ^ sementeMundo;
            int esperado = h % 5u ? PLANTA_NENHUMA : FLOR_VERMELHA + ((h >> 8) % 3u);
            TipoPlanta primeiro = tipoPlantaProcedural(x, z);
            assert((int)primeiro == esperado && primeiro == tipoPlantaProcedural(x, z));
            contagem[primeiro]++;
        }
        for (x = 0; x < 4; x++) assert(contagem[x] > 0);
        {
            TipoPlanta anterior = tipoPlantaProcedural(-16, -1);
            for (versao = 0; versao <= 5; versao++) {
                defineVersaoGerador(versao);
                assert(tipoPlantaProcedural(-16, -1) == anterior);
            }
        }
        defineVersaoGerador(2);
    }

    assert(coordenadaChunk(-17) == -2 && coordenadaLocalChunk(-17) == 15);
    assert(coordenadaChunk(-16) == -1 && coordenadaLocalChunk(-16) == 0);
    assert(coordenadaChunk(-1) == -1 && coordenadaLocalChunk(-1) == 15);
    assert(coordenadaChunk(0) == 0 && coordenadaLocalChunk(0) == 0);
    assert(coordenadaChunk(16) == 1 && coordenadaLocalChunk(16) == 0);
    assert(coordenadaLocalChunk(INT_MIN) >= 0 && coordenadaLocalChunk(INT_MIN) < CHUNK_LADO);
    assert(coordenadaLocalChunk(INT_MAX) >= 0 && coordenadaLocalChunk(INT_MAX) < CHUNK_LADO);
    legado[(7 * ALTURA_MUNDO + 3) * 64 + 11] = PEDRA;
    colocaBloco(VIDRO, 100, 3, 1);
    assert(restauraMundoBase(legado, 64));
    assert(blocoNoMundo(7, 3, 11) == PEDRA);
    assert(blocoNoMundo(100, 3, 1) == VIDRO);

    /* O mapa deriva dos blocos reais e ignora objetos pequenos acima do solo. */
    colocaBloco(GRAMA, 2, 2, 3);
    colocaBloco(TOCHA, 2, 3, 3);
    assert(blocoTopoMapa(2, 3, &alturaA) == GRAMA && alturaA == 2);
    colocaBloco(AGUA, 3, 2, 3);
    colocaBloco(FOLHA_CEREJEIRA, 4, 5, 3);
    geraPixelsMapa(pixels);
    assert(pixels[(3 * MAPA_ESCALA * MAPA_RESOLUCAO + 2 * MAPA_ESCALA) * 3 + 1] > pixels[(3 * MAPA_ESCALA * MAPA_RESOLUCAO + 2 * MAPA_ESCALA) * 3]);
    assert(pixels[(3 * MAPA_ESCALA * MAPA_RESOLUCAO + 3 * MAPA_ESCALA) * 3 + 2] > pixels[(3 * MAPA_ESCALA * MAPA_RESOLUCAO + 3 * MAPA_ESCALA) * 3]);
    assert(pixels[(3 * MAPA_ESCALA * MAPA_RESOLUCAO + 4 * MAPA_ESCALA) * 3] > pixels[(3 * MAPA_ESCALA * MAPA_RESOLUCAO + 4 * MAPA_ESCALA) * 3 + 1]);
    colocaBloco(VIDRO, 2, 4, 3);
    assert(blocoTopoMapa(2, 3, &alturaA) == VIDRO && alturaA == 4);
    geraPixelsMapa(pixels);
    assert(pixels[(3 * MAPA_ESCALA * MAPA_RESOLUCAO + 2 * MAPA_ESCALA) * 3 + 2] > pixels[(3 * MAPA_ESCALA * MAPA_RESOLUCAO + 2 * MAPA_ESCALA) * 3]);
    assert(blocoTopoMapa(-1, 3, &alturaA) == VAZIO && alturaA == -1);
    /* As copas estilizadas mantem a arvore real e podem revelar o chao abaixo. */
    colocaBloco(GRAMA, 10, 0, 10);
    colocaBloco(TRONCO_CEREJEIRA, 10, 1, 10);
    colocaBloco(FOLHA_CEREJEIRA, 10, 2, 10);
    colocaBloco(GRAMA, 12, 0, 10);
    colocaBloco(FOLHA_CEREJEIRA, 12, 2, 10);
    geraPixelsMapa(pixels);
    {
        int verdes = 0, rosados = 0, sx, sz;
        for (sz = 0; sz < MAPA_ESCALA; sz++)
            for (sx = 0; sx < MAPA_ESCALA; sx++) {
                size_t a = ((size_t)(10 * MAPA_ESCALA + sz) * MAPA_RESOLUCAO +
                            10 * MAPA_ESCALA + sx) * 3u;
                size_t b = ((size_t)(10 * MAPA_ESCALA + sz) * MAPA_RESOLUCAO +
                            12 * MAPA_ESCALA + sx) * 3u;
                if (pixels[a] > pixels[a + 1]) rosados++;
                if (pixels[b + 1] > pixels[b]) verdes++;
            }
        assert(rosados > 0 && verdes > 0);
        assert(blocoNoMundo(10, 1, 10) == TRONCO_CEREJEIRA);
    }

    defineSementeMundo(12345u);
    {
        int antigo[16][16], novo[16][16], mudou = 0;
        defineVersaoGerador(0);
        for (x = 0; x < 16; x++)
            for (z = 0; z < 16; z++) antigo[x][z] = alturaProcedural(x, z);
        defineVersaoGerador(1);
        for (x = 0; x < 16; x++)
            for (z = 0; z < 16; z++) {
                novo[x][z] = alturaProcedural(x, z);
                assert(novo[x][z] >= 0 && novo[x][z] <= 8);
                if (novo[x][z] != antigo[x][z]) mudou = 1;
            }
        assert(mudou);
        defineVersaoGerador(0);
        for (x = 0; x < 16; x++)
            for (z = 0; z < 16; z++) assert(alturaProcedural(x, z) == antigo[x][z]);
        defineVersaoGerador(1);
        for (x = 0; x < 16; x++)
            for (z = 0; z < 16; z++) assert(alturaProcedural(x, z) == novo[x][z]);
    }
    alturaA = alturaProcedural(23, 41);
    biomaA = biomaProcedural(23, 41);
    cavernaA = cavernaProcedural(23, 4, 41);
    minerioA = minerioProcedural(23, 3, 41);

    defineSementeMundo(12345u);
    alturaB = alturaProcedural(23, 41);
    biomaB = biomaProcedural(23, 41);
    cavernaB = cavernaProcedural(23, 4, 41);
    minerioB = minerioProcedural(23, 3, 41);
    assert(alturaA == alturaB && biomaA == biomaB &&
           cavernaA == cavernaB && minerioA == minerioB);

    defineSementeMundo(98765u);
    for (x = 0; x < 8; x++)
        for (z = 0; z < 8; z++)
            if (alturaProcedural(x * 3, z * 3) != alturaA)
                diferentes++;
    assert(diferentes > 0);
    for (x = 64; x < LADO; x++)
        for (z = 0; z < LADO; z++) {
            if (alturaProcedural(x, z) == 0) lagos++;
            if (biomaProcedural(x, z) == 4) cerejeiras++;
        }
    assert(lagos > 0 && cerejeiras > 0);
    defineVersaoGerador(2);
    lagos = 0;
    for (x = 70; x < 126; x++) for (z = 70; z < 126; z++) {
        int atual = alturaProcedural(x, z);
        int dx = alturaProcedural(x + 1, z) - atual;
        int dz = alturaProcedural(x, z + 1) - atual;
        assert(dx >= -1 && dx <= 1 && dz >= -1 && dz <= 1);
        if (atual == 0) lagos++;
    }
    assert(lagos > 0);
    {
        unsigned char a[CHUNK_BLOCOS], b[CHUNK_BLOCOS], repetido[CHUNK_BLOCOS];
        int cx, cz, achouCopa = 0;
        assert(geraChunkProcedural(NULL, -2, 3, a));
        assert(geraChunkProcedural(NULL, 5, -4, b));
        assert(geraChunkProcedural(NULL, -2, 3, repetido));
        assert(memcmp(a, repetido, CHUNK_BLOCOS) == 0);
        assert(!geraChunkProcedural(NULL, INT_MAX, 0, b));
        for (cx = -5; cx <= 5 && !achouCopa; cx++)
            for (cz = -5; cz <= 5 && !achouCopa; cz++) {
                int y, localZ;
                assert(geraChunkProcedural(NULL, cx, cz, a));
                assert(geraChunkProcedural(NULL, cx + 1, cz, b));
                for (localZ = 2; localZ < CHUNK_LADO - 2 && !achouCopa; localZ++)
                    for (y = 3; y < ALTURA_MUNDO - 5; y++) {
                        size_t tronco = ((CHUNK_LADO - 1) * ALTURA_MUNDO + y) * CHUNK_LADO + localZ;
                        size_t folha = ((size_t)(y + 4) * CHUNK_LADO) + localZ;
                        if ((a[tronco] == TRONCO && b[folha] == FOLHA) ||
                            (a[tronco] == TRONCO_CEREJEIRA && b[folha] == FOLHA_CEREJEIRA)) {
                            achouCopa = 1; break;
                        }
                    }
            }
        assert(achouCopa);
        {
            ChunkCache *cache = criaChunkCache(1, NULL, gravaInalterado, geraChunkProcedural, NULL);
            unsigned char bloco, anterior;
            assert(cache);
            assert(leChunkCache(cache, -17, 3, 15, &anterior));
            assert(leChunkCache(cache, 48, 3, -17, &bloco));
            assert(leChunkCache(cache, -17, 3, 15, &bloco) && bloco == anterior);
            assert(destroiChunkCache(cache));
        }
    }
    {
        static unsigned char originais[9][CHUNK_BLOCOS];
        unsigned char borda[4][LADO], repetido[CHUNK_BLOCOS];
        int i, cx, cz, lado;
        memset(borda, 4, sizeof(borda));
        assert(defineBordaGerador(LADO, borda));
        defineVersaoGerador(3);
        assert(alturaProcedural(-1, 40) == 4 && alturaProcedural(128, 40) == 4);
        assert(alturaProcedural(40, -1) == 4 && alturaProcedural(40, 128) == 4);
        for (i = 0; i < 9; ++i) {
            cx = i % 3 - 1; cz = i / 3 - 1;
            assert(geraChunkProcedural(NULL, cx, cz, originais[i]));
        }
        for (i = 8; i >= 0; --i) {
            cx = i % 3 - 1; cz = i / 3 - 1;
            assert(geraChunkProcedural(NULL, cx, cz, repetido));
            assert(memcmp(originais[i], repetido, CHUNK_BLOCOS) == 0);
        }
        {
            unsigned char oeste[CHUNK_BLOCOS], leste[CHUNK_BLOCOS];
            int achou = 0, y, localZ;
            for (cx = -10; cx < -1 && !achou; ++cx)
                for (cz = -10; cz < -1 && !achou; ++cz) {
                    assert(geraChunkProcedural(NULL, cx + 1, cz, leste));
                    assert(geraChunkProcedural(NULL, cx, cz, oeste));
                    for (localZ = 2; localZ < CHUNK_LADO - 2 && !achou; ++localZ)
                        for (y = 3; y < ALTURA_MUNDO - 5; ++y) {
                            size_t tronco = ((CHUNK_LADO - 1) * ALTURA_MUNDO + y) * CHUNK_LADO + localZ;
                            size_t folha = ((size_t)(y + 4) * CHUNK_LADO) + localZ;
                            if ((oeste[tronco] == TRONCO && leste[folha] == FOLHA) ||
                                (oeste[tronco] == TRONCO_CEREJEIRA && leste[folha] == FOLHA_CEREJEIRA)) { achou = 1; break; }
                        }
                }
            assert(achou);
        }
        lado = alturaProcedural(-50, -50);
        defineVersaoGerador(2);
        assert(lado == alturaProcedural(-50, -50));
    }
    assert(LADO == 128 && NUM_CHUNKS_X == 8 && NUM_CHUNKS_Z == 8);
    assert(biomaProcedural(26, 7) == 4);
    assert(biomaProcedural(30, 42) == 0 && alturaProcedural(30, 42) == 3);
    /* Uma secao de agua a cada coluna demonstra continuidade do rio. */
    for (x = 16; x < LADO; x++) {
        int agua = 0;
        for (z = 22; z <= 35; z++) if (alturaProcedural(x, z) == 0) agua++;
        assert(agua >= 5);
    }

    inicializaChunks();
    assert(obtemChunk(0, 0) != 0);
    assert(obtemChunk(NUM_CHUNKS_X - 1, NUM_CHUNKS_Z - 1) != 0);
    assert(chunkEstaSujo(0, 0));
    limpaMarcaChunk(0, 0);
    assert(!chunkEstaSujo(0, 0));
    marcaChunkSujo(CHUNK_LADO + 1, CHUNK_LADO + 1);
    assert(chunkEstaSujo(1, 1));
    assert(chunkVisivel(0, 0, 4.0f, 4.0f, 24.0f));
    limpaMarcaChunk(0, 0);
    invalidaCacheFaces(0, 0, 0);
    assert(chunkEstaSujo(0, 0));
    limpaMarcaChunk(0, 0);
    marcaChunkSujo(-1, 0);
    marcaChunkSujo(0, -1);
    assert(!chunkEstaSujo(0, 0));
    assert(obtemFacesCache(-1, 0, 0) == 0);
    assert(dentroDoMundo(63, ALTURA_MUNDO - 1, 63));
    assert(dentroDoMundo(127, ALTURA_MUNDO - 1, 127));
    assert(!dentroDoMundo(128, 0, 0));

    puts("worldgen_chunks_test: OK");
    return 0;
}
