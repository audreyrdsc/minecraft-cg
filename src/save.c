#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdint.h>
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#include <wchar.h>
#else
#include <unistd.h>
#endif
#include "../include/save.h"
#include "../include/world.h"
#include "../include/inventory.h"
#include "../include/worldgen.h"
#include "../include/effects.h"
#include "../include/entities.h"
#include "../include/chunks.h"
#include "../include/world_chunks.h"

#include "../include/config.h"

/* Caminhos da API sao UTF-8. A variante larga evita perdas no Windows. */
#ifdef _WIN32
static wchar_t *caminhoLargo(const char *texto)
{
    int n; wchar_t *resultado;
    if (!texto || !(n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, texto, -1, NULL, 0))) { errno = EINVAL; return NULL; }
    resultado = (wchar_t *)malloc((size_t)n * sizeof(*resultado));
    if (!resultado) { errno = ENOMEM; return NULL; }
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, texto, -1, resultado, n)) { free(resultado); errno = EINVAL; return NULL; }
    return resultado;
}
static FILE *abreSave(const char *nome, const char *modo)
{
    wchar_t *w = caminhoLargo(nome); FILE *f;
    if (!w) return NULL;
    f = _wfopen(w, strcmp(modo, "rb") == 0 ? L"rb" : L"wb");
    free(w); return f;
}
static int criaSaveExclusivo(const char *nome, int leitura)
{
    wchar_t *w = caminhoLargo(nome); int fd;
    if (!w) return -1;
    fd = _wopen(w, (leitura ? _O_RDWR : _O_WRONLY) | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
    free(w); return fd;
}
static int removeSave(const char *nome)
{
    wchar_t *w = caminhoLargo(nome); int r;
    if (!w) return -1;
    r = _wremove(w); free(w); return r;
}
static int renomeiaSave(const char *origem, const char *destino)
{
    wchar_t *a = caminhoLargo(origem), *b; int r;
    if (!a) return -1;
    b = caminhoLargo(destino); if (!b) { free(a); return -1; }
    r = _wrename(a, b); free(a); free(b); return r;
}
#else
static FILE *abreSave(const char *nome, const char *modo) { return fopen(nome, modo); }
static int criaSaveExclusivo(const char *nome, int leitura) { return open(nome, (leitura ? O_RDWR : O_WRONLY) | O_CREAT | O_EXCL, 0600); }
static int removeSave(const char *nome) { return remove(nome); }
static int renomeiaSave(const char *a, const char *b) { return rename(a, b); }
#endif
static const char *mensagemErroSave = "Falha ao salvar. Verifique os arquivos e o espaco disponivel.";
const char *saveMensagemErro(void) { return mensagemErroSave; }
static void registraErroCriacaoSave(void)
{
    if (errno == EEXIST) mensagemErroSave = "Falha ao salvar: arquivo temporario ja existe.";
    else if (errno == EACCES || errno == EPERM) mensagemErroSave = "Falha ao salvar: acesso negado ao diretorio.";
    else if (errno == ENOSPC) mensagemErroSave = "Falha ao salvar: espaco insuficiente.";
    else mensagemErroSave = "Falha ao criar arquivo temporario do save.";
}

extern float jogadorX, jogadorY, jogadorZ;
extern float yaw, pitch;
extern float vidaJogador, fomeJogador, saturacaoJogador;
extern float tempoRegeneracaoJogador;
extern float tempoMundo;
extern int itemSelecionado;
extern void reconstroiLuzes(void);
extern void construirMundo(void);

typedef struct {
    char assinatura[8];
    unsigned int versao;
    unsigned int seed;
    float jogadorX, jogadorY, jogadorZ;
    float yaw, pitch;
    float vida, fome, saturacao, tempo;
    float tempoRegeneracao;
    int itemSelecionado;
    int chuva;
} CabecalhoSave;

/* V12 acrescenta checksum do arquivo inteiro, codificado em little-endian.
   O corpo permanece no layout nativo historico; nao implica portabilidade. */
static int checksumSave(FILE *arquivo, long tamanho, uint32_t *resultado)
{
    unsigned char buffer[4096];
    uint32_t h = 2166136261u;
    long restante = tamanho;
    if (tamanho < 0 || fseek(arquivo, 0, SEEK_SET) != 0) return 0;
    while (restante > 0) {
        size_t i, n = restante < (long)sizeof(buffer) ? (size_t)restante : sizeof(buffer);
        if (fread(buffer, 1, n, arquivo) != n) return 0;
        for (i = 0; i < n; ++i) h = (h ^ buffer[i]) * 16777619u;
        restante -= (long)n;
    }
    *resultado = h;
    return 1;
}

static int gravaChecksumSave(FILE *arquivo)
{
    long tamanho;
    uint32_t h;
    unsigned char bytes[4];
    if (fflush(arquivo) != 0 || (tamanho = ftell(arquivo)) < 0 ||
        !checksumSave(arquivo, tamanho, &h) || fseek(arquivo, tamanho, SEEK_SET) != 0) return 0;
    bytes[0] = (unsigned char)h; bytes[1] = (unsigned char)(h >> 8);
    bytes[2] = (unsigned char)(h >> 16); bytes[3] = (unsigned char)(h >> 24);
    return fwrite(bytes, 1, sizeof(bytes), arquivo) == sizeof(bytes);
}

static int verificaChecksumSave(FILE *arquivo)
{
    long tamanho;
    uint32_t h, armazenado;
    unsigned char b[4];
    if (fseek(arquivo, 0, SEEK_END) != 0 || (tamanho = ftell(arquivo)) < 4 ||
        !checksumSave(arquivo, tamanho - 4, &h) || fread(b, 1, 4, arquivo) != 4) return 0;
    armazenado = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
    return h == armazenado && fseek(arquivo, (long)sizeof(CabecalhoSave), SEEK_SET) == 0;
}

static int cabecalhoSeguro(const CabecalhoSave *c)
{
    return isfinite(c->jogadorX) && isfinite(c->jogadorY) && isfinite(c->jogadorZ) &&
        fabsf(c->jogadorX) <= 9999984.0f && fabsf(c->jogadorZ) <= 9999984.0f &&
        fabsf(c->jogadorY) <= 100000.0f && isfinite(c->yaw) && isfinite(c->pitch) &&
        isfinite(c->vida) && isfinite(c->fome) && isfinite(c->saturacao) &&
        isfinite(c->tempo) && isfinite(c->tempoRegeneracao) &&
        c->itemSelecionado >= 0 && c->itemSelecionado < NUM_ITENS;
}

static int inventarioSeguro(const Inventory *inv)
{
    int i;
    for (i = 0; i < INVENTORY_SLOTS; ++i)
        if (inv->slots[i].quantidade < 0 || inv->slots[i].quantidade > 1000000) return 0;
    return 1;
}

static int arquivosIguais(FILE *a, FILE *b)
{
    unsigned char x[4096], y[4096];
    size_t nx, ny;
    rewind(a);
    do {
        nx = fread(x, 1, sizeof(x), a); ny = fread(y, 1, sizeof(y), b);
        if (ferror(a) || ferror(b)) return -1;
        if (nx != ny || memcmp(x, y, nx) != 0) return 0;
    } while (nx != 0);
    return 1;
}

/* Nunca substitui backup anterior: se for diferente cria uma copia numerada. */
static int preservaSaveAntigo(FILE *original, const char *caminho, unsigned int versao)
{
    char nome[512];
    unsigned char buffer[4096];
    size_t lidos;
    FILE *backup;
    int ok = 1;
    int fd;
    unsigned tentativa;
    for (tentativa = 0; tentativa < 10000; ++tentativa) {
        int n = tentativa == 0 ? snprintf(nome, sizeof(nome), "%s.v%u.bak", caminho, versao) :
            snprintf(nome, sizeof(nome), "%s.v%u.%u.bak", caminho, versao, tentativa);
        if (n < 0 || (size_t)n >= sizeof(nome)) return 0;
        backup = abreSave(nome, "rb");
        if (backup) {
            int iguais = arquivosIguais(original, backup);
            if (fclose(backup) != 0 || iguais < 0) return 0;
            if (iguais) return 1;
            continue;
        }
        if (errno != ENOENT) return 0;
        break;
    }
    if (tentativa == 10000) return 0;
    fd = criaSaveExclusivo(nome, 0);
    if (fd < 0) return 0;
#ifdef _WIN32
    backup = _fdopen(fd, "wb");
    if (!backup) { _close(fd); removeSave(nome); return 0; }
#else
    backup = fdopen(fd, "wb");
    if (!backup) { close(fd); removeSave(nome); return 0; }
#endif
    rewind(original);
    while ((lidos = fread(buffer, 1, sizeof(buffer), original)) > 0)
        if (fwrite(buffer, 1, lidos, backup) != lidos) { ok = 0; break; }
    if (ferror(original)) ok = 0;
    if (fclose(backup) != 0) ok = 0;
    if (!ok) removeSave(nome); /* apenas arquivo criado por esta chamada */
    return ok;
}

int salvaJogo(const char *caminho)
{
    char caminhoTemporario[512];
    char caminhoBackup[512];
    FILE *arquivo;
    int backupCriado = 0;
    int fd;
    CabecalhoSave cabecalho;

    mensagemErroSave = "Falha ao salvar. Verifique os arquivos e o espaco disponivel.";
    if (!caminho || strlen(caminho) >= sizeof(caminhoTemporario) - 5) {
        mensagemErroSave = "Falha ao salvar: caminho invalido ou muito longo."; return 0;
    }
    snprintf(caminhoTemporario, sizeof(caminhoTemporario), "%s.tmp", caminho);
    snprintf(caminhoBackup, sizeof(caminhoBackup), "%s.bak", caminho);
    fd = criaSaveExclusivo(caminhoTemporario, 1);
    if (fd < 0) { registraErroCriacaoSave(); return 0; }
#ifdef _WIN32
    arquivo = _fdopen(fd, "w+b");
    if (!arquivo) { _close(fd); removeSave(caminhoTemporario); return 0; }
#else
    arquivo = fdopen(fd, "w+b");
    if (!arquivo) { close(fd); removeSave(caminhoTemporario); return 0; }
#endif
    memset(&cabecalho, 0, sizeof(cabecalho));
    memcpy(cabecalho.assinatura, "MCGSV01", 7);
    cabecalho.versao = chunksAtivos() ? 12 : versaoGerador() == 0 ? 8 : versaoGerador() == 1 ? 9 : 10;
    cabecalho.seed = sementeMundo;
    cabecalho.jogadorX = jogadorX;
    cabecalho.jogadorY = jogadorY;
    cabecalho.jogadorZ = jogadorZ;
    cabecalho.yaw = yaw;
    cabecalho.pitch = pitch;
    cabecalho.vida = vidaJogador;
    cabecalho.fome = fomeJogador;
    cabecalho.saturacao = saturacaoJogador;
    cabecalho.tempo = tempoMundo;
    cabecalho.itemSelecionado = itemSelecionado;
    cabecalho.chuva = chuvaEstaAtiva();
    cabecalho.tempoRegeneracao = tempoRegeneracaoJogador;

    if (fwrite(&cabecalho, sizeof(cabecalho), 1, arquivo) != 1 ||
        !gravaMundoBase(arquivo) ||
        fwrite(&inventario, sizeof(inventario), 1, arquivo) != 1 ||
        !salvaEstadoEntidades(arquivo) ||
        !salvaEstadoAnimais(arquivo) ||
        fwrite(progressoCombate, sizeof(progressoCombate), 1, arquivo) != 1 ||
        fwrite(&vitoriaConfirmada, sizeof(vitoriaConfirmada), 1, arquivo) != 1 ||
        (cabecalho.versao >= 11 && !gravaSnapshotChunks(arquivo)) ||
        (cabecalho.versao == 12 && !gravaChecksumSave(arquivo))) {
        fclose(arquivo);
        removeSave(caminhoTemporario);
        return 0;
    }
    if (fclose(arquivo) != 0) {
        removeSave(caminhoTemporario);
        return 0;
    }
    {
        FILE *existente = abreSave(caminhoBackup, "rb");
        if (existente) { fclose(existente); mensagemErroSave = "Falha ao salvar: backup anterior ainda existe."; removeSave(caminhoTemporario); return 0; }
        if (errno != ENOENT) { removeSave(caminhoTemporario); return 0; }
    }
    {
        FILE *existente = abreSave(caminho, "rb");
        if (existente) {
            fclose(existente);
            if (renomeiaSave(caminho, caminhoBackup) != 0) { removeSave(caminhoTemporario); return 0; }
            backupCriado = 1;
        } else if (errno != ENOENT) { removeSave(caminhoTemporario); return 0; }
    }
    if (renomeiaSave(caminhoTemporario, caminho) != 0) {
        removeSave(caminhoTemporario);
        if (backupCriado) renomeiaSave(caminhoBackup, caminho);
        return 0;
    }
    if (backupCriado) removeSave(caminhoBackup);
    return 1;
}

static int ultimoSaveNaoEncontrado;
int saveNaoEncontrado(void) { return ultimoSaveNaoEncontrado; }

int carregaJogo(const char *caminho)
{
    FILE *arquivo;
    CabecalhoSave cabecalho;
    Inventory novoInventario;
    unsigned char *blocos;
    size_t tamanhoBlocos;
    SnapshotChunks *snapshot = NULL;
    EstadoEntidadesLido *entidades = NULL;
    unsigned versaoNova;
    int progresso[3] = {0, 0, 0}, confirmada = 0;

    ultimoSaveNaoEncontrado = 0;
    if (!caminho) return 0;
    arquivo = abreSave(caminho, "rb");
    if (!arquivo) { ultimoSaveNaoEncontrado = errno == ENOENT; return 0; }
    if (fread(&cabecalho, sizeof(cabecalho), 1, arquivo) != 1 ||
        memcmp(cabecalho.assinatura, "MCGSV01", 7) != 0 ||
        (cabecalho.versao < 5 || cabecalho.versao > 12) ||
        (cabecalho.versao == 12 && !verificaChecksumSave(arquivo)) ||
        !cabecalhoSeguro(&cabecalho)) {
        fclose(arquivo);
        return 0;
    }
    tamanhoBlocos = cabecalho.versao == 5 ? 64u * ALTURA_MUNDO * 64u : (size_t)LADO * ALTURA_MUNDO * LADO;
    blocos = (unsigned char *)malloc(tamanhoBlocos);
    if (!blocos || fread(blocos, tamanhoBlocos, 1, arquivo) != 1 ||
        fread(&novoInventario, sizeof(novoInventario), 1, arquivo) != 1 ||
        !inventarioSeguro(&novoInventario)) {
        free(blocos);
        fclose(arquivo);
        return 0;
    }
    /* Le todos os dados antes de trocar qualquer parte do estado ativo. */
    entidades = leEstadoEntidades(arquivo, cabecalho.versao >= 6);
    if (!entidades) {
        free(blocos); fclose(arquivo); return 0;
    }
    if (cabecalho.versao >= 8) {
        if (fread(progresso, sizeof(progresso), 1, arquivo) != 1 || fread(&confirmada, sizeof(confirmada), 1, arquivo) != 1) { liberaEstadoEntidades(entidades); free(blocos); fclose(arquivo); return 0; }
    }
    /* V8-v10 terminam depois do progresso. Impede que um v12 com a versao
       corrompida seja aceito como arquivo antigo sem verificar o checksum. */
    if (cabecalho.versao >= 8 && cabecalho.versao <= 10 &&
        (fgetc(arquivo) != EOF || ferror(arquivo))) {
        liberaEstadoEntidades(entidades); free(blocos); fclose(arquivo); return 0;
    }
    versaoNova = cabecalho.versao < 9 ? 0 : cabecalho.versao == 9 ? 1 : 2;
    if (cabecalho.versao >= 11 || chunksAtivos()) {
        snapshot = leSnapshotChunksComRodape(cabecalho.versao >= 11 ? arquivo : NULL, cabecalho.seed, &versaoNova, cabecalho.versao == 12 ? 4 : 0);
        if (!snapshot) { liberaEstadoEntidades(entidades); free(blocos); fclose(arquivo); return 0; }
        if (cabecalho.versao < 11) {
            if (!defineBordaSnapshot(snapshot, blocos, cabecalho.versao == 5 ? 64 : LADO)) {
                liberaSnapshotChunks(snapshot); liberaEstadoEntidades(entidades); free(blocos); fclose(arquivo); return 0;
            }
            versaoNova += 3;
        }
    }
    if ((cabecalho.versao < 8 || (chunksAtivos() && cabecalho.versao < 12)) &&
        !preservaSaveAntigo(arquivo, caminho, cabecalho.versao)) {
        liberaSnapshotChunks(snapshot); liberaEstadoEntidades(entidades); free(blocos);
        fclose(arquivo);
        return 0;
    }
    if (fclose(arquivo) != 0) {
        liberaSnapshotChunks(snapshot); liberaEstadoEntidades(entidades); free(blocos); return 0;
    }
    if (snapshot) {
        int ok = aplicaSnapshotChunks(snapshot, cabecalho.seed, versaoNova);
        liberaSnapshotChunks(snapshot);
        if (!ok) { liberaEstadoEntidades(entidades); free(blocos); return 0; }
    } else {
        defineSementeMundo(cabecalho.seed);
        defineVersaoGerador((int)versaoNova);
    }
    aplicaEstadoEntidades(entidades);
    liberaEstadoEntidades(entidades);
    memcpy(progressoCombate, progresso, sizeof(progresso)); vitoriaConfirmada = confirmada;
    limpaFlechas();
    if (cabecalho.versao == 5) {
        construirMundo();
        restauraMundoBase(blocos, 64);
    } else {
        /* Versoes 6 em diante ja contem a regiao inteira: preserva ate os
           chunks que coincidem com a geracao antiga, inclusive escavacoes. */
        restauraMundoBase(blocos, LADO);
    }
    free(blocos);
    inventario = novoInventario;
    jogadorX = cabecalho.jogadorX;
    jogadorY = cabecalho.jogadorY;
    jogadorZ = cabecalho.jogadorZ;
    yaw = cabecalho.yaw;
    pitch = cabecalho.pitch;
    vidaJogador = cabecalho.vida;
    fomeJogador = cabecalho.fome;
    saturacaoJogador = cabecalho.saturacao;
    tempoRegeneracaoJogador = cabecalho.tempoRegeneracao;
    tempoMundo = cabecalho.tempo;
    if (cabecalho.versao == 5) iniciaAnimais();
    itemSelecionado = cabecalho.itemSelecionado;
    defineChuva(cabecalho.chuva);
    revisaoMundo++;
    invalidaCacheFacesTodos();
    marcaTodosChunksSujo();
    sincronizaHotbar();
    reconstroiLuzes();
    return 1;
}
