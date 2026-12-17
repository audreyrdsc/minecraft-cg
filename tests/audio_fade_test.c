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
    {
        float volumeDia = ma_sound_get_volume(&musicaDia);
        float volumeNoite = ma_sound_get_volume(&musica);
        unsigned int proxima;
        float amostras[4096];
        int audivel = 0, i;
        assert(buscaEfeito("sndVictory")->quantidade > 0);
        audioIniciaVitoria();
        assert(vitoriaAtiva && efeitoTocando("sndVictory"));
        /* O motor sem dispositivo ainda executa o mixer: exigir amostras reais. */
        paraEfeito("sndHurt");
        for (i = 0; i < 8 && !audivel; i++) {
            int j;
            assert(ma_engine_read_pcm_frames(&motor, amostras, 2048, NULL) == MA_SUCCESS);
            for (j = 0; j < 4096; j++) if (fabsf(amostras[j]) > 0.00001f) { audivel = 1; break; }
        }
        assert(audivel);
        assert(ma_sound_get_volume(&musicaDia) == 0.0f && ma_sound_get_volume(&musica) == 0.0f);
        proxima = buscaEfeito("sndVictory")->proxima;
        audioIniciaVitoria();
        assert(buscaEfeito("sndVictory")->proxima == proxima);
        audioTerminaVitoria();
        assert(!vitoriaAtiva && !efeitoTocando("sndVictory"));
        assert(fabsf(ma_sound_get_volume(&musicaDia) - volumeDia) < 0.0001f);
        assert(fabsf(ma_sound_get_volume(&musica) - volumeNoite) < 0.0001f);
    }
    encerraAudio();
    audioIniciaVitoria();
    audioTerminaVitoria();
    puts("audio_fade_test: OK");
    return 0;
}
