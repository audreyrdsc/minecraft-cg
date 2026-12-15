#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

static int falhaLeitura;
static int leTeste(void *ctx, int x, int y, int z, unsigned char *bloco)
{
    (void)ctx;
    if (falhaLeitura) return 0;
    *bloco = ((x == -1 && y == 2 && z == 5) || (x == 9999984 && y == 2 && z == 0)) ? AGUA :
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
    {
        const double planos[6][4] = {
            {1,0,0,2}, {-1,0,0,2}, {0,1,0,2},
            {0,-1,0,20}, {0,0,1,2}, {0,0,-1,2}
        };
        memcpy(planosFrustum, planos, sizeof(planos));
        frustumValido = 1;
        assert(chunkNoFrustum(0, 0));
        assert(chunkNoFrustum(-1, 0)); /* A margem cruza o plano. */
        assert(!chunkNoFrustum(1, 0));
        assert(!chunkNoFrustum(-2, 0));
        frustumValido = 0;
    }
    inicializaChunks();
    /* A face em uma borda deve responder a alteracoes no chunk vizinho. */
    colocaBloco(VIDRO, 15, 2, 7);
    colocaBloco(VAZIO, 16, 2, 7);
    assert(facesVisiveis(15, 2, 7) & FACE_DIREITA);
    colocaBloco(PEDRA, 16, 2, 7);
    assert(!(facesVisiveis(15, 2, 7) & FACE_DIREITA));
    colocaBloco(VAZIO, 16, 2, 7);
    assert(facesVisiveis(15, 2, 7) & FACE_DIREITA);
    colocaBloco(VAZIO, 15, 2, 7);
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
    {
        /* Uma borda historica invalida somente o chunk externo adjacente. */
        unsigned int anterior = revisaoMundo;
        listasExternas[0].ativo = listasExternas[1].ativo = 1;
        listasExternas[0].x = -1; listasExternas[0].z = 0;
        listasExternas[1].x = -2; listasExternas[1].z = 0;
        listasExternas[0].revisao = listasExternas[1].revisao = anterior;
        colocaBloco(PEDRA, 0, 2, 7);
        assert(!listasExternas[0].ativo);
        assert(listasExternas[1].ativo && listasExternas[1].revisao == revisaoMundo);
        /* Revisoes globais nao observadas nunca promovem listas antigas. */
        limpaMundoBase();
        colocaBloco(PEDRA, 1, 2, 7);
        assert(listasExternas[1].revisao != revisaoMundo);
        memset(listasExternas, 0, sizeof(listasExternas));
        colocaBloco(VIDRO, 0, 2, 5);
        /* Na fronteira negativa, invalida os dois chunks, mas nao o terceiro. */
        for (i = 0; i < 3; i++) {
            listasExternas[i].ativo = 1;
            listasExternas[i].x = -1 - i; listasExternas[i].z = 0;
            listasExternas[i].revisao = revisaoMundo;
        }
        colocaBloco(PEDRA, -16, 2, 5);
        assert(!listasExternas[0].ativo && !listasExternas[1].ativo);
        assert(listasExternas[2].ativo && listasExternas[2].revisao == revisaoMundo);
        memset(listasExternas, 0, sizeof(listasExternas));
    }
    /* Uma leitura externa falha nao deve deixar uma lista incompleta em cache. */
    limpaCacheTransparentes();
    falhaLeitura = 1; limpaErroMundoExterno();
    (void)listaTransparentes(-0.5f, 2.5f, 5.5f, transparentes);
    assert(mundoExternoTeveErro());
    falhaLeitura = 0; limpaErroMundoExterno();
    n = listaTransparentes(-0.5f, 2.5f, 5.5f, transparentes);
    agua = 0;
    for (i = 0; i < n; i++)
        if (transparentes[i].x == -1 && transparentes[i].y == 2 && transparentes[i].z == 5) agua++;
    assert(agua == 1 && !mundoExternoTeveErro());
    n = listaTransparentes(9999984.5f, 2.5f, 0.5f, transparentes);
    agua = 0;
    for (i = 0; i < n; i++) {
        assert(dentroDoMundo(transparentes[i].x, transparentes[i].y, transparentes[i].z));
        if (transparentes[i].x == 9999984 && transparentes[i].y == 2 && transparentes[i].z == 0) agua++;
    }
    assert(agua == 1 && !mundoExternoTeveErro());
    /* Alteracoes posteriores devem invalidar somente o chunk correspondente. */
    colocaBloco(VIDRO_AZUL, 1, 2, 5);
    colocaBloco(VAZIO, 0, 2, 5);
    n = listaTransparentes(-0.5f, 2.5f, 5.5f, transparentes);
    agua = vidro = 0;
    for (i = 0; i < n; i++) {
        if (transparentes[i].x == -1 && transparentes[i].y == 2 && transparentes[i].z == 5) agua++;
        if (transparentes[i].x == 1 && transparentes[i].y == 2 && transparentes[i].z == 5) vidro++;
        assert(!(transparentes[i].x == 0 && transparentes[i].y == 2 && transparentes[i].z == 5));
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
    limpaMundoBase();
    n = listaTransparentes(-0.5f, 2.5f, 5.5f, transparentes);
    for (i = 0; i < n; i++)
        assert(!(transparentes[i].x == 1 && transparentes[i].y == 2 && transparentes[i].z == 5));
    defineMundoExterno(NULL, NULL, NULL);
    puts("world_render_test: OK");
    return 0;
}
