#define MINIAUDIO_IMPLEMENTATION
#include "../miniaudio.h"
#include "../include/audio.h"
#include "../include/blocks.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
#endif

/* Uma instancia por voz permite repetir um efeito sem interromper o anterior. */
#define VOZES_POR_EFEITO 4
#define MUSICA_VOLUME_MAXIMO 0.35f
#define MUSICA_FADE_SEGUNDOS 60.0f
#define MUSICA_DIA_VOLUME 0.20f
typedef struct {
    const char *alias;
    const char *arquivo;
    ma_sound vozes[VOZES_POR_EFEITO];
    int quantidade;
    unsigned int proxima;
} EfeitoAudio;

static EfeitoAudio efeitos[] = {
    {"sndHurt", "assets/audio/classic_hurt.wav"},
    {"sndEat", "assets/audio/comer.wav"},
    {"sndBlockCollect", "assets/audio/bloco.wav"},
    {"sndDamage", "assets/audio/damage.wav"},
    {"sndWalk", "assets/audio/walking.wav"},
    {"sndWalkOther", "assets/audio/walking-other.wav"},
    {"sndGlass", "assets/audio/glass-break.wav"},
    {"sndWater", "assets/audio/water-splash.wav"},
    {"sndZombie", "assets/audio/zombie.wav"},
    {"sndVictory", "assets/audio/victory.wav"},
    {"sndZombieHit", "assets/audio/zombie-hit.wav"},
    {"sndZombieDeath", "assets/audio/zombie-death.wav"},
    {"sndHorse", "assets/audio/horse-armor.wav"},
    {"sndHorseAngry", "assets/audio/horse-angry.wav"},
    {"sndPig", "assets/audio/pig-proximo.wav"},
    {"sndDog", "assets/audio/dog-bark-double.wav"},
    {"sndGallop1", "assets/audio/horse-gallop1.wav"},
    {"sndGallop2", "assets/audio/horse-gallop2.wav"},
    {"sndGallop3", "assets/audio/horse-gallop3.wav"},
    {"sndGallop4", "assets/audio/horse-gallop4.wav"},
    {"sndZombieFire", "assets/audio/zombie-fire.wav"},
    {"sndArrow", "assets/audio/flecha-disparo.wav"},
    {"sndArrowImpact", "assets/audio/flecha-impacto.wav"}
};
/* Cada variante possui seu proprio conjunto de vozes para permitir sobreposicao. */
#define GRUPO(p) {{{NULL, "assets/audio/main/" p ".wav"}, {NULL, "assets/audio/main/" p "_2.wav"}, {NULL, "assets/audio/main/" p "_3.wav"}}, -1}
typedef struct { EfeitoAudio variantes[3]; int ultima; } GrupoVariantes;
static GrupoVariantes grupos[] = {
    GRUPO("passo_grama"), GRUPO("passo_pedra"), GRUPO("passo_madeira"), GRUPO("passo_areia"), GRUPO("passo_neve"), GRUPO("passo_vidro"),
    GRUPO("quebrar"), GRUPO("quebrar_pedra"), GRUPO("quebrar_madeira"), GRUPO("quebrar_areia"), GRUPO("quebrar_neve"), GRUPO("quebrar_vidro"),
    GRUPO("colocar"), GRUPO("colocar_pedra"), GRUPO("colocar_madeira"), GRUPO("colocar_areia"), GRUPO("colocar_neve"), GRUPO("colocar_vidro"),
    GRUPO("pular"), GRUPO("coletar")
};
#define NUM_GRUPOS (sizeof(grupos) / sizeof(grupos[0]))
static unsigned int sorteioAudio = 0x12345678u;
#define NUM_EFEITOS (sizeof(efeitos) / sizeof(efeitos[0]))
static ma_engine motor;
static ma_sound musica, musicaDia, aguaAmbiente;
static int musicaDiaDisponivel, musicaDiaTocando, aguaAmbienteDisponivel, aguaAmbienteTocando;
static int motorDisponivel, musicaNoiteDisponivel, musicaNoiteTocando;
static int limpezaRegistrada;
static int vitoriaAtiva;
static float volumeDiaAntesVitoria, volumeNoiteAntesVitoria;
static float tempoProximoPasso;
static int estavaNaAgua, latidosPendentes, latidoDisponivel, latidoTocando;
static int indiceGalope = -1, fogoZumbiTocando;
static int donoVozZumbi[VOZES_POR_EFEITO];

