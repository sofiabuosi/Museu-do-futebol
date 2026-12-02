#ifndef CAMERA_H
#define CAMERA_H

void inicializaCamera();
void aplicaCamera();
void configuraProjecao(int largura, int altura);

void usaPerspectiva();
void usaOrtografica();

void moveFrente(float distancia);
void moveLateral(float distancia);
void moveVertical(float distancia);
void giraYaw(float graus);
void giraPitch(float graus);

#endif
