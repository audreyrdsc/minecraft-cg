/* Fluxo real de colocacao e procura de agua, com mixer sem dispositivo. */
#define MCG_AUDIO_TESTE_SEM_DISPOSITIVO
#define main minecraft_main
#include "../mine.c"
#undef main
#include "../src/audio.c"
#include <assert.h>

int main(void)
{
    inicializaAudio();
    assert(motorDisponivel && aguaAmbienteDisponivel);
    inicializaChunks();
    memset(mundo, 0, sizeof(mundo));
    mundo[8][2][10] = GRAMA;
    jogadorX = 8.5f; jogadorY = 3.0f; jogadorZ = 10.5f;
    pitch = -80.0f;
    iniciaInventario(); itemSelecionado = 0;
    interageComBloco(GLUT_RIGHT_BUTTON);
    assert(mundo[8][3][10] == GRAMA && grupos[12].ultima >= 0);
    modoCamera = PRIMEIRA_PESSOA; pitch = 0; yaw = 0;
    mundo[8][5][8] = VIDRO;
    interageComBloco(GLUT_LEFT_BUTTON);
    assert(mundo[8][5][8] == VAZIO && grupos[11].ultima >= 0);
    mundo[10][3][10] = AGUA;
    atualizaSomAguaAmbiente(1.0f);
    assert(aguaAmbienteTocando);
    assert(ma_sound_get_position(&aguaAmbiente).x == 10.5f);
    mundo[10][3][10] = VAZIO;
    atualizaSomAguaAmbiente(1.0f);
    assert(!aguaAmbienteTocando);
    encerraAudio();
    puts("audio_world_test: OK");
    return 0;
}
