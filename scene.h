#ifndef SCENE_H
#define SCENE_H

void inicializaCena();
void desenhaCena();
void atualizaAnimacao();
void alternaAnimacao();

void alternaIluminacao();
void usaFlat();
void usaSmooth();

void desenhaPedestal(float x, float z);
void desenhaPlaca(float x, float y, float z, const char *texto);
void desenhaCamisaCorinthians();
void desenhaCamisaAtletico();
void desenhaTacaLibertadores();

#endif