static EfeitoAudio *buscaEfeito(const char *alias)
{
    size_t i;
    for (i = 0; i < NUM_EFEITOS; i++)
        if (strcmp(efeitos[i].alias, alias) == 0) return &efeitos[i];
    return NULL;
}

static ma_result abreArquivo(const char *arquivo, ma_uint32 flags, ma_sound *som)
{
#ifdef _WIN32
    wchar_t caminho[32768], relativo[512], *barra;
    DWORD n = GetModuleFileNameW(NULL, caminho, (DWORD)(sizeof(caminho) / sizeof(caminho[0])));
    int nr = MultiByteToWideChar(CP_UTF8, 0, arquivo, -1, relativo,
                                 (int)(sizeof(relativo) / sizeof(relativo[0])));
    if (n && n < sizeof(caminho) / sizeof(caminho[0]) && nr &&
        (barra = wcsrchr(caminho, L'\\')) != NULL) {
        size_t prefixo = (size_t)(barra + 1 - caminho);
        if (prefixo + (size_t)nr <= sizeof(caminho) / sizeof(caminho[0])) {
            memcpy(caminho + prefixo, relativo, (size_t)nr * sizeof(wchar_t));
            if (ma_sound_init_from_file_w(&motor, caminho, flags, NULL, NULL, som) == MA_SUCCESS)
                return MA_SUCCESS;
        }
    }
#endif
    return ma_sound_init_from_file(&motor, arquivo, flags, NULL, NULL, som);
}

static void encerraAudio(void)
{
    size_t i;
    if (!motorDisponivel) return;
    if (musicaNoiteDisponivel) ma_sound_uninit(&musica);
    musicaNoiteDisponivel = musicaNoiteTocando = 0;
    for (i = 0; i < NUM_EFEITOS; i++) {
        int j;
        for (j = efeitos[i].quantidade - 1; j >= 0; j--)
            ma_sound_uninit(&efeitos[i].vozes[j]);
        efeitos[i].quantidade = 0;
        efeitos[i].proxima = 0;
    }
    for (i = 0; i < NUM_GRUPOS; i++) {
        int v, j;
        for (v = 0; v < 3; v++) {
            EfeitoAudio *e = &grupos[i].variantes[v];
            for (j = e->quantidade - 1; j >= 0; j--) ma_sound_uninit(&e->vozes[j]);
            e->quantidade = 0; e->proxima = 0;
        }
        grupos[i].ultima = -1;
    }
    if (musicaDiaDisponivel) ma_sound_uninit(&musicaDia);
    if (aguaAmbienteDisponivel) ma_sound_uninit(&aguaAmbiente);
    musicaDiaDisponivel = musicaDiaTocando = aguaAmbienteDisponivel = aguaAmbienteTocando = 0;
    ma_engine_uninit(&motor);
    motorDisponivel = 0;
    vitoriaAtiva = 0;
}

static ma_sound *tocaEfeito(EfeitoAudio *efeito)
{
    unsigned int j, escolhida;
    ma_sound *voz;
    if (!motorDisponivel || !efeito || !efeito->quantidade) return NULL;
    escolhida = efeito->proxima % (unsigned int)efeito->quantidade;
    for (j = 0; j < (unsigned int)efeito->quantidade; j++) {
        unsigned int indice = (escolhida + j) % (unsigned int)efeito->quantidade;
        if (!ma_sound_is_playing(&efeito->vozes[indice])) { escolhida = indice; break; }
    }
    efeito->proxima = (escolhida + 1) % (unsigned int)efeito->quantidade;
    voz = &efeito->vozes[escolhida];
    ma_sound_stop(voz);
    ma_sound_seek_to_pcm_frame(voz, 0);
    return ma_sound_start(voz) == MA_SUCCESS ? voz : NULL;
}

