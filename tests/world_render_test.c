#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

static int leTeste(void *ctx, int x, int y, int z, unsigned char *bloco)
{
    (void)ctx;
    *bloco = x == -1 && y == 2 && z == 5 ? AGUA :
             x == -2 && y == 2 && z == 5 ? TOCHA : VAZIO;
    return 1;
}
static int escreveTeste(void *ctx, int x, int y, int z, unsigned char bloco)
{
    (void)ctx; (void)x; (void)y; (void)z; (void)bloco;
    return 1;
}
int main(void)
{
    int n, i, agua = 0, vidro = 0;
    static unsigned char pixels[MAPA_RESOLUCAO * MAPA_RESOLUCAO * 3];
    inicializaChunks();
    colocaBloco(VIDRO, 0, 2, 5);
    defineMundoExterno(leTeste, escreveTeste, NULL);
    assert(chunkExternoVisivel(-1, 0, -0.5f, 5.5f));
    assert(!chunkExternoVisivel(0, 0, -0.5f, 5.5f));
    n = listaTransparentes(-0.5f, 2.5f, 5.5f, transparentes);
    for (i = 0; i < n; i++) {
        if (transparentes[i].x == -1 && transparentes[i].y == 2 && transparentes[i].z == 5) agua++;
        if (transparentes[i].x == 0 && transparentes[i].y == 2 && transparentes[i].z == 5) vidro++;
        if (i) assert(transparentes[i - 1].distancia >= transparentes[i].distancia);
    }
    assert(agua == 1 && vidro == 1);
    jogadorX = -1.0f; jogadorY = 2.0f; jogadorZ = 5.0f;
    reconstroiLuzes();
    for (i = 0; i < numeroLuzes; i++)
        if (luzes[i].x == -1.5f && luzes[i].y == 2.5f && luzes[i].z == 5.5f) break;
    assert(i < numeroLuzes);
    geraPixelsMapaRegiao(pixels, -64, -59);
    {
        size_t p = ((size_t)(64 * MAPA_ESCALA) * MAPA_RESOLUCAO + 63 * MAPA_ESCALA) * 3u;
        assert(pixels[p + 2] > pixels[p]);
    }
    defineMundoExterno(NULL, NULL, NULL);
    puts("world_render_test: OK");
    return 0;
}
