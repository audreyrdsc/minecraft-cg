#ifndef MINECRAFT_CG_SAVE_H
#define MINECRAFT_CG_SAVE_H

/* Caminhos fornecidos em UTF-8; relativos ao diretorio de trabalho. */
int salvaJogo(const char *caminho);
const char *saveMensagemErro(void);
int carregaJogo(const char *caminho);
/* Indica somente que a ultima tentativa de carga nao encontrou o arquivo. */
int saveNaoEncontrado(void);

#endif
