#include "../include/world_chunks.h"
#include "../include/world.h"
#include "../include/worldgen.h"
#include "../include/chunk_cache.h"
#include "../include/chunk_file.h"
#include "../include/chunks.h"
#include "../include/blocks.h"
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <stdint.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#define criaDiretorio(p) _mkdir(p)
#define removeDiretorioVazio(p) _rmdir(p)
#else
#include <unistd.h>
#define criaDiretorio(p) mkdir(p, 0700)
#define removeDiretorioVazio(p) rmdir(p)
#endif

#define MAX_CHUNKS_SNAPSHOT 16384u
typedef struct { int32_t x, z; unsigned char blocos[CHUNK_BLOCOS]; } RegistroChunk;
typedef struct { int x, z; } Coordenada;
struct SnapshotChunks { size_t quantidade; RegistroChunk *registros; int ladoBorda; unsigned char borda[4][LADO]; };

struct MundoChunks {
    ChunkArquivo arquivo;
    ChunkCache *cache;
    char *diretorio;
    Coordenada *alterados;
    size_t quantidade, capacidadeRegistros, capacidadeCache;
    int sessao;
};
static MundoChunks *ativo;

static int estadoCompativel(const MundoChunks *m)
{
    return m && m == ativo && m->arquivo.seed == sementeMundo &&
           m->arquivo.versaoGerador == (unsigned int)versaoGerador();
}
static int leExterno(void *ptr, int x, int y, int z, unsigned char *bloco)
{
    MundoChunks *m = ptr;
    return estadoCompativel(m) && leChunkCache(m->cache, x, y, z, bloco);
}
static int escreveExterno(void *ptr, int x, int y, int z, unsigned char bloco)
{
    MundoChunks *m = ptr;
    size_t i;
    int cx = coordenadaChunk(x), cz = coordenadaChunk(z);
    Coordenada *novos;
    if (!estadoCompativel(m)) return 0;
    if (!m->sessao) return escreveChunkCache(m->cache, x, y, z, bloco);
    for (i = 0; i < m->quantidade; ++i)
        if (m->alterados[i].x == cx && m->alterados[i].z == cz) break;
    if (i == m->quantidade) {
        if (i >= MAX_CHUNKS_SNAPSHOT) return 0;
        if (i == m->capacidadeRegistros) {
            size_t capacidade = i ? i * 2 : 32;
            novos = realloc(m->alterados, capacidade * sizeof(*novos));
            if (!novos) return 0;
            m->alterados = novos; m->capacidadeRegistros = capacidade;
        }
        m->alterados[i].x = cx; m->alterados[i].z = cz;
        m->quantidade++;
    }
    return escreveChunkCache(m->cache, x, y, z, bloco);
}

MundoChunks *abreMundoChunks(const char *diretorio, size_t capacidade)
{
    MundoChunks *m;
    struct stat info;
    size_t tamanho;
    if (ativo || !diretorio || !diretorio[0] || stat(diretorio, &info) != 0) return NULL;
#ifdef _WIN32
    if ((info.st_mode & _S_IFMT) != _S_IFDIR) return NULL;
#else
    if (!S_ISDIR(info.st_mode)) return NULL;
#endif
    tamanho = strlen(diretorio) + 1;
    m = (MundoChunks *)calloc(1, sizeof(*m));
    if (!m) return NULL;
    m->diretorio = (char *)malloc(tamanho);
    if (!m->diretorio) { free(m); return NULL; }
    memcpy(m->diretorio, diretorio, tamanho);
    m->arquivo.diretorio = m->diretorio;
    m->arquivo.seed = sementeMundo;
    m->arquivo.versaoGerador = (unsigned int)versaoGerador();
    m->capacidadeCache = capacidade;
    m->cache = criaChunkCache(capacidade, carregaChunkArquivo, gravaChunkArquivo,
                              geraChunkProcedural, &m->arquivo);
    if (!m->cache) { free(m->diretorio); free(m); return NULL; }
    ativo = m;
    defineMundoExterno(leExterno, escreveExterno, m);
    return m;
}

int descarregaMundoChunks(MundoChunks *m)
{
    return estadoCompativel(m) && descarregaChunkCache(m->cache);
}

int fechaMundoChunks(MundoChunks *m)
{
    if (!estadoCompativel(m) || !destroiChunkCache(m->cache)) return 0;
    defineMundoExterno(NULL, NULL, NULL);
    ativo = NULL;
    /* Somente a propria sessao vazia pode ser removida; rmdir nao apaga
       conteudo desconhecido nem sobras potencialmente recuperaveis. */
    if (m->sessao && m->quantidade == 0) (void)removeDiretorioVazio(m->diretorio);
    free(m->diretorio);
    free(m->alterados);
    free(m);
    return 1;
}

