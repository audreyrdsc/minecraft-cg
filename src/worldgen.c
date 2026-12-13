#include <math.h>
#include <stdint.h>
#include <string.h>
#include "../include/worldgen.h"
#include "../include/blocks.h"
#include "../include/chunk_cache.h"

unsigned int sementeMundo = 20261119u;
static int geracaoLegada = 0;
static int versaoAtual = 2;
static int ladoBorda;
static unsigned char bordaGerador[4][LADO];

void defineVersaoGerador(int versao) { versaoAtual = versao < 0 ? 0 : versao > 5 ? 5 : versao; }
int versaoGerador(void) { return versaoAtual; }

int defineBordaGerador(int lado, const unsigned char borda[4][LADO])
{
    int i, j;
    if (!borda || (lado != 64 && lado != LADO)) return 0;
    for (i = 0; i < 4; ++i) for (j = 0; j < LADO; ++j)
        if (borda[i][j] >= ALTURA_MUNDO) return 0;
    memcpy(bordaGerador, borda, sizeof(bordaGerador)); ladoBorda = lado;
    return 1;
}
int obtemBordaGerador(unsigned char borda[4][LADO])
{
    if (!ladoBorda || !borda) return 0;
    memcpy(borda, bordaGerador, sizeof(bordaGerador)); return ladoBorda;
}

void defineGeracaoLegada(int ativa)
{
    geracaoLegada = ativa != 0;
}

void defineSementeMundo(unsigned int semente)
{
    sementeMundo = semente;
}

static unsigned int mistura(unsigned int valor)
{
    valor ^= valor >> 16;
    valor *= 0x7feb352du;
    valor ^= valor >> 15;
    valor *= 0x846ca68bu;
    valor ^= valor >> 16;
    return valor;
}

static float ruidoInteiro(int x, int z)
{
    unsigned int chave = sementeMundo;
    chave ^= (unsigned int)x * 374761393u;
    chave ^= (unsigned int)z * 668265263u;
    return (mistura(chave) & 0x00ffffffu) / 16777215.0f;
}

static float ruidoTresDimensoes(int x, int y, int z)
{
    unsigned int chave = sementeMundo;
    chave ^= (unsigned int)x * 374761393u;
    chave ^= (unsigned int)y * 1103515245u;
    chave ^= (unsigned int)z * 668265263u;
    return (mistura(chave) & 0x00ffffffu) / 16777215.0f;
}

/* Ruido de valor: interpolacao bilinear com derivada zero nas bordas. */
static float ruidoSuave(float x, float z)
{
    float fx = floorf(x), fz = floorf(z);
    int ix = (int)fx, iz = (int)fz;
    float tx = x - fx, tz = z - fz;
    float a, b, c, d;
    tx = tx * tx * (3.0f - 2.0f * tx);
    tz = tz * tz * (3.0f - 2.0f * tz);
    a = ruidoInteiro(ix, iz);
    b = ruidoInteiro(ix + 1, iz);
    c = ruidoInteiro(ix, iz + 1);
    d = ruidoInteiro(ix + 1, iz + 1);
    return (a + (b - a) * tx) * (1.0f - tz) +
           (c + (d - c) * tx) * tz;
}

static float ruidoOitavas(float x, float z)
{
    float total = 0.0f, soma = 0.0f, amplitude = 1.0f;
    int i;
    for (i = 0; i < 4; i++) {
        total += amplitude * ruidoSuave(x + i * 31.7f, z + i * 47.3f);
        soma += amplitude;
        x *= 2.0f; z *= 2.0f; amplitude *= 0.5f;
    }
    return total / soma;
}

