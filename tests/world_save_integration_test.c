static unsigned int relogioAvisoTeste;
#define TEMPO_AVISO_AGORA() relogioAvisoTeste
#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

static int transparentePresente(int x, int y, int z)
{
    int i, n = listaTransparentes(x + 0.5f, y + 0.5f, z + 0.5f, transparentes);
    for (i = 0; i < n; ++i)
        if (transparentes[i].x == x && transparentes[i].y == y && transparentes[i].z == z) return 1;
    return 0;
}

static void verificaCorrupcao(long posicao)
{
    FILE *f = fopen("savegame.dat", "r+b");
    int anterior;
    int origem = posicao < 0 ? SEEK_END : SEEK_SET;
    assert(f && fseek(f, posicao, origem) == 0);
    anterior = fgetc(f); assert(anterior != EOF);
    assert(fseek(f, posicao, origem) == 0 && fputc(anterior ^ 1, f) != EOF);
    assert(fclose(f) == 0);
    assert(!carregaJogo("savegame.dat"));
    assert(!saveNaoEncontrado());
    assert(blocoNoMundo(-700, 9, -700) == PEDRA);
    assert(sementeMundo == 987654u && versaoGerador() == 2);
    f = fopen("savegame.dat", "r+b"); assert(f);
    assert(fseek(f, posicao, origem) == 0 && fputc(anterior, f) != EOF);
    assert(fclose(f) == 0);
}

/* Recria um v11 a partir do corpo v12, sem rodape e com versao historica. */
static void criaV11(void)
{
    FILE *entrada = fopen("savegame.dat", "rb"), *saida;
    long n, i;
    unsigned int versao = 11;
    assert(entrada && fseek(entrada, 0, SEEK_END) == 0);
    n = ftell(entrada); assert(n > 4 && fseek(entrada, 0, SEEK_SET) == 0);
    saida = fopen("save-v11.dat", "wb"); assert(saida);
    for (i = 0; i < n - 4; ++i) { int b = fgetc(entrada); assert(b != EOF && fputc(b, saida) != EOF); }
    assert(fclose(entrada) == 0 && fclose(saida) == 0);
    saida = fopen("save-v11.dat", "r+b"); assert(saida);
    assert(fseek(saida, 8, SEEK_SET) == 0 && fwrite(&versao, sizeof(versao), 1, saida) == 1);
    assert(fclose(saida) == 0);
}

