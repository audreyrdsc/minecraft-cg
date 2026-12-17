#ifndef MINECRAFT_CG_AUDIO_H
#define MINECRAFT_CG_AUDIO_H

void inicializaAudio(void);
void audioQuebra(void);
void audioQuebraBloco(int tipo);
void audioColocaBloco(int tipo);
void audioPular(void);
void audioAterrissa(int tipo);
void audioColeta(void);
void audioDano(void);
void audioAtaque(void);
void audioFlechaDisparo(void);
void audioFlechaImpacto(void);
void audioZumbiAtingido(int inimigo);
void audioParaZumbiAtingido(int inimigo);
void audioZumbiMorreu(void);
void audioComer(void);
void audioAtualizaPassos(float dt, int andando, int blocoApoio);
void audioAtualizaAgua(int dentroDaAgua);
void audioAtualizaAguaAmbiente(int ativo, float x, float y, float z, float dx, float dy, float dz,
                              int temAgua, float ax, float ay, float az);
void audioAtualizaNoite(float tempoMundo, float duracaoDia);
void audioIniciaVitoria(void);
void audioTerminaVitoria(void);
void audioSpawnZumbi(void);
void audioAlertaCachorro(void);
void audioAtualizaLatidos(void);
void audioMontaria(void);
void audioCavaloProximo(void);
void audioPorcoProximo(void);
void audioAtualizaGalope(int andando);
void audioAtualizaFogoZumbi(int queimando);

#endif
