/* Exercita a tecla M, terrenos modificados e falta de espaco para desmontar. */
#include "../src/entities.c"
#include "../include/world.h"
#include <assert.h>
#include <string.h>
extern int estadoJogo;
extern void teclado(unsigned char tecla, int x, int y);
extern void tecladoSolto(unsigned char tecla, int x, int y);

static void pressionaM(void)
{
    teclado('m', 0, 0);
    tecladoSolto('m', 0, 0);
}

int main(void)
{
    Animal *cavalo = &animais[ANIMAL_CAVALO];
    int x, z, y;
    memset(mundo, 0, sizeof(mundo));
    memset(animais, 0, sizeof(animais));
    for (x = 6; x <= 14; x++) for (z = 6; z <= 14; z++) mundo[x][0][z] = VIDRO;
    cavalo->ativo = 1; cavalo->tipo = ANIMAL_CAVALO;
    cavalo->x = 10.5f; cavalo->y = 1.0f; cavalo->z = 10.5f;
    jogadorX = 11.5f; jogadorY = 1.0f; jogadorZ = 10.5f;
    estadoJogo = 1; /* ESTADO_JOGANDO */
    distanciaQueda = 8.0f;
    pressionaM(); assert(jogadorMontado() && distanciaQueda == 0.0f);
    pressionaM(); assert(!jogadorMontado() && distanciaQueda == 0.0f);
    assert(posicaoLivre(jogadorX, jogadorY, jogadorZ));
    assert(jogadorY == 1.0f && blocoNoMundo((int)floorf(jogadorX), 0, (int)floorf(jogadorZ)) == VIDRO);
    /* Sem posicao lateral livre, permanece no assento e desce por gravidade. */
    jogadorX = 11.5f; jogadorY = 1.0f; jogadorZ = 10.5f;
    pressionaM(); assert(jogadorMontado());
    for (x = 8; x <= 12; x++) for (z = 8; z <= 12; z++)
        if (x != 10 || z != 10) for (y = 1; y <= 4; y++) mundo[x][y][z] = PEDRA;
    pressionaM(); assert(!jogadorMontado());
    assert(fabsf(jogadorX - cavalo->x) < 0.001f && fabsf(jogadorZ - cavalo->z) < 0.001f);
    assert(posicaoLivre(jogadorX, jogadorY, jogadorZ));
    assert(velocidadeVertical == 0.0f);
    puts("horse_dismount_test: OK"); return 0;
}