/* Execute em diretorio de teste vazio: F6/F7 usam savegame.dat. */
int main(int argc, char **argv)
{
    FILE *f;
    int gerado, floresX[4] = {0}, floresZ[4] = {0};
    if (argc == 2 && strcmp(argv[1], "verificar") == 0) {
        FILE *esperado, *atual;
        int a, b;
        inicializaChunks();
        estadoJogo = ESTADO_JOGANDO;
        especial(GLUT_KEY_F7, 0, 0);
        assert(avisoPersistencia && strcmp(avisoPersistencia, "Jogo carregado (F7).") == 0);
        assert(jogadorX == -350.5f && jogadorY == 7.0f && jogadorZ == 450.5f && yaw == 73.0f);
        assert(vidaJogador == 13.0f && inventario.slots[0].tipo == VIDRO && inventario.slots[0].quantidade == 17);
        assert(blocoNoMundo(4, 8, 4) == PEDRA && blocoNoMundo(5, 0, 5) == VAZIO);
        esperado = fopen("estado-entidades-esperado.bin", "rb");
        atual = fopen("estado-entidades-atual.bin", "w+b");
        assert(esperado && atual && salvaEstadoEntidades(atual) && salvaEstadoAnimais(atual));
        assert(fflush(atual) == 0 && fseek(atual, 0, SEEK_SET) == 0);
        do { a = fgetc(esperado); b = fgetc(atual); assert(a == b); } while (a != EOF);
        assert(!ferror(esperado) && !ferror(atual));
        assert(fclose(esperado) == 0 && fclose(atual) == 0);
        assert(blocoNoMundo(-350, 8, 450) == VIDRO);
        assert(blocoNoMundo(501, 8, -301) == AGUA);
        assert(sementeMundo == 987654u && versaoGerador() == 2);
        puts("world_save_restart_test: OK");
        return 0;
    }
    assert((f = fopen("savegame.dat", "rb")) == NULL);
    estadoJogo = ESTADO_PAUSADO;
    especial(GLUT_KEY_F6, 0, 0);
    assert(avisoPersistencia && strcmp(avisoPersistencia, "Volte ao jogo para salvar ou carregar.") == 0);
    assert((f = fopen("savegame.dat", "rb")) == NULL);
    estadoJogo = ESTADO_JOGANDO;
    jogadorX = 17.0f;
    especial(GLUT_KEY_F7, 0, 0);
    assert(saveNaoEncontrado() && jogadorX == 17.0f);
    assert(strcmp(avisoPersistencia, "Nenhum save encontrado. Pressione F6 ou K para salvar.") == 0);
    atualizaAvisoPersistencia(4999); assert(avisoPersistencia);
    relogioAvisoTeste = 3000; especial(GLUT_KEY_F7, 0, 0);
    atualizaAvisoPersistencia(5000); assert(avisoPersistencia);
    atualizaAvisoPersistencia(7999); assert(avisoPersistencia);
    atualizaAvisoPersistencia(8000); assert(!avisoPersistencia);
    inicializaChunks();
    defineSementeMundo(987654u); defineVersaoGerador(2);
    construirMundo();
    iniciaEntidades(); iniciaAnimais(); criaDrop(PEDRA, 7.0f, 5.0f, 8.0f);
    assert(iniciaSessaoChunks(1));
    /* Flores externas derivam dos blocos reais, sem mudar a versao ou o save. */
    {
        int x, z, achou[4] = {0}, chao;
        for (x = -192; x < -128; x++) for (z = -64; z < 0; z++) {
            TipoPlanta tipo = tipoPlantaProcedural(x, z);
            if (tipo == PLANTA_NENHUMA || achou[tipo]) continue;
            chao = alturaDoTerreno(x, z);
            if (chao + 1 >= ALTURA_MUNDO) continue;
            colocaBloco(GRAMA, x, chao, z);
            colocaBloco(VAZIO, x, chao + 1, z);
            assert(plantaDecorativaEm(x, z, NULL) == tipo);
            colocaBloco(PEDRA, x, chao + 1, z);
            assert(plantaDecorativaEm(x, z, NULL) == PLANTA_NENHUMA);
            colocaBloco(VAZIO, x, chao + 1, z);
            assert(plantaDecorativaEm(x, z, NULL) == tipo);
            floresX[tipo] = x; floresZ[tipo] = z;
            achou[tipo] = 1;
        }
        assert(achou[FLOR_VERMELHA] && achou[FLOR_LILAS] && achou[FLOR_AMARELA]);
        assert(liberaChunksDistantes(0, 0, 1));
        for (x = FLOR_VERMELHA; x <= FLOR_AMARELA; x++)
            assert(plantaDecorativaEm(floresX[x], floresZ[x], NULL) == x);
    }
    colocaBloco(PEDRA, floresX[FLOR_LILAS], alturaDoTerreno(floresX[FLOR_LILAS], floresZ[FLOR_LILAS]) + 1, floresZ[FLOR_LILAS]);
    assert(plantaDecorativaEm(floresX[FLOR_LILAS], floresZ[FLOR_LILAS], NULL) == PLANTA_NENHUMA);
    gerado = blocoNoMundo(-350, 3, 450);
    colocaBloco(VIDRO, -350, 8, 450);
    colocaBloco(AGUA, 501, 8, -301);
    assert(transparentePresente(-350, 8, 450));
    assert(transparentePresente(501, 8, -301));
    colocaBloco(PEDRA, 4, 8, 4); colocaBloco(VAZIO, 5, 0, 5);
    inventario.slots[0].tipo = VIDRO; inventario.slots[0].quantidade = 17;
    inventario.slots[0].durabilidade = 0; sincronizaHotbar();
    jogadorX = -350.5f; jogadorY = 7.0f; jogadorZ = 450.5f; yaw = 73.0f; vidaJogador = 13.0f;
    estadoJogo = ESTADO_JOGANDO;
    relogioAvisoTeste = 7000;
    especial(GLUT_KEY_F6, 0, 0);
    assert(strcmp(avisoPersistencia, "Jogo salvo (F6).") == 0);
    atualizaAvisoPersistencia(11999); assert(avisoPersistencia);
    atualizaAvisoPersistencia(12000); assert(!avisoPersistencia);
    f = fopen("savegame.dat", "rb"); assert(f); fclose(f);
    if (argc == 2 && strcmp(argv[1], "criar") == 0) {
        f = fopen("estado-entidades-esperado.bin", "wb");
        assert(f && salvaEstadoEntidades(f) && salvaEstadoAnimais(f) && fclose(f) == 0);
        return 0;
    }
    colocaBloco(VAZIO, -350, 8, 450);
    colocaBloco(VAZIO, 501, 8, -301);
    assert(!transparentePresente(-350, 8, 450));
    assert(!transparentePresente(501, 8, -301));
    colocaBloco(VAZIO, 4, 8, 4);
    jogadorX = 10;
    relogioAvisoTeste = 15000;
    especial(GLUT_KEY_F7, 0, 0);
    atualizaAvisoPersistencia(19999); assert(avisoPersistencia);
    assert(blocoNoMundo(-350, 8, 450) == VIDRO);
    assert(blocoNoMundo(501, 8, -301) == AGUA);
    assert(transparentePresente(-350, 8, 450));
    assert(transparentePresente(501, 8, -301));
    assert(blocoNoMundo(4, 8, 4) == PEDRA);
    assert(blocoNoMundo(-350, 3, 450) == gerado);
    assert(jogadorX == -350.5f && jogadorZ == 450.5f);
    assert(!saveNaoEncontrado() && strcmp(avisoPersistencia, "Jogo carregado (F7).") == 0);
    atualizaAvisoPersistencia(20000); assert(!avisoPersistencia);
    assert(sementeMundo == 987654u && versaoGerador() == 2);
    assert(plantaDecorativaEm(floresX[FLOR_LILAS], floresZ[FLOR_LILAS], NULL) == PLANTA_NENHUMA);
    assert(blocoNoMundo(floresX[FLOR_LILAS], alturaDoTerreno(floresX[FLOR_LILAS], floresZ[FLOR_LILAS]) + 1, floresZ[FLOR_LILAS]) == PEDRA);
    colocaBloco(VAZIO, floresX[FLOR_LILAS], alturaDoTerreno(floresX[FLOR_LILAS], floresZ[FLOR_LILAS]) + 1, floresZ[FLOR_LILAS]);
    { int t; for (t = FLOR_VERMELHA; t <= FLOR_AMARELA; t++)
        assert(plantaDecorativaEm(floresX[t], floresZ[t], NULL) == t); }
    /* A segunda gravacao deve incluir alteracoes carregadas e novas. */
    colocaBloco(TOCHA, -700, 9, -700);
    especial(GLUT_KEY_F6, 0, 0);
    colocaBloco(VAZIO, -700, 9, -700);
    especial(GLUT_KEY_F7, 0, 0);
    assert(blocoNoMundo(-700, 9, -700) == TOCHA);
    assert(blocoNoMundo(-350, 8, 450) == VIDRO);
    criaV11();
    assert(carregaJogo("save-v11.dat"));
    assert(blocoNoMundo(-700, 9, -700) == TOCHA);
    f = fopen("save-v11.dat.v11.bak", "rb"); assert(f && fclose(f) == 0);
    assert(remove("save-v11.dat") == 0 && remove("save-v11.dat.v11.bak") == 0);
    colocaBloco(PEDRA, -700, 9, -700);
    verificaCorrupcao(32);       /* cabecalho */
    verificaCorrupcao(1024);     /* blocos da matriz historica */
    verificaCorrupcao(-1);       /* rodape */
    f = fopen("savegame.dat.tmp", "wb"); assert(f && fclose(f) == 0);
    relogioAvisoTeste = 30000;
    especial(GLUT_KEY_F6, 0, 0);
    assert(avisoPersistencia && strstr(avisoPersistencia, "arquivo temporario ja existe"));
    { FILE *intacto = fopen("savegame.dat.tmp", "rb"); assert(intacto && fclose(intacto) == 0); }
    atualizaAvisoPersistencia(34999); assert(avisoPersistencia);
    atualizaAvisoPersistencia(35000); assert(!avisoPersistencia);
    assert(remove("savegame.dat.tmp") == 0);
    f = fopen("savegame.dat.bak", "rb"); assert(!f && errno == ENOENT);
    f = fopen("savegame.dat.bak", "wb"); assert(f && fwrite("ANTERIOR", 1, 8, f) == 8 && fclose(f) == 0);
    relogioAvisoTeste = 36000; especial(GLUT_KEY_F6, 0, 0);
    assert(avisoPersistencia && strstr(avisoPersistencia, "backup anterior ainda existe"));
    { char dados[8]; f = fopen("savegame.dat.bak", "rb");
      assert(f && fread(dados, 1, 8, f) == 8 && fclose(f) == 0 && memcmp(dados, "ANTERIOR", 8) == 0); }
    assert(remove("savegame.dat.bak") == 0);
    assert(carregaJogo("savegame.dat"));
    assert(blocoNoMundo(-700, 9, -700) == TOCHA);
    colocaBloco(PEDRA, -700, 9, -700);
    f = fopen("savegame.dat", "r+b"); assert(f);
    assert(fseek(f, -1, SEEK_END) == 0);
    { int byte = fgetc(f); assert(byte != EOF); assert(fseek(f, -1, SEEK_END) == 0); assert(fputc(byte ^ 1, f) != EOF); }
    assert(fclose(f) == 0);
    /* Nomes UTF-8 exercitam criacao, segunda gravacao, leitura e limpeza. */
    {
        const char *unicode = "save-\xC3\xA1rvore.dat";
        FILE *ausente;
#ifdef _WIN32
        ausente = _wfopen(L"save-\u00e1rvore.dat", L"rb");
#else
        ausente = fopen(unicode, "rb");
#endif
        assert(!ausente && errno == ENOENT);
        assert(salvaJogo(unicode) && salvaJogo(unicode));
        assert(carregaJogo(unicode));
#ifdef _WIN32
        assert(_wremove(L"save-\u00e1rvore.dat") == 0);
#else
        assert(remove(unicode) == 0);
#endif
    }
    relogioAvisoTeste = 40000;
    especial(GLUT_KEY_F7, 0, 0);
    assert(avisoPersistencia && strstr(avisoPersistencia, "Falha ao carregar"));
    atualizaAvisoPersistencia(44999); assert(avisoPersistencia);
    atualizaAvisoPersistencia(45000); assert(!avisoPersistencia);
    assert(blocoNoMundo(-700, 9, -700) == PEDRA);
    assert(sementeMundo == 987654u && versaoGerador() == 2);
    assert(remove("savegame.dat") == 0);
    puts("world_save_integration_test: OK");
    return 0;
}
