#define MCG_AUDIO_TESTE_SEM_DISPOSITIVO
#include "../src/audio.c"
#include <assert.h>
#include <math.h>

int main(void)
{
    float inicial, intermediario;
    inicializaAudio();
    assert(motorDisponivel && musicaNoiteDisponivel);
    audioAtualizaNoite(0.875f, 240.0f);
    assert(musicaNoiteTocando && musicaDiaDisponivel && musicaDiaTocando);
    inicial = ma_sound_get_volume(&musica);
    audioDano();
    audioAtualizaNoite(0.125f, 240.0f);
    intermediario = ma_sound_get_volume(&musica);
    assert(inicial > intermediario && intermediario > 0.0f);
    assert(fabsf(ma_sound_get_volume(&musicaDia) - 0.10f) < 0.0001f);
    assert(efeitoTocando("sndHurt"));
    audioAtualizaNoite(0.25f, 240.0f);
    assert(!musicaNoiteTocando && fabsf(ma_sound_get_volume(&musica)) < 0.0001f);
    audioAtualizaNoite(0.75f, 240.0f);
    assert(musicaNoiteTocando && ma_sound_get_volume(&musica) == 0.0f);
    assert(fabsf(ma_sound_get_volume(&musicaDia) - 0.20f) < 0.0001f);
    audioAtualizaNoite(0.8125f, 240.0f);
    assert(fabsf(ma_sound_get_volume(&musica) - 0.175f) < 0.0001f);
    assert(fabsf(ma_sound_get_volume(&musicaDia) - 0.10f) < 0.0001f);
    encerraAudio();
    puts("audio_fade_test: OK");
    return 0;
}
