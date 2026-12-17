/* Verifica os controles da tela de morte com uma janela GLUT real. */
#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

int main(int argc, char **argv)
{
    float x0, y0, x1, y1;
    int i;
    int testeSaida = argc > 1 && strcmp(argv[1], "--test-exit") == 0;
    const char *acentuado = "Você";
    const int tamanhos[][2] = {{1024, 768}, {640, 480}, {1600, 1080}, {240, 320}};
    if (testeSaida) argc = 1;
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(640, 480);
    glutInitWindowPosition(-2000, -2000);
    glutCreateWindow("Teste da tela de morte");
    glutHideWindow();
#ifndef __APPLE__
    assert(glewInit() == GLEW_OK);
#endif
    estadoJogo = ESTADO_JOGANDO;
    progressoCombate[0] = 2;
    teclas['w'] = 1;
    entraTelaMorte();
    assert(estadoJogo == ESTADO_MORTE && !cursorCapturado && !teclas['w']);
    assert(numeroBotoesTela() == 2 && botaoSelecionado == 0);
    assert(proximoCaractere(&acentuado) == 'V');
    assert(proximoCaractere(&acentuado) == 'o');
    assert(proximoCaractere(&acentuado) == 'c');
    assert(proximoCaractere(&acentuado) == 0xea);
    if (testeSaida) {
        larguraJanela = 640; alturaJanela = 480;
        limitesBotao(1, &x0, &y0, &x1, &y1);
        cliqueMouse(GLUT_LEFT_BUTTON, GLUT_DOWN, (int)((x0+x1)/2), alturaJanela-(int)((y0+y1)/2));
        return 99;
    }
    for (i = 0; i < 3; i++) {
        larguraJanela = tamanhos[i][0]; alturaJanela = tamanhos[i][1];
        limitesBotao(0, &x0, &y0, &x1, &y1);
        assert(x0 >= 0 && x1 <= larguraJanela && y0 >= 0 && y1 <= alturaJanela);
        assert(pontoNoBotao((int)((x0+x1)/2), alturaJanela-(int)((y0+y1)/2), 0));
        limitesBotao(1, &x0, &y0, &x1, &y1);
        assert(x0 >= 0 && x1 <= larguraJanela && y0 >= 0 && y1 <= alturaJanela);
        movimentoInterface((int)((x0+x1)/2), alturaJanela-(int)((y0+y1)/2));
        assert(botaoSelecionado == 1);
    }
    teclado(9, 0, 0);
    assert(botaoSelecionado == 0);
    limitesBotao(0, &x0, &y0, &x1, &y1);
    vidaJogador = 0;
    cliqueMouse(GLUT_LEFT_BUTTON, GLUT_DOWN, (int)((x0+x1)/2), alturaJanela-(int)((y0+y1)/2));
    assert(estadoJogo == ESTADO_JOGANDO && cursorCapturado && vidaJogador > 0);
    assert(progressoCombate[0] == 2);
    entraTelaMorte();
    teclado(13, 0, 0);
    assert(estadoJogo == ESTADO_JOGANDO && cursorCapturado);
    for (i = 0; i < 4; i++) {
        larguraJanela = tamanhos[i][0]; alturaJanela = tamanhos[i][1];
        estadoJogo = ESTADO_JOGANDO;
        capturaCursor(); vitoriaConfirmada = 0;
        entraTelaVitoria();
        assert(estadoJogo == ESTADO_VITORIA && !cursorCapturado && botaoSelecionado == -1);
        limitesBotao(0, &x0, &y0, &x1, &y1);
        assert(x0 >= 0 && x1 <= larguraJanela && y0 >= 0 && y1 <= alturaJanela);
        movimentoInterface((int)((x0+x1)/2), alturaJanela-(int)((y0+y1)/2));
        assert(botaoSelecionado == 0);
        movimentoInterface(0, 0);
        assert(botaoSelecionado == -1);
        cliqueMouse(GLUT_LEFT_BUTTON, GLUT_DOWN, 0, 0);
        assert(estadoJogo == ESTADO_VITORIA && !vitoriaConfirmada);
        iniciaInterface();
        desenhaInterface();
        terminaInterface();
        assert(glGetError() == GL_NO_ERROR);
        cliqueMouse(GLUT_RIGHT_BUTTON, GLUT_DOWN, (int)((x0+x1)/2), alturaJanela-(int)((y0+y1)/2));
        assert(estadoJogo == ESTADO_VITORIA);
        cliqueMouse(GLUT_LEFT_BUTTON, GLUT_DOWN, (int)((x0+x1)/2), alturaJanela-(int)((y0+y1)/2));
        assert(estadoJogo == ESTADO_JOGANDO && vitoriaConfirmada && cursorCapturado);
    }
    estadoJogo = ESTADO_VITORIA;
    vitoriaConfirmada = 0;
    teclado(13, 0, 0);
    assert(estadoJogo == ESTADO_JOGANDO && vitoriaConfirmada && cursorCapturado);
    estadoJogo = ESTADO_VITORIA; vitoriaConfirmada = 0;
    teclado(' ', 0, 0);
    assert(estadoJogo == ESTADO_JOGANDO && vitoriaConfirmada && cursorCapturado);
    puts("death_screen_test: OK");
    return 0;
}
