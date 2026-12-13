#ifndef MINECRAFT_CG_CHUNK_FILE_H
#define MINECRAFT_CG_CHUNK_FILE_H

#include <stdint.h>

/* O diretorio deve existir e pertencer ao mundo. A seed e a versao fazem
   parte do nome e do cabecalho para impedir mistura acidental de mundos. */
typedef struct {
    const char *diretorio;
    uint32_t seed;
    uint32_t versaoGerador;
} ChunkArquivo;

/* Callbacks compativeis com ChunkCache: leitura retorna 1, 0 (ausente) ou
   -1 (erro/corrupcao); gravacao retorna 1 somente apos concluir a troca. */
int carregaChunkArquivo(void *contexto, int chunkX, int chunkZ, unsigned char *dados);
int gravaChunkArquivo(void *contexto, int chunkX, int chunkZ, const unsigned char *dados);

#endif
