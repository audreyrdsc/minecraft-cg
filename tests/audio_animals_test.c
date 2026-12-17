/* Motor sem dispositivo para testar a logica e as vozes em qualquer plataforma. */
#define MCG_AUDIO_TESTE_SEM_DISPOSITIVO
#include "../src/audio.c"
#include <assert.h>

int main(void)
{
    EfeitoAudio *dano;
    float amostras[2048 * 2];
    int i, audivel = 0;
    inicializaAudio();
    assert(motorDisponivel && latidoDisponivel);
    /* Os arquivos de cada material e acao devem estar disponiveis, e
       sucessivos disparos nao repetem a mesma variante. */
    for (i = 0; i < (int)NUM_GRUPOS; i++) {
        int j, anterior;
        for (j = 0; j < 3; j++) assert(grupos[i].variantes[j].quantidade == VOZES_POR_EFEITO);
        assert(tocaGrupo(i)); anterior = grupos[i].ultima;
        assert(tocaGrupo(i) && grupos[i].ultima != anterior);
    }
    assert(materialAudio(GRAMA) == 0 && materialAudio(PEDRA) == 1);
    assert(materialAudio(TRONCO_CEREJEIRA) == 2 && materialAudio(AREIA) == 3);
    assert(materialAudio(NEVE) == 4 && materialAudio(VIDRO_AZUL) == 5);
    audioColocaBloco(PEDRA); assert(grupos[13].ultima >= 0);
    audioQuebraBloco(AREIA); assert(grupos[9].ultima >= 0);
    audioPular(); assert(grupos[18].ultima >= 0);
    audioColeta(); assert(grupos[19].ultima >= 0);
    audioAterrissa(NEVE); assert(grupos[4].ultima >= 0);
    assert(aguaAmbienteDisponivel);
    audioAtualizaAguaAmbiente(1, 1, 2, 3, 0, 0, -1, 1, 5, 6, 7);
    assert(aguaAmbienteTocando && ma_sound_get_position(&aguaAmbiente).x == 5.0f);
    audioAtualizaAguaAmbiente(0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0);
    assert(!aguaAmbienteTocando);
    dano = buscaEfeito("sndDamage");
    assert(dano && dano->quantidade == VOZES_POR_EFEITO);
    audioAtaque(); audioAtaque();
    assert(ma_sound_is_playing(&dano->vozes[0]));
    assert(ma_sound_is_playing(&dano->vozes[1]));
    audioAtaque(); audioAtaque();
    assert(dano->proxima == 0);
    audioAtaque(); /* cinco disparos: a primeira das quatro vozes e reutilizada */
    assert(dano->proxima == 1);
    for (i = 0; i < VOZES_POR_EFEITO; ++i)
        assert(ma_sound_is_playing(&dano->vozes[i]));
    {
        EfeitoAudio *acerto = buscaEfeito("sndZombieHit");
        assert(acerto && acerto->quantidade == VOZES_POR_EFEITO);
        audioZumbiAtingido(0); audioZumbiAtingido(1); audioZumbiAtingido(0);
        audioParaZumbiAtingido(0);
        assert(!ma_sound_is_playing(&acerto->vozes[0]));
        assert(ma_sound_is_playing(&acerto->vozes[1]));
        assert(!ma_sound_is_playing(&acerto->vozes[2]));
        audioZumbiAtingido(1); audioZumbiAtingido(1); audioZumbiAtingido(1);
        audioZumbiAtingido(0); /* reutiliza uma voz que pertencia ao inimigo 1 */
        audioParaZumbiAtingido(1);
        assert(ma_sound_is_playing(&acerto->vozes[3]));
        audioParaZumbiAtingido(0);
        assert(!efeitoTocando("sndZombieHit"));
    }
    audioDano();
    assert(efeitoTocando("sndHurt") && efeitoTocando("sndDamage"));
    assert(ma_engine_read_pcm_frames(&motor, amostras, 2048, NULL) == MA_SUCCESS);
    for (i = 0; i < 2048 * 2; i++)
        if (amostras[i] > 0.00001f || amostras[i] < -0.00001f) { audivel = 1; break; }
    assert(audivel);
    audioAlertaCachorro(); audioAlertaCachorro();
    assert(latidoTocando && latidosPendentes == 1);
    paraEfeito("sndDog"); audioAtualizaLatidos();
    assert(latidoTocando && latidosPendentes == 0);
    audioAtualizaAgua(0); audioAtualizaAgua(1);
    assert(estavaNaAgua && efeitoTocando("sndWater"));
    audioAtualizaPassos(0, 1, GRAMA);
    assert(tempoProximoPasso == 0.50f && ma_sound_is_playing(&grupos[0].variantes[grupos[0].ultima].vozes[0]));
    audioAtualizaPassos(0, 0, VAZIO); audioAtualizaPassos(0, 1, VIDRO);
    assert(tempoProximoPasso == 0.50f && ma_sound_is_playing(&grupos[5].variantes[grupos[5].ultima].vozes[0]));
    audioAtualizaGalope(1); assert(indiceGalope == 0);
    paraEfeito("sndGallop1"); audioAtualizaGalope(1); assert(indiceGalope == 1);
    audioAtualizaGalope(0); assert(indiceGalope == -1);
    audioAtualizaFogoZumbi(1); assert(fogoZumbiTocando);
    audioAtualizaFogoZumbi(0); assert(!fogoZumbiTocando && !efeitoTocando("sndZombieFire"));
    encerraAudio();
    puts("audio_animals_test: OK");
    return 0;
}
