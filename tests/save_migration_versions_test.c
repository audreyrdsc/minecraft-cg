#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

/* Execute em diretorio de teste vazio. Fixtures sinteticos no layout nativo
   exercitam v5-v11, mas nao substituem saves historicos reais. */
typedef struct {
    char assinatura[8];
    unsigned int versao, seed;
    float x, y, z, yaw, pitch, vida, fome, saturacao, tempo, regeneracao;
    int item, chuva;
} CabecalhoFixture;

static unsigned char *estadoSalvo(size_t *tamanho, int animais)
{
    FILE *f = fopen("estado-entidades-teste.tmp", "rb");
    unsigned char *dados;
    assert(!f); /* Nao sobrescrever dados anteriores. */
    f = fopen("estado-entidades-teste.tmp", "w+b");
    assert(f && (animais ? salvaEstadoAnimais(f) : salvaEstadoEntidades(f)));
    *tamanho = animais ? tamanhoEstadoAnimais() : tamanhoEstadoEntidades();
    dados = malloc(*tamanho); assert(dados && fseek(f, 0, SEEK_SET) == 0);
    assert(fread(dados, 1, *tamanho, f) == *tamanho && fclose(f) == 0);
    assert(remove("estado-entidades-teste.tmp") == 0);
    return dados;
}

static void criaFixture(const unsigned char *base, size_t tamanho, unsigned versao, const char *nome)
{
    const size_t cab = sizeof(CabecalhoFixture), mundoBytes = (size_t)LADO * ALTURA_MUNDO * LADO;
    const size_t entidades = tamanhoEstadoEntidades(), animais = tamanhoEstadoAnimais();
    const size_t depoisMundo = cab + mundoBytes;
    FILE *f = fopen(nome, "rb");
    CabecalhoFixture h;
    int x, y;
    assert(!f); /* Os nomes de fixture pertencem somente a este teste. */
    f = fopen(nome, "wb");
    assert(f && tamanho > depoisMundo + sizeof(Inventory) + entidades + animais + 16);
    memcpy(&h, base, cab); h.versao = versao;
    assert(fwrite(&h, cab, 1, f) == 1);
    if (versao == 5) {
        for (x = 0; x < 64; ++x) for (y = 0; y < ALTURA_MUNDO; ++y)
            assert(fwrite(base + cab + ((size_t)x * ALTURA_MUNDO + y) * LADO, 1, 64, f) == 64);
    } else assert(fwrite(base + cab, 1, mundoBytes, f) == mundoBytes);
    {
        size_t corpo = sizeof(Inventory) + entidades + (versao >= 6 ? animais : 0) + (versao >= 8 ? 16 : 0);
        if (versao == 11) corpo = tamanho - 4 - depoisMundo;
        assert(fwrite(base + depoisMundo, 1, corpo, f) == corpo);
    }
    assert(fclose(f) == 0);
}

