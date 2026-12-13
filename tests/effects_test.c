#include "../src/effects.c"
#include <assert.h>
#include <stdio.h>

float jogadorX, jogadorY, jogadorZ;
int biomaProcedural(int x, int z) { (void)x; (void)z; return 0; }

int main(void)
{
    int i, ativos = 0;
    iniciaEfeitos();
    emiteParticulasBloco(1, 2, 3, NEVE);
    for (i = 0; i < MAX_PARTICULAS; i++) if (particulas[i].ativo) {
        ativos++;
        assert(particulas[i].x == 1 && particulas[i].y == 2 && particulas[i].z == 3);
        assert(particulas[i].b > particulas[i].r);
    }
    assert(ativos == 8);
    atualizaEfeitos(1.0f);
    for (i = 0; i < MAX_PARTICULAS; i++) assert(!particulas[i].ativo);
    for (i = 0; i < 20; i++) emiteParticulasBloco(0, 0, 0, PEDRA);
    ativos = 0;
    for (i = 0; i < MAX_PARTICULAS; i++) ativos += particulas[i].ativo;
    assert(ativos == MAX_PARTICULAS);
    defineChuva(1); atualizaEfeitos(0.01f);
    assert(chuvaEstaAtiva() && chuva[0].ativo);
    defineChuva(0); assert(!chuva[0].ativo);
    puts("effects_test: OK");
    return 0;
}
