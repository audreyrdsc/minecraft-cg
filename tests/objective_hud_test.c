/* Verifica o painel de objetivo com contexto OpenGL real. */
#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

int main(int argc, char **argv)
{
    const int tamanhos[][2] = {{1024, 768}, {640, 480}, {240, 320}};
    int i, j;
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(1024, 768);
    glutInitWindowPosition(-2000, -2000);
    glutCreateWindow("Teste da HUD de objetivo");
    glutHideWindow();
    assert(glewInit() == GLEW_OK);
    while (glGetError() != GL_NO_ERROR) { }
    assert(minutosDoMundo(0.0f) == 0);
    assert(minutosDoMundo(0.25f) == 6 * 60);
    assert(minutosDoMundo(0.5f) == 12 * 60);
    assert(minutosDoMundo(0.75f) == 18 * 60);
    assert(minutosDoMundo(0.9999f) == 23 * 60 + 59);
    assert(minutosDoMundo(1.0f) == 0);
    assert(minutosDoMundo(8.14f / 24.0f) == 8 * 60 + 8);
    for (i = 0; i < 3; i++) {
        larguraJanela = tamanhos[i][0]; alturaJanela = tamanhos[i][1];
        glViewport(0, 0, larguraJanela, alturaJanela);
        glClearColor(0.20f, 0.25f, 0.30f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        for (j = 0; j < 3; j++) progressoCombate[j] = i + j;
        iniciaInterface();
        desenhaInformacoes();
        terminaInterface();
        glFinish();
        assert(glGetError() == GL_NO_ERROR);
        for (j = 0; j < 3; j++) assert(progressoCombate[j] == i + j);
        if (i == 1 || i == 2) {
            unsigned char *pixels = malloc((size_t)larguraJanela * alturaJanela * 3);
            FILE *f;
            assert(pixels);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, larguraJanela, alturaJanela, GL_RGB, GL_UNSIGNED_BYTE, pixels);
            f = fopen(i == 1 ? "objective-hud-test.ppm" : "objective-hud-small.ppm", "wb");
            assert(f);
            fprintf(f, "P6\n%d %d\n255\n", larguraJanela, alturaJanela);
            for (j = alturaJanela - 1; j >= 0; j--)
                assert(fwrite(pixels + (size_t)j * larguraJanela * 3, 3, larguraJanela, f) == (size_t)larguraJanela);
            fclose(f); free(pixels);
        }
    }
    puts("objective_hud_test: OK"); return 0;
}
