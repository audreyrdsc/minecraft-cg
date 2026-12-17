/* Exercita projeteis e condicao de vitoria sem contexto grafico. */
#include "../src/entities.c"
#include "../include/world.h"
#include <assert.h>
#include <string.h>
int main(void) {
    Zumbi arqueiro = {0}; int i;
    memset(mundo, 0, sizeof(mundo)); limpaFlechas();
    jogadorX=10.5f; jogadorY=1.0f; jogadorZ=10.5f; vidaJogador=20.0f;
    arqueiro.x=6.5f; arqueiro.y=1.0f; arqueiro.z=10.5f;
    disparaFlecha(&arqueiro);
    for(i=0;i<20;i++) atualizaFlechas(0.05f);
    assert(vidaJogador == 17.0f);
    limpaFlechas(); vidaJogador=20.0f;
    mundo[8][2][10]=PEDRA; disparaFlecha(&arqueiro);
    for(i=0;i<20;i++) atualizaFlechas(0.05f);
    assert(vidaJogador == 20.0f);
    memset(zumbis, 0, sizeof(zumbis)); memset(progressoCombate, 0, sizeof(progressoCombate));
    zumbis[0].ativo=1; zumbis[0].tipo=2; zumbis[0].vida=2.0f;
    zumbis[0].x=jogadorX+1.0f; zumbis[0].y=jogadorY; zumbis[0].z=jogadorZ;
    itemSelecionado=0; tempoAtaqueJogador=0.0f;
    assert(atacaInimigo()); assert(progressoCombate[2] == 1 && !zumbis[0].ativo);
    tempoAtaqueJogador=0.0f; assert(!atacaInimigo()); assert(progressoCombate[2] == 1);
    progressoCombate[0]=3; progressoCombate[1]=3; progressoCombate[2]=2;
    assert(!objetivoConcluido()); progressoCombate[2]=3; assert(objetivoConcluido());
    /* Continuar explorando não limita nem reinicia os totais. */
    vitoriaConfirmada = 1;
    zumbis[0].ativo=1; zumbis[0].tipo=2; zumbis[0].vida=2.0f; zumbis[0].tempoDano=0.0f;
    zumbis[0].x=jogadorX+1.0f; zumbis[0].y=jogadorY; zumbis[0].z=jogadorZ;
    tempoAtaqueJogador=0.0f;
    assert(atacaInimigo()); assert(progressoCombate[2] == 4 && objetivoConcluido());
    puts("combat_progress_test: OK"); return 0;
}
