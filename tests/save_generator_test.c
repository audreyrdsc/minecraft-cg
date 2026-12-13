#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../include/blocks.h"
#include "../include/save.h"
#include "../include/world.h"
#include "../include/worldgen.h"

/* Layout historico do cabecalho, para conferir a ordem binaria dos blocos. */
typedef struct {
    char assinatura[8];
    unsigned int versao, seed;
    float jogadorX, jogadorY, jogadorZ, yaw, pitch;
    float vida, fome, saturacao, tempo, tempoRegeneracao;
    int itemSelecionado, chuva;
} CabecalhoHistorico;

int main(int argc, char **argv)
{
    int versao, altura;
    assert(argc == 2);
    for (versao = 0; versao <= 2; versao++) {
        defineSementeMundo(12345u);
        defineVersaoGerador(versao);
        altura = alturaProcedural(18, 12);
        colocaBloco(VIDRO, 4, 4, 4);
        colocaBloco(PEDRA, 1, 3, 100);
        colocaBloco(AGUA, 100, 3, 1);
        assert(salvaJogo(argv[1]));
        {
            FILE *arquivo = fopen(argv[1], "rb");
            unsigned int versaoSalva = 0;
            assert(arquivo && fseek(arquivo, 8, SEEK_SET) == 0);
            assert(fread(&versaoSalva, sizeof(versaoSalva), 1, arquivo) == 1);
            assert(versaoSalva == (unsigned int)(8 + versao));
            assert(fseek(arquivo, (long)sizeof(CabecalhoHistorico) +
                         ((1 * ALTURA_MUNDO + 3) * LADO + 100), SEEK_SET) == 0);
            assert(fgetc(arquivo) == PEDRA);
            assert(fseek(arquivo, (long)sizeof(CabecalhoHistorico) +
                         ((100 * ALTURA_MUNDO + 3) * LADO + 1), SEEK_SET) == 0);
            assert(fgetc(arquivo) == AGUA);
            fclose(arquivo);
        }
        colocaBloco(VAZIO, 4, 4, 4);
        colocaBloco(VAZIO, 1, 3, 100);
        colocaBloco(VAZIO, 100, 3, 1);
        defineSementeMundo(7u);
        defineVersaoGerador((versao + 1) % 3);
        assert(carregaJogo(argv[1]));
        assert(versaoGerador() == versao && sementeMundo == 12345u);
        assert(alturaProcedural(18, 12) == altura);
        assert(blocoNoMundo(4, 4, 4) == VIDRO);
        assert(blocoNoMundo(1, 3, 100) == PEDRA);
        assert(blocoNoMundo(100, 3, 1) == AGUA);
    }
    {
        static unsigned char copia[LADO][ALTURA_MUNDO][LADO];
        char backup[512];
        unsigned int antiga = 6;
        FILE *arquivo;
        defineVersaoGerador(0);
        colocaBloco(VAZIO, 70, 0, 70);
        memcpy(copia, mundo, sizeof(copia));
        assert(salvaJogo(argv[1]));
        arquivo = fopen(argv[1], "r+b"); assert(arquivo);
        assert(fseek(arquivo, 8, SEEK_SET) == 0);
        assert(fwrite(&antiga, sizeof(antiga), 1, arquivo) == 1);
        assert(fclose(arquivo) == 0);
        colocaBloco(PEDRA, 70, 0, 70);
        assert(carregaJogo(argv[1]));
        assert(memcmp(copia, mundo, sizeof(copia)) == 0);
        assert(snprintf(backup, sizeof(backup), "%s.v6.bak", argv[1]) < (int)sizeof(backup));
        assert(remove(backup) == 0);
    }
    assert(remove(argv[1]) == 0);
    puts("save_generator_test: OK");
    return 0;
}
