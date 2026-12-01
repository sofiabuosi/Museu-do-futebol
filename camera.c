#include <GL/glut.h>
#include <math.h>
#include "camera.h"

#define GRAUS_PARA_RADIANOS 0.01745329251994329577f
#define LIMITE_X 9.0f
#define LIMITE_Z 7.0f
#define ALTURA_MINIMA_CAMERA 1.0f
#define ALTURA_MAXIMA_CAMERA 5.0f
#define PITCH_MIN_ORTOGRAFICO (-9.0f)
#define PITCH_MAX_ORTOGRAFICO (6.0f)
/* A camera comeca dentro da sala, olhando para -Z, com pequena inclinacao para baixo.
   O alvo e posicao + frente; o vetor up ortogonal e calculado em aplicaCamera(). */
static float camX = 0.0f;
static float camY = 2.5f;
static float camZ = 7.0f;
static float yaw = -90.0f;
static float pitch = -4.0f;
static int perspectiva = 1;
/* Escala do volume ortografico. Ajusta o enquadramento sem introduzir perspectiva. */
static float escalaOrto = 1.0f;

static float limita(float valor, float minimo, float maximo)
{
    if (valor < minimo)
        return minimo;
    if (valor > maximo)
        return maximo;
    return valor;
}

static void calculaFrente(float *frenteX, float *frenteY, float *frenteZ)
{
    const float yawRad = yaw * GRAUS_PARA_RADIANOS;
    const float pitchRad = pitch * GRAUS_PARA_RADIANOS;
    const float cosPitch = cosf(pitchRad);

    *frenteX = cosf(yawRad) * cosPitch;
    *frenteY = sinf(pitchRad);
    *frenteZ = sinf(yawRad) * cosPitch;
}

static void limitaPosicao(void)
{
    camX = limita(camX, -LIMITE_X, LIMITE_X);
    camY = limita(camY, ALTURA_MINIMA_CAMERA, ALTURA_MAXIMA_CAMERA);
    camZ = limita(camZ, -LIMITE_Z, LIMITE_Z);
}

void inicializaCamera(void)
{
    camX = 0.0f;
    camY = 2.5f;
    camZ = 7.0f;
    yaw = -90.0f;
    pitch = -4.0f;
    perspectiva = 1;
    escalaOrto = 1.0f;
}

void aplicaCamera(void)
{
    float frenteX;
    float frenteY;
    float frenteZ;
    float yawRad = yaw * GRAUS_PARA_RADIANOS;
    float pitchRad = pitch * GRAUS_PARA_RADIANOS;
    float cimaX = -cosf(yawRad) * sinf(pitchRad);
    float cimaY = cosf(pitchRad);
    float cimaZ = -sinf(yawRad) * sinf(pitchRad);

    calculaFrente(&frenteX, &frenteY, &frenteZ);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* Calcula uma base ortonormal da camera. O vetor cima e perpendicular
       a direcao de visao e ao vetor direita, evitando inclinacao lateral
       ou instabilidade do gluLookAt nos limites permitidos de pitch. */
    gluLookAt(camX, camY, camZ,
              camX + frenteX, camY + frenteY, camZ + frenteZ,
              cimaX, cimaY, cimaZ);
}

void configuraProjecao(int largura, int altura)
{
    const float aspecto = (altura > 0) ? (float)largura / (float)altura : 1.0f;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    if (perspectiva)
    {
        /* Perspectiva: objetos distantes parecem menores e ha profundidade visual. */
        gluPerspective(60.0, aspecto, 0.1, 100.0);
    }
    else
    {
        /* Ortografica: volume de visualizacao com planos de recorte validos.
           No OpenGL, near e far sao distancias positivas a partir da camera. */
        const float metadeAltura = 7.5f * escalaOrto;
        const float metadeLargura = metadeAltura * aspecto;

        glOrtho(-metadeLargura, metadeLargura,
                -metadeAltura, metadeAltura,
                0.1, 100.0);
    }

    glMatrixMode(GL_MODELVIEW);
}

void usaPerspectiva(void)
{
    perspectiva = 1;
    escalaOrto = 1.0f;
}

void usaOrtografica(void)
{
    perspectiva = 0;
    escalaOrto = 1.0f;

    /* Ao entrar em ortografica, limita a inclinacao a faixa que mantem
       a linha de visao na altura dos expositores, evitando enquadrar apenas
       o teto ou o piso ao atingir o fim do movimento das setas. */
    pitch = limita(pitch, PITCH_MIN_ORTOGRAFICO, PITCH_MAX_ORTOGRAFICO);
}

void moveFrente(float distancia)
{
    float frenteX;
    float frenteY;
    float frenteZ;
    float comprimento;

    calculaFrente(&frenteX, &frenteY, &frenteZ);
    comprimento = sqrtf(frenteX * frenteX + frenteZ * frenteZ);
    if (comprimento > 0.0f)
    {
        camX += (frenteX / comprimento) * distancia;
        camZ += (frenteZ / comprimento) * distancia;
    }

    /* Na ortografica, deslocar a camera ao longo do eixo de visao nao muda
       o tamanho aparente dos objetos. Por isso W/S tambem ajustam o volume
       de visualizacao, mantendo a projecao ortografica (sem perspectiva). */
    if (!perspectiva)
    {
        const float fatorZoom = (distancia >= 0.0f) ? 0.94f : 1.064f;
        escalaOrto = limita(escalaOrto * fatorZoom, 0.55f, 1.80f);
    }

    limitaPosicao();
}

void moveLateral(float distancia)
{
    float frenteX;
    float frenteY;
    float frenteZ;
    float direitaX;
    float direitaZ;
    float comprimento;

    calculaFrente(&frenteX, &frenteY, &frenteZ);

    /* Para yaw inicial de -90 graus, a camera olha para -Z.
       O vetor direita correto e (-frenteZ, 0, frenteX), portanto
       A (distancia negativa) diminui X e move para a esquerda. */
    direitaX = -frenteZ;
    direitaZ = frenteX;
    comprimento = sqrtf(direitaX * direitaX + direitaZ * direitaZ);
    if (comprimento > 0.0f)
    {
        camX += (direitaX / comprimento) * distancia;
        camZ += (direitaZ / comprimento) * distancia;
    }
    limitaPosicao();
}

void moveVertical(float distancia)
{
    /* Q/E mudam somente a altura da camera. A orientacao permanece estavel;
       alterar pitch a cada movimento fazia o horizonte girar e podia
       desorganizar a visualizacao ortografica. A inclinacao e controlada
       exclusivamente pelas setas. */
    camY += distancia;
    limitaPosicao();
}

void giraYaw(float graus)
{
    yaw += graus;
}

void giraPitch(float graus)
{
    /* A sala e relativamente rasa: uma inclinacao vertical grande faz a
       linha de visao passar acima ou abaixo das pecas. No modo ortografico,
       usamos uma faixa curta (-9 a +6 graus) para manter os tres expositores
       enquadrados. Na perspectiva, a faixa maior permanece disponivel. */
    if (perspectiva)
        pitch = limita(pitch + graus, -70.0f, 70.0f);
    else
        pitch = limita(pitch + graus,
                       PITCH_MIN_ORTOGRAFICO, PITCH_MAX_ORTOGRAFICO);
}
