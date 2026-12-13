/* Testa a entrega de F6/F7 pela janela real do freeglut no Windows. */
#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

static void telaVazia(void) { }
static void teclaEspecialWindows(HWND janela, int tecla)
{
    int i;
    assert(PostMessageW(janela, WM_KEYDOWN, tecla, 1));
    assert(PostMessageW(janela, WM_KEYUP, tecla, 0xC0000001u));
    for (i = 0; i < 20; i++) glutMainLoopEvent();
}
static void teclaComumWindows(HWND janela, int tecla)
{
    int i;
    assert(PostMessageW(janela, WM_CHAR, tecla, 1));
    for (i = 0; i < 20; i++) glutMainLoopEvent();
}
int main(int argc, char **argv)
{
    HWND janela;
    FILE *arquivo;
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(128, 128);
    glutInitWindowPosition(-2000, -2000);
    glutCreateWindow("MCG teste de teclas F6 F7");
    glutHideWindow();
    glutDisplayFunc(telaVazia);
    glutSpecialFunc(especial); glutSpecialUpFunc(especialSolto);
    glutKeyboardFunc(teclado); glutKeyboardUpFunc(tecladoSolto);
    janela = FindWindowW(NULL, L"MCG teste de teclas F6 F7"); assert(janela);
    assert((arquivo = fopen("savegame.dat", "rb")) == NULL);
    estadoJogo = ESTADO_PAUSADO;
    teclaEspecialWindows(janela, VK_F6);
    assert(avisoPersistencia && strstr(avisoPersistencia, "Volte ao jogo"));
    inicializaChunks(); defineVersaoGerador(2); construirMundo();
    iniciaInventario(); iniciaEntidades(); iniciaAnimais();
    assert(iniciaSessaoChunks(4));
    estadoJogo = ESTADO_JOGANDO;
    jogadorX = 12.5f; jogadorY = 6.0f; jogadorZ = 13.5f;
    colocaBloco(VIDRO, -25, 8, -9);
    teclaEspecialWindows(janela, VK_F6);
    assert(avisoPersistencia && strcmp(avisoPersistencia, "Jogo salvo (F6).") == 0);
    arquivo = fopen("savegame.dat", "rb"); assert(arquivo && fclose(arquivo) == 0);
    jogadorX = 30.0f; colocaBloco(VAZIO, -25, 8, -9);
    teclaEspecialWindows(janela, VK_F7);
    assert(avisoPersistencia && strcmp(avisoPersistencia, "Jogo carregado (F7).") == 0);
    assert(jogadorX == 12.5f && blocoNoMundo(-25, 8, -9) == VIDRO);
    jogadorX = 22.5f;
    teclaComumWindows(janela, 'k');
    assert(avisoPersistencia && strcmp(avisoPersistencia, "Jogo salvo (K).") == 0);
    jogadorX = 30.0f; colocaBloco(VAZIO, -25, 8, -9);
    teclaComumWindows(janela, 'l');
    assert(avisoPersistencia && strcmp(avisoPersistencia, "Jogo carregado (L).") == 0);
    assert(jogadorX == 22.5f && blocoNoMundo(-25, 8, -9) == VIDRO);
    puts("save_keyboard_gl_test: OK");
    return 0;
}
