#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#else
#include <GL/glew.h>
#include <GL/freeglut.h>
#endif

#include <math.h>
#include "../include/effects.h"
#include "../include/blocks.h"
#include "../include/worldgen.h"

#define MAX_CHUVA 96
#define MAX_PARTICULAS 96

extern float jogadorX, jogadorY, jogadorZ;

typedef struct {
    float x, y, z;
    float velocidade;
    int ativo;
} Gota;

typedef struct {
    float x, y, z;
    float vx, vy, vz;
    float vida;
    float r, g, b;
    int ativo;
} Particula;

static Gota chuva[MAX_CHUVA];
static Particula particulas[MAX_PARTICULAS];
static int chuvaAtiva = 0;
static unsigned int proximoAleatorio = 928371u;

static int estaNevando(void)
{
    return biomaProcedural((int)floorf(jogadorX),
                           (int)floorf(jogadorZ)) == 2;
}

static float aleatorio(void)
{
    proximoAleatorio = proximoAleatorio * 1664525u + 1013904223u;
    return (proximoAleatorio & 0x00ffffffu) / 16777215.0f;
}

void iniciaEfeitos(void)
{
    int i;
    chuvaAtiva = 0;
    for (i = 0; i < MAX_CHUVA; i++) chuva[i].ativo = 0;
    for (i = 0; i < MAX_PARTICULAS; i++) particulas[i].ativo = 0;
}

void alternaChuva(void)
{
    chuvaAtiva = !chuvaAtiva;
}

int chuvaEstaAtiva(void)
{
    return chuvaAtiva;
}

void defineChuva(int ativa)
{
    int i;
    chuvaAtiva = ativa ? 1 : 0;
    if (!chuvaAtiva)
        for (i = 0; i < MAX_CHUVA; i++) chuva[i].ativo = 0;
}

static void atualizaChuva(float dt)
{
    int i;
    if (!chuvaAtiva) return;

    for (i = 0; i < MAX_CHUVA; i++) {
        if (!chuva[i].ativo || chuva[i].y < jogadorY - 2.0f) {
            chuva[i].ativo = 1;
            chuva[i].x = jogadorX + (aleatorio() - 0.5f) * 24.0f;
            chuva[i].z = jogadorZ + (aleatorio() - 0.5f) * 24.0f;
            chuva[i].y = jogadorY + 10.0f + aleatorio() * 6.0f;
            chuva[i].velocidade = estaNevando()
                                ? 3.0f + aleatorio() * 3.0f
                                : 12.0f + aleatorio() * 5.0f;
        }
        chuva[i].y -= chuva[i].velocidade * dt;
    }
}

void emiteParticulasBloco(float x, float y, float z, int tipo)
{
    int i, criadas = 0;
    float r = 0.78f, g = 0.58f, b = 0.26f;

    switch (tipo) {
        case GRAMA: case FOLHA: r = 0.35f; g = 0.68f; b = 0.25f; break;
        case PEDRA: case MINERIO_CARVAO: case MINERIO_FERRO:
            r = 0.55f; g = 0.55f; b = 0.55f; break;
        case AREIA: r = 0.85f; g = 0.79f; b = 0.53f; break;
        case NEVE: r = 0.95f; g = 0.97f; b = 1.0f; break;
        case FOLHA_CEREJEIRA: r = 0.95f; g = 0.57f; b = 0.70f; break;
        case VIDRO: case VIDRO_AZUL: r = 0.55f; g = 0.80f; b = 0.95f; break;
        default: break;
    }

    for (i = 0; i < MAX_PARTICULAS && criadas < 8; i++) {
        if (!particulas[i].ativo) {
            Particula *p = &particulas[i];
            p->ativo = 1;
            p->x = x;
            p->y = y;
            p->z = z;
            p->vx = (aleatorio() - 0.5f) * 3.0f;
            p->vy = 1.5f + aleatorio() * 2.0f;
            p->vz = (aleatorio() - 0.5f) * 3.0f;
            p->vida = 0.35f + aleatorio() * 0.35f;
            p->r = r; p->g = g; p->b = b;
            criadas++;
        }
    }
}

static void atualizaParticulas(float dt)
{
    int i;
    for (i = 0; i < MAX_PARTICULAS; i++) {
        Particula *p = &particulas[i];
        if (!p->ativo) continue;
        p->vida -= dt;
        p->vy -= 12.0f * dt;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        p->z += p->vz * dt;
        if (p->vida <= 0.0f) p->ativo = 0;
    }
}

void atualizaEfeitos(float dt)
{
    atualizaChuva(dt);
    atualizaParticulas(dt);
}

void desenhaEfeitos(void)
{
    int i;
    GLfloat vista[16];
    /* As duas linhas da matriz de vista definem os eixos da camera. */
    glGetFloatv(GL_MODELVIEW_MATRIX, vista);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POINT_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);

    if (chuvaAtiva) {
        if (estaNevando()) {
            glPointSize(3.0f);
            glColor3f(0.96f, 0.98f, 1.0f);
            glBegin(GL_POINTS);
            for (i = 0; i < MAX_CHUVA; i++)
                if (chuva[i].ativo)
                    glVertex3f(chuva[i].x, chuva[i].y, chuva[i].z);
            glEnd();
            glPointSize(1.0f);
        } else {
            glColor3f(0.45f, 0.65f, 0.95f);
            glBegin(GL_LINES);
            for (i = 0; i < MAX_CHUVA; i++)
                if (chuva[i].ativo) {
                    glVertex3f(chuva[i].x, chuva[i].y, chuva[i].z);
                    glVertex3f(chuva[i].x, chuva[i].y - 0.45f, chuva[i].z);
                }
            glEnd();
        }
    }

    glBegin(GL_QUADS);
    for (i = 0; i < MAX_PARTICULAS; i++)
        if (particulas[i].ativo) {
            Particula *p = &particulas[i];
            const float tamanho = 0.055f;
            float dx = vista[0] * tamanho, dy = vista[4] * tamanho, dz = vista[8] * tamanho;
            float ux = vista[1] * tamanho, uy = vista[5] * tamanho, uz = vista[9] * tamanho;
            glColor3f(p->r, p->g, p->b);
            glVertex3f(p->x - dx - ux, p->y - dy - uy, p->z - dz - uz);
            glVertex3f(p->x + dx - ux, p->y + dy - uy, p->z + dz - uz);
            glVertex3f(p->x + dx + ux, p->y + dy + uy, p->z + dz + uz);
            glVertex3f(p->x - dx + ux, p->y - dy + uy, p->z - dz + uz);
        }
    glEnd();
    glPopAttrib();
}
