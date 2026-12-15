#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

/* Execute em diretorio vazio: a sessao pode conter dados recuperaveis. */
int main(void)
{
    unsigned char *pixels;
    int i, achou = 0;
    inicializaChunks(); defineSementeMundo(12345u); defineVersaoGerador(2);
    construirMundo(); assert(iniciaSessaoChunks(8));
    colocaBloco(VAZIO, -17, 8, -17); colocaBloco(VAZIO, -17, 9, -17);
    colocaBloco(VIDRO_AZUL, -17, 9, -17);
    {
        int n = listaTransparentes(-16.5f, 9.5f, -16.5f, transparentes), presente = 0;
        for (i = 0; i < n; i++)
            if (transparentes[i].x == -17 && transparentes[i].y == 9 && transparentes[i].z == -17) presente++;
        assert(presente == 1);
        /* Descarregar e recarregar o chunk preserva o bloco e sua lista. */
        assert(liberaChunksDistantes(0, 0, 0));
        limpaCacheTransparentes();
        n = listaTransparentes(-16.5f, 9.5f, -16.5f, transparentes); presente = 0;
        for (i = 0; i < n; i++)
            if (transparentes[i].x == -17 && transparentes[i].y == 9 && transparentes[i].z == -17) presente++;
        assert(presente == 1 && !mundoExternoTeveErro());
        colocaBloco(VAZIO, -17, 9, -17);
        n = listaTransparentes(-16.5f, 9.5f, -16.5f, transparentes);
        for (i = 0; i < n; i++)
            assert(!(transparentes[i].x == -17 && transparentes[i].y == 9 && transparentes[i].z == -17));
    }
    colocaBloco(PEDRA, -16, 8, -17); colocaBloco(TOCHA, -16, 10, -17);
    jogadorX = -16.5f; jogadorY = 8.0f; jogadorZ = -16.5f;
    assert(posicaoLivre(jogadorX, jogadorY, jogadorZ));
    assert(!posicaoLivre(-15.5f, 8.0f, -16.5f));
    reconstroiLuzes();
    for (i = 0; i < numeroLuzes; ++i)
        if (luzes[i].x == -15.5f && luzes[i].y == 10.5f && luzes[i].z == -16.5f) achou = 1;
    assert(achou);
    pixels = malloc((size_t)MAPA_RESOLUCAO * MAPA_RESOLUCAO * 3u); assert(pixels);
    geraPixelsMapaRegiao(pixels, -80, -80); free(pixels);
    for (i = -1000; i <= 1000; ++i) {
        int x = i * CHUNK_LADO, z = -i * CHUNK_LADO;
        jogadorX = x + 0.5f; jogadorZ = z + 0.5f;
        atualizaChunks(jogadorX, jogadorZ, DISTANCIA_CARGA_CHUNK);
        (void)blocoNoMundo(x, 3, z);
        assert(!mundoExternoTeveErro());
        assert(liberaChunksDistantes(coordenadaChunk(x), coordenadaChunk(z), 2));
    }
    assert(blocoNoMundo(-16, 8, -17) == PEDRA && blocoNoMundo(-16, 10, -17) == TOCHA);
    assert(!posicaoLivre(-15.5f, 8.0f, -16.5f));
    jogadorX = -16.5f; jogadorZ = -16.5f;
    reconstroiLuzes(); achou = 0;
    for (i = 0; i < numeroLuzes; ++i)
        if (luzes[i].x == -15.5f && luzes[i].y == 10.5f && luzes[i].z == -16.5f) achou = 1;
    assert(achou && !mundoExternoTemAlerta());
    puts("world_travel_integration_test: OK");
    return 0;
}
