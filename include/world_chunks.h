#ifndef MINECRAFT_CG_WORLD_CHUNKS_H
#define MINECRAFT_CG_WORLD_CHUNKS_H

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

typedef struct MundoChunks MundoChunks;

/* O diretorio deve existir e ser exclusivo do mundo. O controlador captura
   a seed e a versao atuais; apenas um controlador pode estar ativo. */
MundoChunks *abreMundoChunks(const char *diretorio, size_t capacidade);
/* Persiste todos os chunks alterados. Em falha, o controlador permanece ativo. */
int descarregaMundoChunks(MundoChunks *mundo);
/* Persiste e desativa o backend. Em falha, nao libera o controlador. */
int fechaMundoChunks(MundoChunks *mundo);

/* Sessoes temporarias isolam as alteracoes ate serem incorporadas ao save. */
int iniciaSessaoChunks(size_t capacidade);
int chunksAtivos(void);
/* Copia dados do chunk externo; nao expoe ponteiros da cache. */
int copiaChunkAtivo(int chunkX, int chunkZ, unsigned char *dados);
int liberaChunksDistantes(int centroX, int centroZ, unsigned raio);
int gravaSnapshotChunks(FILE *arquivo);
typedef struct SnapshotChunks SnapshotChunks;
SnapshotChunks *leSnapshotChunks(FILE *arquivo, uint32_t seed, unsigned *versao);
SnapshotChunks *leSnapshotChunksComRodape(FILE *arquivo, uint32_t seed, unsigned *versao, int bytesRodape);
void liberaSnapshotChunks(SnapshotChunks *snapshot);
int defineBordaSnapshot(SnapshotChunks *snapshot, const unsigned char *blocos, int lado);
int aplicaSnapshotChunks(SnapshotChunks *snapshot, uint32_t seed, unsigned versao);

#endif