static float suaviza01(float t)
{
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

/* A mascara de cada celula e interpolada, evitando bordas quadradas. */
static float mascaraRegioes(float x, float z, float limite)
{
    float fx = floorf(x), fz = floorf(z);
    int ix = (int)fx, iz = (int)fz;
    float tx = suaviza01(x - fx), tz = suaviza01(z - fz);
    float a = ruidoInteiro(ix, iz) < limite;
    float b = ruidoInteiro(ix + 1, iz) < limite;
    float c = ruidoInteiro(ix, iz + 1) < limite;
    float d = ruidoInteiro(ix + 1, iz + 1) < limite;
    return (a + (b - a) * tx) * (1.0f - tz) +
           (c + (d - c) * tx) * tz;
}

static int alturaVersao(int x, int z, int versao)
{
    if (!geracaoLegada && x >= 16) {
        /* Um rio continuo, com margens graduais, atravessa a expansao. */
        float centro = 28.0f + 4.0f * sinf((x - 16) * 0.055f);
        float distancia = fabsf(z - centro);
        if (distancia <= 2.5f) return 0;
        if (distancia <= 3.5f) return 1;
        if (distancia <= 4.5f) return 2;
        if (distancia <= 5.5f) return 3;
        /* Uma planicie identificavel logo depois do rio. */
        if (x >= 20 && x < 56 && z >= 37 && z < 56) return 3;
        if (x >= 24 && x < 48 && z >= 2 && z < 15) return 3;
    }
    if (versao < 2 && (x >= 64 || z >= 64) && ruidoInteiro(x / 12, z / 12) < 0.24f)
        return 0; /* lagos de varios blocos na regiao nova */
    if (versao < 2 && (x >= 64 || z >= 64) && ruidoInteiro(x / 16 + 19, z / 16 + 23) < 0.58f)
        return 3; /* planicies amplas para explorar e cavalgar */
    float base, detalhe;
    int altura;
    if (versao == 0 || geracaoLegada) {
        base = 2.0f + ruidoInteiro(x / 4, z / 4) * 3.0f;
        detalhe = ruidoInteiro(x, z) * 1.5f;
    } else {
        base = 2.0f + 4.0f * ruidoOitavas(x * 0.03f, z * 0.03f);
        detalhe = 0.0f;
        if (versao >= 2) {
            float faixa = suaviza01((fmaxf((float)x, (float)z) - 60.0f) / 8.0f);
            float lago = mascaraRegioes(x / 12.0f, z / 12.0f, 0.24f) * faixa;
            float planicie = mascaraRegioes(x / 16.0f + 19.0f, z / 16.0f + 23.0f, 0.58f) * faixa;
            base += (3.0f - base) * planicie;
            base *= 1.0f - lago;
        }
    }
    altura = (int)floorf(base + detalhe);

    if (altura < 0) altura = 0;
    if (altura > 8) altura = 8;
    return altura;
}

int alturaProcedural(int x, int z)
{
    int indice, borda, nova;
    int64_t dx, dz, distancia;
    float t;
    if (versaoAtual <= 2 || !ladoBorda) return alturaVersao(x, z, versaoAtual <= 2 ? versaoAtual : 2);
    dx = x < 0 ? -(int64_t)x : x >= ladoBorda ? (int64_t)x - ladoBorda + 1 : 0;
    dz = z < 0 ? -(int64_t)z : z >= ladoBorda ? (int64_t)z - ladoBorda + 1 : 0;
    distancia = dx > dz ? dx : dz;
    if (!distancia) return alturaVersao(x, z, versaoAtual - 3);
    nova = alturaVersao(x, z, 2);
    if (distancia >= 33) return nova;
    if (dx) {
        indice = z < 0 ? 0 : z >= ladoBorda ? ladoBorda - 1 : z;
        borda = bordaGerador[x < 0 ? 0 : 1][indice];
    } else {
        indice = x < 0 ? 0 : x >= ladoBorda ? ladoBorda - 1 : x;
        borda = bordaGerador[z < 0 ? 2 : 3][indice];
    }
    t = suaviza01((distancia - 1) / 32.0f);
    return (int)floorf(borda + (nova - borda) * t + 0.5f);
}

static int divideCoordenada(int valor, int divisor)
{
    int q = valor / divisor;
    return versaoAtual >= 3 && valor % divisor < 0 ? q - 1 : q;
}

int biomaProcedural(int x, int z)
{
    float valor = ruidoInteiro(divideCoordenada(x, 8), divideCoordenada(z, 8));
    if (!geracaoLegada) {
        if (x >= 24 && x < 48 && z >= 2 && z < 15) return 4;
        if (x >= 20 && x < 56 && z >= 37 && z < 56) return 0;
    }
    if ((x >= 64 || z >= 64) && ruidoInteiro(divideCoordenada(x, 16) + 71, divideCoordenada(z, 16) + 37) > 0.70f)
        return 4; /* bosque de cerejeiras */
    if (valor < 0.22f) return 1; /* deserto */
    if (valor > 0.78f) return 2; /* tundra */
    if (ruidoInteiro(divideCoordenada(x, 3), divideCoordenada(z, 3)) > 0.58f) return 3; /* floresta */
    return 0; /* planície */
}

int cavernaProcedural(int x, int y, int z)
{
    float grande = ruidoTresDimensoes(divideCoordenada(x, 2), divideCoordenada(y, 2), divideCoordenada(z, 2));
    float detalhe = ruidoTresDimensoes(x, y, z);
    return grande > 0.68f && detalhe > 0.42f;
}

int minerioProcedural(int x, int y, int z)
{
    float valor = ruidoTresDimensoes(x * 3, y * 5, z * 3);
    if (y <= 3 && valor > 0.79f) return 21; /* ferro */
    if (y <= 5 && valor > 0.68f) return 20; /* carvão */
    return 0;
}

/* A distribuicao e uma camada visual estavel para todas as versoes de mundo.
   Unsigned permite coordenadas negativas sem overflow indefinido. */
TipoPlanta tipoPlantaProcedural(int x, int z)
{
    unsigned int h = (unsigned int)x * 374761393u ^ (unsigned int)z * 668265263u ^ sementeMundo;
    if (h % 5u != 0) return PLANTA_NENHUMA;
    return (TipoPlanta)(FLOR_VERMELHA + (h >> 8) % 3u);
}

static size_t indiceChunk(int x, int y, int z)
{
    return ((size_t)x * ALTURA_MUNDO + (size_t)y) * CHUNK_LADO + (size_t)z;
}

/* Grava somente o trecho da estrutura pertencente ao chunk atual. */
static void colocaNaGeracao(unsigned char *dados, int baseX, int baseZ,
                           int x, int y, int z, int tipo, int apenasVazio)
{
    int lx = x - baseX, lz = z - baseZ;
    size_t i;
    if (lx < 0 || lx >= CHUNK_LADO || lz < 0 || lz >= CHUNK_LADO ||
        y < 0 || y >= ALTURA_MUNDO) return;
    i = indiceChunk(lx, y, lz);
    if (!apenasVazio || dados[i] == VAZIO) dados[i] = (unsigned char)tipo;
}

int geraChunkProcedural(void *contexto, int chunkX, int chunkZ, unsigned char *dados)
{
    int64_t bx = (int64_t)chunkX * CHUNK_LADO, bz = (int64_t)chunkZ * CHUNK_LADO;
    int baseX, baseZ, lx, lz, y, x, z;
    (void)contexto;
    /* Mantem inteiras as coordenadas usadas pelos hashes e pelo ruido float. */
    if (!dados || bx < -10000000 || bx > 10000000 || bz < -10000000 || bz > 10000000)
        return 0;
    baseX = (int)bx; baseZ = (int)bz;
    memset(dados, VAZIO, CHUNK_BLOCOS);
    for (lx = 0; lx < CHUNK_LADO; lx++) for (lz = 0; lz < CHUNK_LADO; lz++) {
        int h, bioma;
        x = baseX + lx; z = baseZ + lz;
        h = alturaProcedural(x, z); bioma = biomaProcedural(x, z);
        for (y = 0; y <= h || y <= 1; y++) {
            int tipo, minerio = minerioProcedural(x, y, z);
            if (y > 1 && y < h - 1 && cavernaProcedural(x, y, z)) tipo = VAZIO;
            else if (y > h) tipo = AGUA;
            else if (h <= 1 || (bioma == 1 && y >= h - 3)) tipo = AREIA;
            else if (y == h && (h >= 6 || bioma == 2)) tipo = NEVE;
            else if (y == h) tipo = GRAMA;
            else if (minerio) tipo = minerio;
            else if (y >= h - 2) tipo = TERRA;
            else tipo = PEDRA;
            dados[indiceChunk(lx, y, lz)] = (unsigned char)tipo;
        }
    }
    /* Inclui arvores vizinhas para desenhar copas que cruzam fronteiras.
       A ordem global de x/z e igual, qualquer que seja a ordem de geracao. */
    for (x = baseX - 2; x < baseX + CHUNK_LADO + 2; x++)
        for (z = baseZ - 2; z < baseZ + CHUNK_LADO + 2; z++) {
            unsigned int hash = mistura(sementeMundo ^ (unsigned int)x * 374761393u ^
                                        (unsigned int)z * 668265263u ^ 0xa54ff53au);
            int h = alturaProcedural(x, z), bioma = biomaProcedural(x, z);
            int tronco, folha, dx, dz, nivel;
            if (hash % 40u || h <= 1 || h >= 6 || (bioma != 3 && bioma != 4)) continue;
            tronco = bioma == 4 ? TRONCO_CEREJEIRA : TRONCO;
            folha = bioma == 4 ? FOLHA_CEREJEIRA : FOLHA;
            for (nivel = 1; nivel <= 5; nivel++)
                colocaNaGeracao(dados, baseX, baseZ, x, h + nivel, z, tronco, 0);
            for (nivel = 4; nivel <= 6; nivel++)
                for (dx = -2; dx <= 2; dx++) for (dz = -2; dz <= 2; dz++) {
                    if ((nivel <= 5 && dx == 0 && dz == 0) ||
                        (nivel == 6 && (dx < -1 || dx > 1 || dz < -1 || dz > 1))) continue;
                    colocaNaGeracao(dados, baseX, baseZ, x + dx, h + nivel, z + dz, folha, 1);
                }
            colocaNaGeracao(dados, baseX, baseZ, x, h + 7, z, folha, 1);
        }
    return 1;
}
