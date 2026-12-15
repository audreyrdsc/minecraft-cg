/* Fluxo real de colocacao e procura de agua, com mixer sem dispositivo. */
#define MCG_AUDIO_TESTE_SEM_DISPOSITIVO
#define main minecraft_main
#include "../mine.c"
#undef main
#include "../src/audio.c"
#include <assert.h>

int main(void)
{
    unsigned int luzesAntes;
    inicializaAudio();
    assert(motorDisponivel && aguaAmbienteDisponivel);
    inicializaChunks();
    memset(mundo, 0, sizeof(mundo));
    mundo[8][2][10] = GRAMA;
    jogadorX = 8.5f; jogadorY = 3.0f; jogadorZ = 10.5f;
    pitch = -80.0f;
    iniciaInventario(); itemSelecionado = 0;
    luzesAntes = revisaoLuzes;
    interageComBloco(GLUT_RIGHT_BUTTON);
    assert(mundo[8][3][10] == GRAMA && grupos[12].ultima >= 0);
    assert(revisaoLuzes == luzesAntes);
    modoCamera = PRIMEIRA_PESSOA; pitch = 0; yaw = 0;
    mundo[8][5][8] = VIDRO;
    interageComBloco(GLUT_LEFT_BUTTON);
    assert(mundo[8][5][8] == VAZIO && grupos[11].ultima >= 0);
    assert(revisaoLuzes == luzesAntes);
    mundo[8][5][8] = TOCHA;
    interageComBloco(GLUT_LEFT_BUTTON);
    assert(mundo[8][5][8] == VAZIO && revisaoLuzes == luzesAntes + 1);
    colocaBloco(AGUA, 10, 3, 10);
    atualizaSomAguaAmbiente(1.0f);
    assert(aguaAmbienteTocando);
    assert(ma_sound_get_position(&aguaAmbiente).x == 10.5f);
    colocaBloco(VAZIO, 10, 3, 10);
    atualizaSomAguaAmbiente(1.0f);
    assert(!aguaAmbienteTocando);
    encerraAudio();
    puts("audio_world_test: OK");
    return 0;
}