static ma_sound *tocaSom(const char *alias) { return tocaEfeito(buscaEfeito(alias)); }
static ma_sound *tocaGrupo(int indice)
{
    GrupoVariantes *g = &grupos[indice];
    int disponiveis[3], n = 0, i, escolha;
    for (i = 0; i < 3; i++) if (g->variantes[i].quantidade && i != g->ultima) disponiveis[n++] = i;
    if (!n && g->ultima >= 0 && g->variantes[g->ultima].quantidade) disponiveis[n++] = g->ultima;
    if (!n) return NULL;
    sorteioAudio = sorteioAudio * 1664525u + 1013904223u;
    escolha = disponiveis[(sorteioAudio >> 16) % (unsigned)n];
    g->ultima = escolha;
    return tocaEfeito(&g->variantes[escolha]);
}
static int materialAudio(int tipo)
{
    switch (tipo) {
    case PEDRA: case MINERIO_CARVAO: case MINERIO_FERRO: case CRISTAL: return 1;
    case TRONCO: case TRONCO_CEREJEIRA: return 2;
    case AREIA: return 3;
    case NEVE: return 4;
    case VIDRO: case VIDRO_AZUL: return 5;
    default: return 0;
    }
}
static void carregaEfeito(EfeitoAudio *e)
{
    int j;
    if (abreArquivo(e->arquivo, MA_SOUND_FLAG_NO_SPATIALIZATION, &e->vozes[0]) != MA_SUCCESS) {
        fprintf(stderr, "Audio indisponivel: %s\n", e->arquivo); return;
    }
    e->quantidade = 1;
    for (j = 1; j < VOZES_POR_EFEITO; j++) {
        if (ma_sound_init_copy(&motor, &e->vozes[0], MA_SOUND_FLAG_NO_SPATIALIZATION, NULL, &e->vozes[j]) != MA_SUCCESS) break;
        e->quantidade++;
    }
}

static void paraEfeito(const char *alias)
{
    EfeitoAudio *e = buscaEfeito(alias);
    int i;
    if (e) for (i = 0; i < e->quantidade; i++) ma_sound_stop(&e->vozes[i]);
}

static int efeitoTocando(const char *alias)
{
    EfeitoAudio *e = buscaEfeito(alias);
    int i;
    if (e) for (i = 0; i < e->quantidade; i++)
        if (ma_sound_is_playing(&e->vozes[i])) return 1;
    return 0;
}

void inicializaAudio(void)
{
    ma_engine_config config = ma_engine_config_init();
    size_t i;
    encerraAudio();
    tempoProximoPasso = 0.0f; estavaNaAgua = 0;
    latidosPendentes = latidoDisponivel = latidoTocando = 0;
    indiceGalope = -1; fogoZumbiTocando = 0;
    for (i = 0; i < VOZES_POR_EFEITO; i++) donoVozZumbi[i] = -1;
#ifdef MCG_AUDIO_TESTE_SEM_DISPOSITIVO
    config.noDevice = MA_TRUE;
    config.channels = 2;
    config.sampleRate = 48000;
#endif
    if (ma_engine_init(&config, &motor) != MA_SUCCESS) {
        fprintf(stderr, "Nao foi possivel inicializar audio; o jogo continuara sem som.\n");
        return;
    }
    motorDisponivel = 1;
    if (!limpezaRegistrada) { atexit(encerraAudio); limpezaRegistrada = 1; }
    for (i = 0; i < NUM_EFEITOS; i++) carregaEfeito(&efeitos[i]);
    for (i = 0; i < NUM_GRUPOS; i++) {
        int v;
        grupos[i].ultima = -1;
        for (v = 0; v < 3; v++) carregaEfeito(&grupos[i].variantes[v]);
    }
    latidoDisponivel = buscaEfeito("sndDog")->quantidade > 0;
    if (abreArquivo("assets/audio/night.wav", MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION,
                    &musica) == MA_SUCCESS) {
        musicaNoiteDisponivel = 1;
        ma_sound_set_looping(&musica, MA_TRUE);
        ma_sound_set_volume(&musica, 0.0f);
    } else fprintf(stderr, "Musica noturna indisponivel.\n");
    if (abreArquivo("assets/audio/main/dia.wav", MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION, &musicaDia) == MA_SUCCESS) {
        musicaDiaDisponivel = 1; ma_sound_set_looping(&musicaDia, MA_TRUE); ma_sound_set_volume(&musicaDia, 0);
    } else fprintf(stderr, "Musica diurna indisponivel.\n");
    if (abreArquivo("assets/audio/main/agua.wav", MA_SOUND_FLAG_STREAM, &aguaAmbiente) == MA_SUCCESS) {
        aguaAmbienteDisponivel = 1; ma_sound_set_looping(&aguaAmbiente, MA_TRUE);
        ma_sound_set_volume(&aguaAmbiente, 0.64f); ma_sound_set_min_distance(&aguaAmbiente, 2.5f);
        ma_sound_set_max_distance(&aguaAmbiente, 25.0f); ma_sound_set_rolloff(&aguaAmbiente, 0.85f);
    } else fprintf(stderr, "Agua ambiente indisponivel.\n");
}

