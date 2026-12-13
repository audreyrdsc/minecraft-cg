#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "../include/chunk_file.h"
#include "../include/chunk_cache.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#define fechaDescritor _close
#define abreArquivoDescritor _fdopen
#else
#include <unistd.h>
#define fechaDescritor close
#define abreArquivoDescritor fdopen
#endif

#define CABECALHO_BYTES 28

static void escreve32(unsigned char *p, uint32_t valor)
{
    p[0] = (unsigned char)valor; p[1] = (unsigned char)(valor >> 8);
    p[2] = (unsigned char)(valor >> 16); p[3] = (unsigned char)(valor >> 24);
}
static uint32_t le32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 |
           (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static uint32_t checksum(const unsigned char *dados)
{
    size_t i;
    uint32_t h = 2166136261u;
    for (i = 0; i < CHUNK_BLOCOS; i++) h = (h ^ dados[i]) * 16777619u;
    return h;
}

static int nomeChunk(const ChunkArquivo *ctx, int x, int z, char *nome, size_t tamanho)
{
    int n;
    if (!ctx || !ctx->diretorio || !ctx->diretorio[0]) return 0;
    n = snprintf(nome, tamanho, "%s/chunk_%u_%u_%d_%d.dat", ctx->diretorio,
                 (unsigned)ctx->seed, (unsigned)ctx->versaoGerador, x, z);
    return n >= 0 && (size_t)n < tamanho;
}

int carregaChunkArquivo(void *contexto, int chunkX, int chunkZ, unsigned char *dados)
{
    ChunkArquivo *ctx = contexto;
    unsigned char cabecalho[CABECALHO_BYTES], temporario[CHUNK_BLOCOS];
    char nome[1024], backup[1032], temporarioNome[1032];
    FILE *arquivo;
    int valido, recuperando = 0;
    if (!dados || !nomeChunk(ctx, chunkX, chunkZ, nome, sizeof(nome))) return -1;
    arquivo = fopen(nome, "rb");
    if (!arquivo) {
        FILE *pendente;
        if (errno != ENOENT) return -1;
        if (snprintf(backup, sizeof(backup), "%s.bak", nome) >= (int)sizeof(backup) ||
            snprintf(temporarioNome, sizeof(temporarioNome), "%s.tmp", nome) >= (int)sizeof(temporarioNome)) return -1;
        /* Uma gravacao pendente pode conter dados mais recentes; nao gerar
           terreno novo nem descarta-la automaticamente. */
        pendente = fopen(temporarioNome, "rb");
        if (pendente) { fclose(pendente); return -1; }
        if (errno != ENOENT) return -1;
        arquivo = fopen(backup, "rb");
        if (!arquivo) return errno == ENOENT ? 0 : -1;
        recuperando = 1;
    }
    valido = fread(cabecalho, 1, sizeof(cabecalho), arquivo) == sizeof(cabecalho) &&
        memcmp(cabecalho, "MCGCHK01", 8) == 0 &&
        le32(cabecalho + 8) == ctx->seed && le32(cabecalho + 12) == ctx->versaoGerador &&
        le32(cabecalho + 16) == (uint32_t)chunkX && le32(cabecalho + 20) == (uint32_t)chunkZ &&
        fread(temporario, 1, CHUNK_BLOCOS, arquivo) == CHUNK_BLOCOS &&
        le32(cabecalho + 24) == checksum(temporario) && fgetc(arquivo) == EOF && !ferror(arquivo);
    if (fclose(arquivo) != 0) valido = 0;
    if (!valido) return -1;
    if (recuperando && rename(backup, nome) != 0) return -1;
    memcpy(dados, temporario, CHUNK_BLOCOS);
    return 1;
}

int gravaChunkArquivo(void *contexto, int chunkX, int chunkZ, const unsigned char *dados)
{
    ChunkArquivo *ctx = contexto;
    unsigned char cabecalho[CABECALHO_BYTES];
    char nome[1024], temporario[1032], backup[1032];
    FILE *arquivo, *existente;
    int fd, haviaAnterior = 0, ok;
    if (!dados || !nomeChunk(ctx, chunkX, chunkZ, nome, sizeof(nome))) return 0;
    if (snprintf(temporario, sizeof(temporario), "%s.tmp", nome) >= (int)sizeof(temporario) ||
        snprintf(backup, sizeof(backup), "%s.bak", nome) >= (int)sizeof(backup)) return 0;
    /* Nao sobrescrever sobras de uma gravacao anterior que possam ser recuperadas. */
#ifdef _WIN32
    fd = _open(temporario, _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
#else
    fd = open(temporario, O_WRONLY | O_CREAT | O_EXCL, 0600);
#endif
    if (fd < 0) return 0;
    arquivo = abreArquivoDescritor(fd, "wb");
    if (!arquivo) { fechaDescritor(fd); remove(temporario); return 0; }
    memcpy(cabecalho, "MCGCHK01", 8);
    escreve32(cabecalho + 8, ctx->seed); escreve32(cabecalho + 12, ctx->versaoGerador);
    escreve32(cabecalho + 16, (uint32_t)chunkX); escreve32(cabecalho + 20, (uint32_t)chunkZ);
    escreve32(cabecalho + 24, checksum(dados));
    ok = fwrite(cabecalho, 1, sizeof(cabecalho), arquivo) == sizeof(cabecalho) &&
         fwrite(dados, 1, CHUNK_BLOCOS, arquivo) == CHUNK_BLOCOS;
    if (fclose(arquivo) != 0) ok = 0;
    if (!ok) { remove(temporario); return 0; }
    existente = fopen(backup, "rb");
    if (existente) { fclose(existente); remove(temporario); return 0; }
    if (errno != ENOENT) { remove(temporario); return 0; }
    existente = fopen(nome, "rb");
    if (existente) {
        fclose(existente);
        if (rename(nome, backup) != 0) { remove(temporario); return 0; }
        haviaAnterior = 1;
    } else if (errno != ENOENT) { remove(temporario); return 0; }
    if (rename(temporario, nome) != 0) {
        if (haviaAnterior) rename(backup, nome);
        remove(temporario);
        return 0;
    }
    if (haviaAnterior) remove(backup);
    return 1;
}
