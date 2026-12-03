/* Verifica a colisao da camera sem precisar de uma janela OpenGL. */
#define main minecraft_main
#include "../mine.c"
#undef main
#include <assert.h>

int main(void)
{
    float x, y, z, anterior, dx, dy, dz;
    HitBloco hit;
    int ix, iy, iz, i;
    memset(mundo, 0, sizeof(mundo));
    jogadorX = 10.5f; jogadorY = 3.0f; jogadorZ = 10.5f;
    yaw = 0.0f; pitch = 0.0f; modoCamera = TERCEIRA_PESSOA; fatorCamera = 1.0f;
    posicaoDoOlho(&x, &y, &z);
    assert(fabsf(z - 14.5f) < 0.001f && fabsf(y - (jogadorY + ALTURA_OLHOS + ELEVACAO_CAMERA)) < 0.001f);
    /* Uma parede atras do jogador limita a camera antes de sua superficie. */
    for (ix = 9; ix <= 11; ix++) for (iy = 3; iy <= 8; iy++) mundo[ix][iy][12] = PEDRA;
    posicaoDoOlho(&x, &y, &z);
    assert(z < 12.0f && espacoCameraLivre(x, y, z));
    atualizaCameraTerceiraPessoa(0.016f); anterior = fatorCamera;
    assert(anterior < 1.0f);
    for (ix = 9; ix <= 11; ix++) for (iy = 3; iy <= 8; iy++) mundo[ix][iy][12] = VAZIO;
    atualizaCameraTerceiraPessoa(0.016f);
    assert(fatorCamera > anterior && fatorCamera < 1.0f);
    for (i = 0; i < 300; i++) atualizaCameraTerceiraPessoa(0.016f);
    assert(fatorCamera > 0.999f);
    /* Agua nao bloqueia; vidro e folhas bloqueiam. */
    for (iy = 3; iy <= 8; iy++) mundo[10][iy][12] = AGUA;
    assert(fatorCameraPermitido() == 1.0f);
    for (iy = 3; iy <= 8; iy++) mundo[10][iy][12] = VIDRO;
    assert(fatorCameraPermitido() < 1.0f);
    for (iy = 3; iy <= 8; iy++) mundo[10][iy][12] = FOLHA;
    assert(fatorCameraPermitido() < 1.0f);
    memset(mundo, 0, sizeof(mundo));
    /* Teto baixo aproxima a camera sem bloquear a mira. */
    for (ix = 9; ix <= 11; ix++) for (iz = 9; iz <= 15; iz++) mundo[ix][5][iz] = PEDRA;
    fatorCamera = 1.0f;
    assert(fatorCameraPermitido() < 0.4f);
    memset(mundo, 0, sizeof(mundo));
    jogadorZ = 10.8f;
    for (iy = 3; iy <= 8; iy++) mundo[10][iy][11] = PEDRA;
    assert(cameraMuitoProxima());
    direcaoDoRaio(&dx, &dy, &dz);
    assert(fabsf(dx) < 0.0001f && fabsf(dy) < 0.0001f && dz < -0.999f);
    mundo[10][(int)floorf(jogadorY + ALTURA_OLHOS)][9] = PEDRA;
    assert(blocoMirado(&hit) && hit.x == 10 && hit.z == 9);
    memset(mundo, 0, sizeof(mundo));
    jogadorX = 0.5f; jogadorZ = 10.5f; yaw = 90.0f; fatorCamera = 1.0f;
    posicaoDoOlho(&x, &y, &z);
    assert(x > 0.0f && espacoCameraLivre(x, y, z));
    modoCamera = PRIMEIRA_PESSOA; posicaoDoOlho(&x, &y, &z);
    assert(x == jogadorX && z == jogadorZ && fabsf(y - (jogadorY + ALTURA_OLHOS)) < 0.001f);
    puts("camera_collision_test: OK"); return 0;
}
