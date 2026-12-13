/* Verifica o painel de objetivo com contexto OpenGL real. */
#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

int main(int argc, char **argv)
{
    const int tamanhos[][2] = {{1024, 768}, {640, 480}, {240, 320}, {180, 320}};
    int i, j;
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(1024, 768);
    glutInitWindowPosition(-2000, -2000);
    glutCreateWindow("Teste da HUD de objetivo");
    glutHideWindow();
#ifndef __APPLE__
    assert(glewInit() == GLEW_OK);
#endif
    while (glGetError() != GL_NO_ERROR) { }
    assert(minutosDoMundo(0.0f) == 0);
    assert(minutosDoMundo(0.25f) == 6 * 60);
    assert(minutosDoMundo(0.5f) == 12 * 60);
    assert(minutosDoMundo(0.75f) == 18 * 60);
    assert(minutosDoMundo(0.9999f) == 23 * 60 + 59);
    assert(minutosDoMundo(1.0f) == 0);
    assert(minutosDoMundo(8.14f / 24.0f) == 8 * 60 + 8);
    for (i = 0; i < 4; i++) {
        LayoutHudSuperior layout;
        larguraJanela = tamanhos[i][0]; alturaJanela = tamanhos[i][1];
        layout = calculaLayoutHudSuperior(larguraJanela, alturaJanela);
        assert(layout.rosaX >= 0 && layout.rosaX + layout.rosaLado <= larguraJanela);
        assert(layout.rosaTopo <= alturaJanela && layout.rosaTopo - layout.rosaLado >= 0);
        if (layout.rosaTopo == layout.objetivoTopo)
            assert(layout.rosaX + layout.rosaLado <= layout.objetivoX);
        else assert(layout.rosaTopo <= layout.objetivoTopo - layout.objetivoAltura);
        glViewport(0, 0, larguraJanela, alturaJanela);
        glClearColor(0.20f, 0.25f, 0.30f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        for (j = 0; j < 3; j++) progressoCombate[j] = i + j;
        iniciaInterface();
        desenhaInformacoes();
        glEnable(GL_BLEND); glEnable(GL_TEXTURE_2D); glLineWidth(2.0f);
        desenhaRosaDosVentos(&layout);
        { GLfloat larguraLinha; glGetFloatv(GL_LINE_WIDTH, &larguraLinha);
          assert(glIsEnabled(GL_BLEND) && glIsEnabled(GL_TEXTURE_2D) && larguraLinha == 2.0f); }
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
    /* Exercita o caminho real de atualizacao: andar para tras, parar e montar. */
    {
        float rx, ry, cavaloX, cavaloZ;
        int x, z;
        inicializaChunks();
        memset(mundo, 0, sizeof(mundo));
        for (x = 0; x < LADO; x++) for (z = 0; z < LADO; z++) mundo[x][2][z] = GRAMA;
        jogadorX = 10.5f; jogadorY = 3.0f; jogadorZ = 10.5f;
        iniciaEntidades(); iniciaAnimais();
        estadoJogo = ESTADO_JOGANDO; yaw = 0.0f;
        memset(teclas, 0, sizeof(teclas)); memset(especiais, 0, sizeof(especiais));
        teclas['s'] = 1; ultimoTempo = glutGet(GLUT_ELAPSED_TIME) - 50;
        atualiza();
        direcaoRosa(deslocamentoRosaX, deslocamentoRosaZ, yaw, &rx, &ry);
        assert(fabsf(rx) < 0.001f && ry < -0.999f);
        teclas['s'] = 0; yaw = 90.0f; ultimoTempo = glutGet(GLUT_ELAPSED_TIME) - 50;
        atualiza();
        direcaoRosa(deslocamentoRosaX, deslocamentoRosaZ, yaw, &rx, &ry);
        assert(rx > 0.999f && fabsf(ry) < 0.001f);
        assert(posicaoAnimalMapa(ANIMAL_CAVALO, &cavaloX, &cavaloZ));
        jogadorX = cavaloX; jogadorZ = cavaloZ; jogadorY = 3.0f;
        assert(alternaMontaria() && jogadorMontado());
        teclas['w'] = 1; ultimoTempo = glutGet(GLUT_ELAPSED_TIME) - 50;
        atualiza();
        direcaoRosa(deslocamentoRosaX, deslocamentoRosaZ, yaw, &rx, &ry);
        assert(rx > 0.999f && fabsf(ry) < 0.001f);
        teclas['w'] = 0; cancelaMontaria();
    }
    puts("objective_hud_test: OK"); return 0;
}