void audioQuebra(void) { tocaSom("sndDamage"); }
void audioQuebraBloco(int tipo) { if (!tocaGrupo(6 + materialAudio(tipo))) tocaSom(tipo == VIDRO || tipo == VIDRO_AZUL ? "sndGlass" : "sndDamage"); }
void audioColocaBloco(int tipo) { tocaGrupo(12 + materialAudio(tipo)); }
void audioPular(void) { tocaGrupo(18); }
void audioAterrissa(int tipo) { tocaGrupo(materialAudio(tipo)); }
void audioColeta(void) { if (!tocaGrupo(19)) tocaSom("sndBlockCollect"); }
void audioDano(void) { tocaSom("sndHurt"); }
void audioAtaque(void) { tocaSom("sndDamage"); }
void audioFlechaDisparo(void) { tocaSom("sndArrow"); }
void audioFlechaImpacto(void) { tocaSom("sndArrowImpact"); }
void audioZumbiAtingido(int inimigo)
{
    EfeitoAudio *efeito = buscaEfeito("sndZombieHit");
    ma_sound *voz = tocaEfeito(efeito);
    if (voz) donoVozZumbi[voz - efeito->vozes] = inimigo;
}
void audioParaZumbiAtingido(int inimigo)
{
    EfeitoAudio *efeito = buscaEfeito("sndZombieHit");
    int i;
    if (!efeito) return;
    for (i = 0; i < efeito->quantidade; i++) {
        if (donoVozZumbi[i] == inimigo) {
            ma_sound_stop(&efeito->vozes[i]);
            donoVozZumbi[i] = -1;
        }
    }
}
void audioZumbiMorreu(void) { tocaSom("sndZombieDeath"); }
void audioComer(void) { tocaSom("sndEat"); }