int chunksAtivos(void) { return ativo != NULL; }
int copiaChunkAtivo(int chunkX, int chunkZ, unsigned char *dados)
{
    if (!estadoCompativel(ativo) || !dados) return 0;
    if (leChunkInteiro(ativo->cache, chunkX, chunkZ, dados)) return 1;
    registraErroMundoExterno();
    return 0;
}
int liberaChunksDistantes(int centroX, int centroZ, unsigned raio)
{
    return estadoCompativel(ativo) && descarregaChunksDistantes(ativo->cache, centroX, centroZ, raio);
}

/* mkdir exclusivo impede que duas sessoes compartilhem arquivos. */
static int novoDiretorio(char *nome, size_t tamanho)
{
    static unsigned contador;
    unsigned i;
    for (i = 0; i < 10000; ++i) {
        int n = snprintf(nome, tamanho, ".mcg-session-%lu-%u", (unsigned long)time(NULL), contador++);
        if (n < 0 || (size_t)n >= tamanho) return 0;
        if (criaDiretorio(nome) == 0) return 1;
    }
    return 0;
}

static void encerraSessaoNoProcesso(void)
{
    if (ativo && ativo->sessao && !fechaMundoChunks(ativo))
        fprintf(stderr, "Falha ao gravar chunks ao encerrar; a sessao foi preservada.\n");
}

static void registraEncerramento(void)
{
    static int registrado;
    if (!registrado && atexit(encerraSessaoNoProcesso) == 0) registrado = 1;
}

int iniciaSessaoChunks(size_t capacidade)
{
    char dir[128];
    MundoChunks *m;
    if (ativo || !novoDiretorio(dir, sizeof(dir))) return 0;
    m = abreMundoChunks(dir, capacidade);
    if (!m) { (void)removeDiretorioVazio(dir); return 0; }
    m->sessao = 1;
    registraEncerramento();
    return 1;
}

static uint32_t checksumRegistro(const RegistroChunk *r)
{
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 0; i < CHUNK_BLOCOS; ++i) h = (h ^ r->blocos[i]) * 16777619u;
    return h ^ (uint32_t)r->x ^ ((uint32_t)r->z * 16777619u);
}

int gravaSnapshotChunks(FILE *arquivo)
{
    uint32_t count, versao;
    size_t i;
    RegistroChunk r;
    if (!arquivo || !estadoCompativel(ativo) || !ativo->sessao) return 0;
    count = (uint32_t)ativo->quantidade; versao = ativo->arquivo.versaoGerador;
    if (fwrite(&versao, sizeof(versao), 1, arquivo) != 1) return 0;
    if (versao >= 3) {
        unsigned char borda[4][LADO], lado;
        int l = obtemBordaGerador(borda);
        if (l != 64 && l != LADO) return 0;
        lado = (unsigned char)l;
        if (fwrite(&lado, 1, 1, arquivo) != 1 || fwrite(borda, 1, sizeof(borda), arquivo) != sizeof(borda)) return 0;
    }
    if (fwrite(&count, sizeof(count), 1, arquivo) != 1) return 0;
    for (i = 0; i < count; ++i) {
        uint32_t soma;
        r.x = ativo->alterados[i].x; r.z = ativo->alterados[i].z;
        if (!leChunkInteiro(ativo->cache, r.x, r.z, r.blocos)) return 0;
        soma = checksumRegistro(&r);
        if (fwrite(&r.x, sizeof(r.x), 1, arquivo) != 1 ||
            fwrite(&r.z, sizeof(r.z), 1, arquivo) != 1 ||
            fwrite(r.blocos, 1, CHUNK_BLOCOS, arquivo) != CHUNK_BLOCOS ||
            fwrite(&soma, sizeof(soma), 1, arquivo) != 1) return 0;
    }
    return 1;
}

void liberaSnapshotChunks(SnapshotChunks *s)
{
    if (s) { free(s->registros); free(s); }
}

int defineBordaSnapshot(SnapshotChunks *s, const unsigned char *blocos, int lado)
{
    int ladoIndice, i, y;
    if (!s || !blocos || (lado != 64 && lado != LADO)) return 0;
    memset(s->borda, 0, sizeof(s->borda)); s->ladoBorda = lado;
    for (ladoIndice = 0; ladoIndice < 4; ++ladoIndice) for (i = 0; i < lado; ++i) {
        int x = ladoIndice == 0 ? 0 : ladoIndice == 1 ? lado - 1 : i;
        int z = ladoIndice == 2 ? 0 : ladoIndice == 3 ? lado - 1 : i;
        for (y = ALTURA_MUNDO - 1; y >= 0; --y) {
            int bloco = blocos[((size_t)x * ALTURA_MUNDO + y) * lado + z];
            if (bloco == GRAMA || bloco == TERRA || bloco == PEDRA || bloco == AREIA ||
                bloco == AGUA || bloco == NEVE || bloco == MINERIO_CARVAO || bloco == MINERIO_FERRO) {
                s->borda[ladoIndice][i] = (unsigned char)y; break;
            }
        }
    }
    return 1;
}