int main(int argc, char **argv)
{
    unsigned char *base, *esperado, *animaisEsperados, *atual;
    size_t tamanhoEstado, tamanhoAnimais, n;
    long tamanho;
    Inventory inventarioEsperado;
    FILE *f;
    unsigned v;
    if (argc == 2 && strcmp(argv[1], "verificar") == 0) {
        unsigned char borda[4][LADO];
        inicializaChunks();
        assert(carregaJogo("restart-migrado.dat"));
        assert(sementeMundo == 123456u && versaoGerador() == 3);
        assert(obtemBordaGerador(borda) == LADO && alturaProcedural(-1, 5) == borda[0][5]);
        assert(blocoNoMundo(4, 7, 4) == VIDRO && blocoNoMundo(-500, 8, -500) == TOCHA);
        assert(remove("restart-migrado.dat") == 0);
        puts("save_migration_restart_test: OK"); return 0;
    }
    inicializaChunks(); defineSementeMundo(123456); defineVersaoGerador(2);
    construirMundo(); iniciaEntidades(); iniciaAnimais();
    criaDrop(PEDRA, 7.0f, 5.0f, 8.0f);
    colocaBloco(VIDRO, 4, 7, 4); colocaBloco(VAZIO, 5, 0, 5);
    jogadorX = 8.5f; jogadorY = 8.0f; jogadorZ = 9.5f;
    inventarioEsperado = inventario;
    esperado = estadoSalvo(&tamanhoEstado, 0);
    animaisEsperados = estadoSalvo(&tamanhoAnimais, 1);
    assert(iniciaSessaoChunks(8) && salvaJogo("base.dat"));
    f = fopen("base.dat", "rb"); assert(f && fseek(f, 0, SEEK_END) == 0);
    tamanho = ftell(f); assert(tamanho > 0 && fseek(f, 0, SEEK_SET) == 0);
    base = malloc((size_t)tamanho); assert(base);
    assert(fread(base, 1, (size_t)tamanho, f) == (size_t)tamanho && fclose(f) == 0);
    for (v = 5; v <= 11; ++v) {
        char nome[32], backup[48];
        snprintf(nome, sizeof(nome), "fixture-v%u.dat", v);
        snprintf(backup, sizeof(backup), "%s.v%u.bak", nome, v);
        criaFixture(base, (size_t)tamanho, v, nome);
        if (v == 10) {
            f = fopen(backup, "wb"); assert(f);
            assert(fwrite("anterior", 1, 8, f) == 8 && fclose(f) == 0);
        }
        colocaBloco(PEDRA, 4, 7, 4); jogadorX = 40;
        iniciaEntidades();
        assert(carregaJogo(nome));
        {
            int x, y, limite = v == 5 ? 64 : LADO;
            for (x = 0; x < limite; ++x) for (y = 0; y < ALTURA_MUNDO; ++y)
                assert(memcmp(mundo[x][y], base + sizeof(CabecalhoFixture) +
                              ((size_t)x * ALTURA_MUNDO + y) * LADO, (size_t)limite) == 0);
        }
        assert(blocoNoMundo(4, 7, 4) == VIDRO && blocoNoMundo(5, 0, 5) == VAZIO);
        assert(jogadorX == 8.5f && jogadorY == 8.0f && jogadorZ == 9.5f);
        if (v < 11) {
            unsigned char borda[4][LADO], bordaDepois[4][LADO];
            int lado = obtemBordaGerador(borda);
            int altura = alturaProcedural(-1, 5);
            assert(lado == (v == 5 ? 64 : LADO));
            assert(versaoGerador() == (v < 9 ? 3 : v == 9 ? 4 : 5));
            assert(altura == borda[0][5]);
            assert(alturaProcedural(lado, 5) == borda[1][5]);
            assert(alturaProcedural(5, -1) == borda[2][5]);
            assert(alturaProcedural(5, lado) == borda[3][5]);
            colocaBloco(PEDRA, 0, 15, 5);
            assert(alturaProcedural(-1, 5) == altura);
            assert(salvaJogo("migrado.dat") && carregaJogo("migrado.dat"));
            assert(obtemBordaGerador(bordaDepois) == lado && memcmp(borda, bordaDepois, sizeof(borda)) == 0);
            assert(alturaProcedural(-1, 5) == altura && blocoNoMundo(0, 15, 5) == PEDRA);
            assert(remove("migrado.dat") == 0);
        } else assert(versaoGerador() == 2);
        assert(memcmp(&inventario, &inventarioEsperado, sizeof(inventario)) == 0);
        atual = estadoSalvo(&n, 0);
        assert(n == tamanhoEstado && memcmp(atual, esperado, n) == 0);
        free(atual);
        if (v >= 6) {
            atual = estadoSalvo(&n, 1);
            assert(n == tamanhoAnimais && memcmp(atual, animaisEsperados, n) == 0);
            free(atual);
        }
        if (v == 10) {
            char anterior[8], numerado[48];
            f = fopen(backup, "rb"); assert(f);
            assert(fread(anterior, 1, sizeof(anterior), f) == sizeof(anterior) && fclose(f) == 0);
            assert(memcmp(anterior, "anterior", 8) == 0);
            snprintf(numerado, sizeof(numerado), "%s.v%u.1.bak", nome, v);
            assert(remove(numerado) == 0);
        }
        assert(remove(nome) == 0 && remove(backup) == 0);
    }
    if (argc == 2 && strcmp(argv[1], "criar") == 0) {
        criaFixture(base, (size_t)tamanho, 8, "restart-v8.dat");
        assert(carregaJogo("restart-v8.dat") && versaoGerador() == 3);
        colocaBloco(TOCHA, -500, 8, -500);
        assert(liberaChunksDistantes(100, 100, 1));
        assert(blocoNoMundo(-500, 8, -500) == TOCHA);
        assert(salvaJogo("restart-migrado.dat"));
        assert(remove("restart-v8.dat") == 0 && remove("restart-v8.dat.v8.bak") == 0);
    }
    free(base); free(esperado); free(animaisEsperados);
    assert(remove("base.dat") == 0);
    puts("save_migration_versions_test: OK");
    return 0;
}