void audioAtualizaPassos(float dt, int andando, int blocoApoio)
{
    if (!andando) { tempoProximoPasso = 0.0f; return; }
    tempoProximoPasso -= dt;
    if (tempoProximoPasso <= 0.0f) {
        if (!tocaGrupo(materialAudio(blocoApoio))) tocaSom("sndWalk");
        tempoProximoPasso = 0.50f;
    }
}
void audioAtualizaAguaAmbiente(int ativo, float x, float y, float z, float dx, float dy, float dz,
                              int temAgua, float ax, float ay, float az)
{
    if (!motorDisponivel || !aguaAmbienteDisponivel) return;
    ma_engine_listener_set_position(&motor, 0, x, y, z);
    ma_engine_listener_set_direction(&motor, 0, dx, dy, dz);
    if (ativo && temAgua) {
        ma_sound_set_position(&aguaAmbiente, ax, ay, az);
        if (!aguaAmbienteTocando) aguaAmbienteTocando = ma_sound_start(&aguaAmbiente) == MA_SUCCESS;
    } else if (aguaAmbienteTocando) { ma_sound_stop(&aguaAmbiente); aguaAmbienteTocando = 0; }
}
void audioAtualizaAgua(int dentroDaAgua)
{
    if (dentroDaAgua && !estavaNaAgua) tocaSom("sndWater");
    estavaNaAgua = dentroDaAgua ? 1 : 0;
}
void audioAtualizaNoite(float tempoMundo, float duracaoDia)
{
    int noite = tempoMundo < 0.25f || tempoMundo >= 0.75f;
    float intensidade = 0.0f;
    if (noite) {
        if (duracaoDia <= 0.0f) intensidade = 1.0f;
        else if (tempoMundo < 0.25f) intensidade = (0.25f - tempoMundo) * duracaoDia / MUSICA_FADE_SEGUNDOS;
        else intensidade = (tempoMundo - 0.75f) * duracaoDia / 30.0f;
        if (intensidade > 1.0f) intensidade = 1.0f;
        if (intensidade < 0.0f) intensidade = 0.0f;
    }
    if (musicaNoiteDisponivel) {
        ma_sound_set_volume(&musica, MUSICA_VOLUME_MAXIMO * intensidade);
        if (noite && !musicaNoiteTocando) {
            ma_sound_seek_to_pcm_frame(&musica, 0);
            musicaNoiteTocando = ma_sound_start(&musica) == MA_SUCCESS;
        } else if (!noite && musicaNoiteTocando) { ma_sound_stop(&musica); musicaNoiteTocando = 0; }
    }
    if (musicaDiaDisponivel) {
        ma_sound_set_volume(&musicaDia, MUSICA_DIA_VOLUME * (1.0f - intensidade));
        if (!musicaDiaTocando) musicaDiaTocando = ma_sound_start(&musicaDia) == MA_SUCCESS;
    }
}
void audioIniciaVitoria(void)
{
    if (!motorDisponivel || vitoriaAtiva) return;
    vitoriaAtiva = 1;
    if (musicaDiaDisponivel) {
        volumeDiaAntesVitoria = ma_sound_get_volume(&musicaDia);
        ma_sound_set_volume(&musicaDia, 0.0f);
    }
    if (musicaNoiteDisponivel) {
        volumeNoiteAntesVitoria = ma_sound_get_volume(&musica);
        ma_sound_set_volume(&musica, 0.0f);
    }
    tocaSom("sndVictory");
}

void audioTerminaVitoria(void)
{
    if (!motorDisponivel || !vitoriaAtiva) return;
    paraEfeito("sndVictory");
    if (musicaDiaDisponivel) ma_sound_set_volume(&musicaDia, volumeDiaAntesVitoria);
    if (musicaNoiteDisponivel) ma_sound_set_volume(&musica, volumeNoiteAntesVitoria);
    vitoriaAtiva = 0;
}

void audioSpawnZumbi(void) { tocaSom("sndZombie"); }
void audioMontaria(void) { tocaSom("sndHorse"); }
void audioCavaloProximo(void) { tocaSom("sndHorseAngry"); }
void audioPorcoProximo(void) { tocaSom("sndPig"); }
void audioAtualizaFogoZumbi(int queimando)
{
    if (!queimando) { paraEfeito("sndZombieFire"); fogoZumbiTocando = 0; }
    else if (!efeitoTocando("sndZombieFire"))
        fogoZumbiTocando = tocaSom("sndZombieFire") != NULL;
}
void audioAtualizaGalope(int andando)
{
    static const char *nomes[] = {"sndGallop1", "sndGallop2", "sndGallop3", "sndGallop4"};
    if (!andando) {
        if (indiceGalope >= 0) paraEfeito(nomes[indiceGalope]);
        indiceGalope = -1; return;
    }
    if (!motorDisponivel) return;
    if (indiceGalope < 0 || !efeitoTocando(nomes[indiceGalope])) {
        indiceGalope = (indiceGalope + 1) % 4;
        tocaSom(nomes[indiceGalope]);
    }
}
void audioAlertaCachorro(void)
{
    if (latidoDisponivel && latidosPendentes < 32) latidosPendentes++;
    audioAtualizaLatidos();
}
void audioAtualizaLatidos(void)
{
    if (latidoTocando && !efeitoTocando("sndDog")) latidoTocando = 0;
    if (!latidoTocando && latidosPendentes > 0) {
        latidosPendentes--;
        latidoTocando = tocaSom("sndDog") != NULL;
    }
}
