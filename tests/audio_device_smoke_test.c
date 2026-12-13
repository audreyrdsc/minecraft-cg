/* Teste opcional de abertura de dispositivo real; deve ser executado na
   raiz do projeto, onde estao os arquivos de audio. */
#include "../src/audio.c"
#include <stdio.h>

int main(void)
{
    inicializaAudio();
    if (!motorDisponivel) {
        fprintf(stderr, "Nao foi possivel abrir o dispositivo de audio.\n");
        return 77;
    }
    if (!latidoDisponivel || !musicaNoiteDisponivel || !musicaDiaDisponivel || !aguaAmbienteDisponivel) {
        fprintf(stderr, "Arquivos de audio necessarios indisponiveis.\n");
        encerraAudio(); return 1;
    }
    audioAtaque(); audioAtaque(); audioDano();
    audioAlertaCachorro();
    audioAtualizaAgua(0); audioAtualizaAgua(1);
    audioAtualizaNoite(0.875f, 240.0f);
    audioAtualizaAguaAmbiente(1, 0, 0, 0, 0, 0, -1, 1, 2, 0, 0);
    audioColocaBloco(PEDRA); audioPular(); audioColeta();
    if (!efeitoTocando("sndDamage") || !efeitoTocando("sndHurt") ||
        !latidoTocando || !efeitoTocando("sndWater") || !musicaNoiteTocando ||
        !musicaDiaTocando || !aguaAmbienteTocando || grupos[13].ultima < 0 || grupos[18].ultima < 0 || grupos[19].ultima < 0) {
        fprintf(stderr, "Nao foi possivel iniciar todos os sons.\n");
        encerraAudio(); return 1;
    }
    /* Deixa o dispositivo consumir amostras; nao comprova audibilidade. */
    ma_sleep(500);
    audioAtualizaNoite(0.25f, 240.0f);
    if (musicaNoiteTocando) { encerraAudio(); return 1; }
    encerraAudio();
    puts("audio_device_smoke_test: dispositivo abriu e fontes iniciaram");
    return 0;
}
