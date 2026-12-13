#include "../src/effects.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

float jogadorX, jogadorY, jogadorZ;
static int bioma;
int biomaProcedural(int x, int z) { (void)x; (void)z; return bioma; }

static void confereEstado(void)
{
    GLboolean mascara;
    GLfloat ponto, cor[4];
    assert(glIsEnabled(GL_TEXTURE_2D) && glIsEnabled(GL_LIGHTING) && glIsEnabled(GL_CULL_FACE));
    assert(glIsEnabled(GL_BLEND));
    glGetBooleanv(GL_DEPTH_WRITEMASK, &mascara); assert(!mascara);
    glGetFloatv(GL_POINT_SIZE, &ponto); assert(ponto == 5.0f);
    glGetFloatv(GL_CURRENT_COLOR, cor);
    assert(fabsf(cor[0] - 0.2f) < 0.001f && fabsf(cor[1] - 0.4f) < 0.001f);
    assert(glGetError() == GL_NO_ERROR);
}

int main(int argc, char **argv)
{
    int i, y;
    int tipos[] = {GRAMA, PEDRA, AREIA, NEVE, FOLHA_CEREJEIRA, VIDRO, VAZIO};
    unsigned char pixels[400 * 200 * 3];
    FILE *f;
    glutInit(&argc, argv); glutInitDisplayMode(GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(400, 200); glutInitWindowPosition(-2000, -2000);
    glutCreateWindow("Teste efeitos");
#ifndef __APPLE__
    assert(glewInit() == GLEW_OK);
#endif
    glViewport(0, 0, 400, 200);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(-2, 2, -1, 1, -2, 2);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    iniciaEfeitos();
    for (i = 0; i < 7; ++i) {
        int j;
        emiteParticulasBloco(-1.5f + i * 0.5f, 0.0f, 0.0f, tipos[i]);
        for (j = i * 8; j < i * 8 + 8; ++j) {
            particulas[j].x += ((j % 4) - 1.5f) * 0.08f;
            particulas[j].y += ((j % 2) - 0.5f) * 0.15f;
        }
    }
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING); glEnable(GL_CULL_FACE); glEnable(GL_BLEND);
    glDepthMask(GL_FALSE); glPointSize(5); glColor4f(0.2f, 0.4f, 0.6f, 1);
    defineChuva(1); atualizaEfeitos(0.001f);
    for (i = 0; i < MAX_CHUVA; ++i) { chuva[i].x = -1.8f + (i % 24) * 0.15f; chuva[i].y = 0.9f - (i / 24) * 0.12f; chuva[i].z = 0; }
    bioma = 0; desenhaEfeitos(); confereEstado();
    bioma = 2; desenhaEfeitos(); confereEstado();
    glFinish(); glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, 400, 200, GL_RGB, GL_UNSIGNED_BYTE, pixels);
    assert(glGetError() == GL_NO_ERROR);
    f = fopen("effects_gl_verify.ppm", "wb"); assert(f);
    fprintf(f, "P6\n400 200\n255\n");
    for (y = 199; y >= 0; --y) assert(fwrite(pixels + y * 400 * 3, 400 * 3, 1, f) == 1);
    assert(fclose(f) == 0);
    puts("effects_gl_test: OK");
    return 0;
}