SnapshotChunks *leSnapshotChunksComRodape(FILE *arquivo, uint32_t seed, unsigned *versao, int bytesRodape)
{
    SnapshotChunks *s = calloc(1, sizeof(*s));
    uint32_t count = 0, v, soma;
    size_t i, j;
    (void)seed;
    if (!s || !versao) { free(s); return NULL; }
    if (!arquivo) return s; /* save antigo: sessao externa vazia */
    if (fread(&v, sizeof(v), 1, arquivo) != 1 || v > 5 || (v >= 3 && bytesRodape != 4)) goto erro;
    if (v >= 3) {
        unsigned char lado;
        size_t k;
        if (fread(&lado, 1, 1, arquivo) != 1 || (lado != 64 && lado != LADO) ||
            fread(s->borda, 1, sizeof(s->borda), arquivo) != sizeof(s->borda)) goto erro;
        s->ladoBorda = lado;
        for (k = 0; k < sizeof(s->borda); ++k)
            if (((unsigned char *)s->borda)[k] >= ALTURA_MUNDO) goto erro;
    }
    if (fread(&count, sizeof(count), 1, arquivo) != 1 || count > MAX_CHUNKS_SNAPSHOT) goto erro;
    *versao = v;
    s->quantidade = count;
    if (count && !(s->registros = malloc((size_t)count * sizeof(*s->registros)))) goto erro;
    for (i = 0; i < count; ++i) {
        RegistroChunk *r = &s->registros[i];
        if (fread(&r->x, sizeof(r->x), 1, arquivo) != 1 ||
            fread(&r->z, sizeof(r->z), 1, arquivo) != 1 ||
            fread(r->blocos, 1, CHUNK_BLOCOS, arquivo) != CHUNK_BLOCOS ||
            fread(&soma, sizeof(soma), 1, arquivo) != 1 || soma != checksumRegistro(r)) goto erro;
        for (j = 0; j < i; ++j)
            if (s->registros[j].x == r->x && s->registros[j].z == r->z) goto erro;
    }
    for (i = 0; i < (size_t)bytesRodape; ++i) if (fgetc(arquivo) == EOF) goto erro;
    if (fgetc(arquivo) != EOF || ferror(arquivo)) goto erro;
    return s;
erro:
    liberaSnapshotChunks(s); return NULL;
}

SnapshotChunks *leSnapshotChunks(FILE *arquivo, uint32_t seed, unsigned *versao)
{
    return leSnapshotChunksComRodape(arquivo, seed, versao, 0);
}

int aplicaSnapshotChunks(SnapshotChunks *s, uint32_t seed, unsigned versao)
{
    char dir[128];
    ChunkArquivo destino;
    MundoChunks *novo, *antigo = ativo;
    size_t i, capacidade = antigo ? antigo->capacidadeCache : 128;
    if (!s || versao > 5 || (versao >= 3 && s->ladoBorda != 64 && s->ladoBorda != LADO) ||
        !novoDiretorio(dir, sizeof(dir))) return 0;
    destino.diretorio = dir; destino.seed = seed; destino.versaoGerador = versao;
    for (i = 0; i < s->quantidade; ++i)
        if (!gravaChunkArquivo(&destino, s->registros[i].x, s->registros[i].z, s->registros[i].blocos)) return 0;
    novo = calloc(1, sizeof(*novo));
    if (!novo) return 0;
    novo->diretorio = malloc(strlen(dir) + 1);
    if (!novo->diretorio) { free(novo); return 0; }
    strcpy(novo->diretorio, dir);
    novo->arquivo.diretorio = novo->diretorio;
    novo->arquivo.seed = seed; novo->arquivo.versaoGerador = versao;
    novo->capacidadeCache = capacidade; novo->sessao = 1;
    if (s->quantidade) {
        novo->alterados = malloc(s->quantidade * sizeof(*novo->alterados));
        if (!novo->alterados) { free(novo->diretorio); free(novo); return 0; }
        novo->capacidadeRegistros = novo->quantidade = s->quantidade;
        for (i = 0; i < s->quantidade; ++i) {
            novo->alterados[i].x = s->registros[i].x; novo->alterados[i].z = s->registros[i].z;
        }
    }
    novo->cache = criaChunkCache(capacidade, carregaChunkArquivo, gravaChunkArquivo,
                                 geraChunkProcedural, &novo->arquivo);
    if (!novo->cache) { free(novo->alterados); free(novo->diretorio); free(novo); return 0; }
    if (antigo && !fechaMundoChunks(antigo)) {
        destroiChunkCache(novo->cache); free(novo->alterados); free(novo->diretorio); free(novo); return 0;
    }
    if (versao >= 3) defineBordaGerador(s->ladoBorda, s->borda);
    defineSementeMundo(seed); defineVersaoGerador((int)versao);
    ativo = novo;
    defineMundoExterno(leExterno, escreveExterno, novo);
    registraEncerramento();
    return 1;
}
