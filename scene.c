#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include "scene.h"

#define SALA_LIMITE_X 10.0f
#define SALA_FUNDO_Z (-8.0f)
#define SALA_FRENTE_Z 8.0f
#define SALA_ALTURA 7.0f
#define ALTURA_PEDESTAL 1.35f
#define POS_CORINTHIANS_X (-5.2f)
#define POS_TACA_X 0.0f
#define POS_ATLETICO_X 5.2f
#define POS_OBRAS_Z (-1.6f)
#define VELOCIDADE_TACA 48.0f
#define VELOCIDADE_BOLA 3.2f
#define RAIO_BOLA 0.48f
#define LIMITE_BOLA_X (SALA_LIMITE_X - RAIO_BOLA)
#define POS_BOLA_Z 2.8f

/* A animacao comeca ativa para que a taca e a bola ja se movimentem ao abrir. */
static int animacaoLigada = 1;
enum ModoIluminacao
{
    MODO_ESCURO = 0,  /* estado inicial: sala escura */
    MODO_PONTUAL = 1, /* modo principal do enunciado: duas fontes pontuais */
    MODO_SPOTS = 2    /* modo extra: tres luminarias direcionais */
};

/* A cena abre escura. L percorre: escuro -> duas fontes pontuais ->
   tres spots (extra) -> escuro. Assim, duas pressoes em L ativam o extra. */
static int modoIluminacao = MODO_ESCURO;
static int sombreamentoSuave = 1;
static float anguloAnimacao = 0.0f;
static float bolaX = -LIMITE_BOLA_X;
static float direcaoBola = 1.0f;
static float rotacaoBola = 0.0f;
static float faseQuicada = 0.0f;
static float alturaBola = RAIO_BOLA;
static int ultimoTempoAnimacao = 0;
static GLUquadric *quadric = NULL;

static void desenhaBloco(float x, float y, float z,
                         float largura, float altura, float profundidade,
                         float rotacaoZ, float vermelho, float verde, float azul)
{
    glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(rotacaoZ, 0.0f, 0.0f, 1.0f);
        glScalef(largura, altura, profundidade);
        glColor3f(vermelho, verde, azul);
        glutSolidCube(1.0);
    glPopMatrix();
}

static void desenhaCilindroY(float x, float y, float z,
                             float raioInferior, float raioSuperior, float altura)
{
    if (quadric == NULL)
        return;

    glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quadric, raioInferior, raioSuperior, altura, 24, 4);
        gluDisk(quadric, 0.0, raioInferior, 24, 1);
        glTranslatef(0.0f, 0.0f, altura);
        gluDisk(quadric, 0.0, raioSuperior, 24, 1);
    glPopMatrix();
}

static void desenhaParede(float x1, float z1, float x2, float z2,
                          float nx, float ny, float nz,
                          float vermelho, float verde, float azul)
{
    glPushMatrix();
        glColor3f(vermelho, verde, azul);
        glBegin(GL_QUADS);
            glNormal3f(nx, ny, nz);
            glVertex3f(x1, 0.0f, z1);
            glVertex3f(x2, 0.0f, z2);
            glVertex3f(x2, SALA_ALTURA, z2);
            glVertex3f(x1, SALA_ALTURA, z1);
        glEnd();
    glPopMatrix();
}

static void desenhaTextoCentralizado(float x, float y, float z,
                                       const char *texto, void *fonte)
{
    /* No modo escuro, as letras das placas tambem devem desaparecer.
       As placas fisicas continuam na cena, mas sem letreiros visiveis. */
    if (modoIluminacao == MODO_ESCURO)
        return;

    const GLboolean luzLigada = glIsEnabled(GL_LIGHTING);
    const GLboolean profundidadeLigada = glIsEnabled(GL_DEPTH_TEST);
    GLboolean escritaProfundidade;
    const int larguraTexto = glutBitmapLength(fonte, (const unsigned char *)texto);
    const char *letra;

    /* O texto continua sem iluminacao, mas respeita a profundidade da cena:
       objetos mais proximos da camera, como a bola, podem ocultar as letras.
       A mascara de escrita fica desligada para o texto nao alterar o z-buffer. */
    glGetBooleanv(GL_DEPTH_WRITEMASK, &escritaProfundidade);
    glDisable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glColor3f(1.0f, 0.88f, 0.58f);
    glRasterPos3f(x, y, z);
    glBitmap(0, 0, 0.0f, 0.0f, -(GLfloat)larguraTexto * 0.5f, 0.0f, NULL);

    letra = texto;
    while (*letra != '\0')
    {
        glutBitmapCharacter(fonte, *letra);
        ++letra;
    }

    glDepthMask(escritaProfundidade);
    if (!profundidadeLigada)
        glDisable(GL_DEPTH_TEST);
    if (luzLigada)
        glEnable(GL_LIGHTING);
}


static void desenhaPlacaTitulo(void)
{
    const char *titulo = "MUSEU DO FUTEBOL";

    glPushMatrix();
        glTranslatef(0.0f, 5.75f, SALA_FUNDO_Z + 0.08f);
        glScalef(12.8f, 1.35f, 1.0f);
        glColor3f(0.10f, 0.16f, 0.22f);
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 0.0f, 1.0f);
            glVertex3f(-0.5f, -0.5f, 0.0f);
            glVertex3f( 0.5f, -0.5f, 0.0f);
            glVertex3f( 0.5f,  0.5f, 0.0f);
            glVertex3f(-0.5f,  0.5f, 0.0f);
        glEnd();
    glPopMatrix();

    desenhaTextoCentralizado(0.0f, 5.68f, SALA_FUNDO_Z + 0.11f,
                             titulo, GLUT_BITMAP_HELVETICA_18);
}

static void desenhaLuminaria(float x, float z)
{
    const GLfloat emissaoLenteAcesa[] = {0.95f, 0.78f, 0.52f, 1.0f};
    const GLfloat emissaoZero[] = {0.0f, 0.0f, 0.0f, 1.0f};

    /* Corpo preto, rente ao teto, inspirado na luminaria de referencia. */
    desenhaBloco(x, 6.68f, z, 0.62f, 0.20f, 0.48f,
                 0.0f, 0.035f, 0.040f, 0.048f);

    /* As lentes so acendem no modo extra de tres spots. No modo pontual,
       as duas fontes do enunciado iluminam a sala sem ativar as luminarias. */
    if (modoIluminacao == MODO_SPOTS)
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emissaoLenteAcesa);
    else
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emissaoZero);

    desenhaBloco(x, 6.571f, z, 0.48f, 0.012f, 0.34f,
                 0.0f,
                 modoIluminacao == MODO_SPOTS ? 0.96f : 0.035f,
                 modoIluminacao == MODO_SPOTS ? 0.88f : 0.035f,
                 modoIluminacao == MODO_SPOTS ? 0.68f : 0.035f);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emissaoZero);
}

static void desenhaTeto(void)
{
    /* Laje escura integrada ao topo das paredes da sala. */
    desenhaBloco(0.0f, 6.91f, 0.0f,
                 20.15f, 0.22f, 16.15f, 0.0f,
                 0.105f, 0.125f, 0.15f);

    /* Um foco por peca, no mesmo eixo de cada expositor. */
    desenhaLuminaria(POS_CORINTHIANS_X, POS_OBRAS_Z);
    desenhaLuminaria(POS_TACA_X, POS_OBRAS_Z);
    desenhaLuminaria(POS_ATLETICO_X, POS_OBRAS_Z);
}

static void desenhaAmbiente(void)
{
    glPushMatrix();
        glColor3f(0.34f, 0.32f, 0.29f);
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(-SALA_LIMITE_X, 0.0f, SALA_FUNDO_Z);
            glVertex3f(-SALA_LIMITE_X, 0.0f, SALA_FRENTE_Z);
            glVertex3f( SALA_LIMITE_X, 0.0f, SALA_FRENTE_Z);
            glVertex3f( SALA_LIMITE_X, 0.0f, SALA_FUNDO_Z);
        glEnd();
    glPopMatrix();

    /* Tapete central: pequeno deslocamento vertical evita conflito com o piso. */
    glPushMatrix();
        glTranslatef(0.0f, 0.012f, 0.8f);
        glScalef(13.0f, 1.0f, 4.2f);
        glColor3f(0.37f, 0.12f, 0.10f);
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(-0.5f, 0.0f, -0.5f);
            glVertex3f(-0.5f, 0.0f,  0.5f);
            glVertex3f( 0.5f, 0.0f,  0.5f);
            glVertex3f( 0.5f, 0.0f, -0.5f);
        glEnd();
    glPopMatrix();

    /* Paredes de fundo, esquerda e direita; todas voltadas para o interior. */
    desenhaParede(-SALA_LIMITE_X, SALA_FUNDO_Z,
                   SALA_LIMITE_X, SALA_FUNDO_Z,
                   0.0f, 0.0f, 1.0f, 0.24f, 0.27f, 0.30f);
    desenhaParede(-SALA_LIMITE_X, SALA_FRENTE_Z,
                  -SALA_LIMITE_X, SALA_FUNDO_Z,
                   1.0f, 0.0f, 0.0f, 0.19f, 0.22f, 0.25f);
    desenhaParede(SALA_LIMITE_X, SALA_FUNDO_Z,
                  SALA_LIMITE_X, SALA_FRENTE_Z,
                  -1.0f, 0.0f, 0.0f, 0.19f, 0.22f, 0.25f);

    /* Parede frontal com abertura central para a porta. */
    glPushMatrix();
        glColor3f(0.19f, 0.22f, 0.25f);
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 0.0f, -1.0f);
            glVertex3f(-SALA_LIMITE_X, 0.0f, SALA_FRENTE_Z);
            glVertex3f(-SALA_LIMITE_X, 5.5f, SALA_FRENTE_Z);
            glVertex3f(-1.35f, 5.5f, SALA_FRENTE_Z);
            glVertex3f(-1.35f, 0.0f, SALA_FRENTE_Z);

            glVertex3f(1.35f, 0.0f, SALA_FRENTE_Z);
            glVertex3f(1.35f, 5.5f, SALA_FRENTE_Z);
            glVertex3f(SALA_LIMITE_X, 5.5f, SALA_FRENTE_Z);
            glVertex3f(SALA_LIMITE_X, 0.0f, SALA_FRENTE_Z);

            glVertex3f(-SALA_LIMITE_X, 5.5f, SALA_FRENTE_Z);
            glVertex3f(-SALA_LIMITE_X, SALA_ALTURA, SALA_FRENTE_Z);
            glVertex3f(SALA_LIMITE_X, 5.5f, SALA_FRENTE_Z);
            glVertex3f(SALA_LIMITE_X, SALA_ALTURA, SALA_FRENTE_Z);
        glEnd();
    glPopMatrix();

    /* O teto fecha a sala e sustenta os tres focos da exposicao. */
    desenhaTeto();

    /* Faixas de rodape nas tres paredes solidas. */
    desenhaBloco(0.0f, 0.16f, SALA_FUNDO_Z + 0.06f,
                 20.0f, 0.32f, 0.12f, 0.0f, 0.46f, 0.35f, 0.20f);
    desenhaBloco(-SALA_LIMITE_X + 0.06f, 0.16f, 0.0f,
                 0.12f, 0.32f, 16.0f, 0.0f, 0.46f, 0.35f, 0.20f);
    desenhaBloco(SALA_LIMITE_X - 0.06f, 0.16f, 0.0f,
                 0.12f, 0.32f, 16.0f, 0.0f, 0.46f, 0.35f, 0.20f);

    desenhaPlacaTitulo();
}

static void configuraIluminacao(void)
{
    /* Parametros do modo original do projeto: duas fontes pontuais neutras,
       simetricas e sem direcionamento (nao sao spotlights). */
    const GLfloat ambienteGlobal[] = {0.24f, 0.24f, 0.26f, 1.0f};
    const GLfloat ambienteLuz[] = {0.02f, 0.02f, 0.02f, 1.0f};
    const GLfloat difusaEsquerda[] = {0.48f, 0.48f, 0.46f, 1.0f};
    const GLfloat difusaDireita[] = {0.38f, 0.40f, 0.44f, 1.0f};
    const GLfloat especularLuz[] = {0.16f, 0.16f, 0.16f, 1.0f};
    const GLfloat posicoesPontuais[2][4] = {
        {-4.0f, 5.5f, 1.0f, 1.0f},
        { 4.0f, 5.5f, 1.0f, 1.0f}
    };

    /* Configuracao exclusiva do modo extra de tres spots. */
    const GLfloat ambienteEscuro[] = {0.012f, 0.012f, 0.014f, 1.0f};
    const GLfloat ambienteSpots[] = {0.075f, 0.070f, 0.062f, 1.0f};
    const GLfloat ambienteSpot[] = {0.008f, 0.008f, 0.008f, 1.0f};
    const GLfloat difusaSpot[] = {1.05f, 0.96f, 0.84f, 1.0f};
    const GLfloat especularSpot[] = {0.86f, 0.78f, 0.64f, 1.0f};
    const GLfloat direcaoFoco[] = {0.0f, -1.0f, 0.0f};
    const GLfloat posicoesSpots[3][4] = {
        {POS_CORINTHIANS_X, 6.54f, POS_OBRAS_Z, 1.0f},
        {POS_TACA_X,        6.54f, POS_OBRAS_Z, 1.0f},
        {POS_ATLETICO_X,    6.54f, POS_OBRAS_Z, 1.0f}
    };
    /* Luz auxiliar invisivel: apenas preenchimento ambiental no modo extra. */
    const GLfloat posicaoPreenchimento[] = {0.0f, 5.25f, 2.80f, 1.0f};
    const GLfloat ambientePreenchimento[] = {0.025f, 0.023f, 0.020f, 1.0f};
    const GLfloat difusaPreenchimento[] = {0.52f, 0.49f, 0.43f, 1.0f};
    const GLfloat especularPreenchimento[] = {0.035f, 0.032f, 0.028f, 1.0f};
    int i;

    glEnable(GL_LIGHTING);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);

    /* Limpa os quatro canais usados pelos modos antes de configurar o atual. */
    for (i = 0; i < 4; ++i)
        glDisable((GLenum)(GL_LIGHT0 + i));

    if (modoIluminacao == MODO_ESCURO)
    {
        /* Mantem o modo escuro da versao anterior: fontes apagadas e pouco
           ambiente, para que a sala e as pecas fiquem visivelmente escuras. */
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambienteEscuro);
        return;
    }

    if (modoIluminacao == MODO_PONTUAL)
    {
        /* Implementacao original do trabalho: duas fontes pontuais neutras.
           Nao ha cutoff, direcao de spot nem luz concentrada nos objetos. */
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambienteGlobal);
        glEnable(GL_LIGHT0);
        glEnable(GL_LIGHT1);

        glLightfv(GL_LIGHT0, GL_AMBIENT, ambienteLuz);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, difusaEsquerda);
        glLightfv(GL_LIGHT0, GL_SPECULAR, especularLuz);
        glLightfv(GL_LIGHT0, GL_POSITION, posicoesPontuais[0]);
        /* Reseta o cutoff caso o modo spot tenha sido usado antes: 180 graus
           faz a fonte voltar a ser pontual, sem cone de concentracao. */
        glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, 180.0f);
        glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.008f);
        glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0004f);

        glLightfv(GL_LIGHT1, GL_AMBIENT, ambienteLuz);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, difusaDireita);
        glLightfv(GL_LIGHT1, GL_SPECULAR, especularLuz);
        glLightfv(GL_LIGHT1, GL_POSITION, posicoesPontuais[1]);
        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 180.0f);
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.008f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.0004f);
        return;
    }

    /* Modo extra: os tres unicos focos direcionais da cena. */
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambienteSpots);
    for (i = 0; i < 3; ++i)
    {
        const GLenum luz = (GLenum)(GL_LIGHT0 + i);
        glEnable(luz);
        glLightfv(luz, GL_AMBIENT, ambienteSpot);
        glLightfv(luz, GL_DIFFUSE, difusaSpot);
        glLightfv(luz, GL_SPECULAR, especularSpot);
        glLightfv(luz, GL_POSITION, posicoesSpots[i]);
        glLightfv(luz, GL_SPOT_DIRECTION, direcaoFoco);
        glLightf(luz, GL_SPOT_CUTOFF, 19.0f);
        glLightf(luz, GL_SPOT_EXPONENT, 16.0f);
        glLightf(luz, GL_CONSTANT_ATTENUATION, 0.78f);
        glLightf(luz, GL_LINEAR_ATTENUATION, 0.020f);
        glLightf(luz, GL_QUADRATIC_ATTENUATION, 0.0018f);
    }

    glEnable(GL_LIGHT3);
    glLightfv(GL_LIGHT3, GL_AMBIENT, ambientePreenchimento);
    glLightfv(GL_LIGHT3, GL_DIFFUSE, difusaPreenchimento);
    glLightfv(GL_LIGHT3, GL_SPECULAR, especularPreenchimento);
    glLightfv(GL_LIGHT3, GL_POSITION, posicaoPreenchimento);
    glLightf(GL_LIGHT3, GL_CONSTANT_ATTENUATION, 0.82f);
    glLightf(GL_LIGHT3, GL_LINEAR_ATTENUATION, 0.025f);
    glLightf(GL_LIGHT3, GL_QUADRATIC_ATTENUATION, 0.0018f);
}

static void desenhaConeLuz(float centroX, float centroZ)
{
    /* Dois invólucros translucidos simulam a dispersao no ar: o interno
       representa o nucleo mais intenso e o externo, a borda suave do facho. */
    const int segmentos = 48;
    const float alturas[] = {6.49f, 5.55f, 4.55f, 3.45f, 2.25f, 0.08f};
    const float raios[]   = {0.035f, 0.43f, 0.82f, 1.22f, 1.62f, 2.05f};
    const float alphas[]  = {0.018f, 0.036f, 0.048f, 0.052f, 0.038f, 0.012f};
    const float escalas[] = {0.72f, 1.0f};
    const float fatoresAlpha[] = {0.52f, 0.70f};
    const float pi = 3.14159265358979323846f;
    int camada;

    for (camada = 0; camada < 2; ++camada)
    {
        int nivel;
        for (nivel = 0; nivel < 5; ++nivel)
        {
            int i;
            glBegin(GL_TRIANGLE_STRIP);
            for (i = 0; i <= segmentos; ++i)
            {
                const float angulo = 2.0f * pi * (float)i / (float)segmentos;
                const float c = cosf(angulo);
                const float sn = sinf(angulo);
                const float escala = escalas[camada];
                const float fator = fatoresAlpha[camada];

                glColor4f(1.0f, 0.86f, 0.66f, alphas[nivel] * fator);
                glVertex3f(centroX + raios[nivel] * escala * c,
                           alturas[nivel],
                           centroZ + raios[nivel] * escala * sn);

                glColor4f(1.0f, 0.86f, 0.66f, alphas[nivel + 1] * fator);
                glVertex3f(centroX + raios[nivel + 1] * escala * c,
                           alturas[nivel + 1],
                           centroZ + raios[nivel + 1] * escala * sn);
            }
            glEnd();
        }
    }
}

static void desenhaFachosDeLuz(void)
{
    if (modoIluminacao != MODO_SPOTS)
        return;

    /* A geometria translucida fica atras dos objetos na ordem de desenho.
       O teste de profundidade impede que o facho atravesse paredes e pecas. */
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT |
                 GL_DEPTH_BUFFER_BIT | GL_POLYGON_BIT | GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);

    desenhaConeLuz(POS_CORINTHIANS_X, POS_OBRAS_Z);
    desenhaConeLuz(POS_TACA_X, POS_OBRAS_Z);
    desenhaConeLuz(POS_ATLETICO_X, POS_OBRAS_Z);

    glPopAttrib();
}

static void configuraMaterial(const GLfloat especular[4], GLfloat brilho)
{
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, especular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, brilho);
}

void desenhaPedestal(float x, float z)
{
    /* Cada bloco e transladado para a posicao indicada e escalado a sua dimensao. */
    glPushMatrix();
        glTranslatef(x, 0.0f, z);
        desenhaBloco(0.0f, 0.12f, 0.0f, 2.45f, 0.24f, 1.65f,
                     0.0f, 0.22f, 0.23f, 0.24f);
        desenhaBloco(0.0f, 0.68f, 0.0f, 1.72f, 0.92f, 1.10f,
                     0.0f, 0.30f, 0.31f, 0.32f);
        desenhaBloco(0.0f, 1.24f, 0.0f, 2.30f, 0.22f, 1.48f,
                     0.0f, 0.46f, 0.35f, 0.20f);
    glPopMatrix();
}

void desenhaPlaca(float x, float y, float z, const char *texto)
{
    glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(2.85f, 0.42f, 1.0f);
        glColor3f(0.07f, 0.10f, 0.14f);
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 0.0f, 1.0f);
            glVertex3f(-0.5f, -0.5f, 0.0f);
            glVertex3f( 0.5f, -0.5f, 0.0f);
            glVertex3f( 0.5f,  0.5f, 0.0f);
            glVertex3f(-0.5f,  0.5f, 0.0f);
        glEnd();
    glPopMatrix();

    desenhaTextoCentralizado(x, y - 0.055f, z + 0.035f,
                             texto, GLUT_BITMAP_HELVETICA_12);
}

static void desenhaCabide(void)
{
    /* A haste cilindrica e a barra em cubo formam o cabide atras da camisa. */
    desenhaBloco(0.0f, 1.60f, -0.14f, 1.42f, 0.07f, 0.07f,
                 0.0f, 0.50f, 0.34f, 0.16f);
    glColor3f(0.50f, 0.34f, 0.16f);
    desenhaCilindroY(0.0f, 1.62f, -0.14f, 0.035f, 0.035f, 0.28f);
}

static void desenhaEscudo(void)
{
    glPushMatrix();
        glTranslatef(0.0f, 1.10f, 0.145f);
        glScalef(0.20f, 0.20f, 0.045f);
        glColor3f(0.08f, 0.08f, 0.08f);
        glutSolidSphere(1.0, 20, 12);
    glPopMatrix();

    glPushMatrix();
        glTranslatef(0.0f, 1.10f, 0.158f);
        glScalef(0.145f, 0.145f, 0.035f);
        glColor3f(0.90f, 0.88f, 0.82f);
        glutSolidSphere(1.0, 20, 12);
    glPopMatrix();

    glPushMatrix();
        glTranslatef(0.0f, 1.10f, 0.169f);
        glScalef(0.065f, 0.065f, 0.025f);
        glColor3f(0.78f, 0.08f, 0.07f);
        glutSolidSphere(1.0, 16, 10);
    glPopMatrix();
}

void desenhaCamisaCorinthians(void)
{
    glPushMatrix();
        /* Transformacao local: centra a camisa e preserva a escala do modelo. */
        glTranslatef(0.0f, 0.0f, 0.0f);
        glRotatef(0.0f, 0.0f, 1.0f, 0.0f);
        glScalef(1.0f, 1.0f, 1.0f);

        desenhaCabide();
        desenhaBloco(0.0f, 0.88f, 0.0f, 1.18f, 1.38f, 0.24f,
                     0.0f, 0.94f, 0.93f, 0.88f);
        desenhaBloco(-0.78f, 1.34f, 0.0f, 0.48f, 0.62f, 0.25f,
                     -28.0f, 0.94f, 0.93f, 0.88f);
        desenhaBloco(0.78f, 1.34f, 0.0f, 0.48f, 0.62f, 0.25f,
                     28.0f, 0.94f, 0.93f, 0.88f);
        desenhaBloco(-0.78f, 1.08f, 0.132f, 0.43f, 0.09f, 0.025f,
                     -28.0f, 0.08f, 0.08f, 0.08f);
        desenhaBloco(0.78f, 1.08f, 0.132f, 0.43f, 0.09f, 0.025f,
                     28.0f, 0.08f, 0.08f, 0.08f);
        desenhaBloco(-0.53f, 0.88f, 0.13f, 0.08f, 1.24f, 0.025f,
                     0.0f, 0.08f, 0.08f, 0.08f);
        desenhaBloco(0.53f, 0.88f, 0.13f, 0.08f, 1.24f, 0.025f,
                     0.0f, 0.08f, 0.08f, 0.08f);

        glPushMatrix();
            glTranslatef(0.0f, 1.58f, 0.0f);
            glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            glColor3f(0.08f, 0.08f, 0.08f);
            glutSolidTorus(0.035, 0.20, 12, 24);
        glPopMatrix();
        desenhaEscudo();
    glPopMatrix();
}

void desenhaCamisaAtletico(void)
{
    int i;

    glPushMatrix();
        /* A camisa fica no plano XY; a face frontal aponta para +Z. */
        glTranslatef(0.0f, 0.0f, 0.0f);
        glRotatef(0.0f, 0.0f, 1.0f, 0.0f);
        glScalef(1.0f, 1.0f, 1.0f);

        desenhaCabide();
        desenhaBloco(0.0f, 0.88f, 0.0f, 1.18f, 1.38f, 0.24f,
                     0.0f, 0.95f, 0.94f, 0.90f);

        /* Cinco faixas pretas estreitas sobre a frente branca do corpo. */
        for (i = 0; i < 5; ++i)
        {
            const float faixaX = -0.42f + (float)i * 0.21f;
            desenhaBloco(faixaX, 0.88f, 0.132f, 0.105f, 1.30f, 0.025f,
                         0.0f, 0.06f, 0.06f, 0.07f);
        }

        desenhaBloco(-0.78f, 1.34f, 0.0f, 0.48f, 0.62f, 0.25f,
                     -28.0f, 0.95f, 0.94f, 0.90f);
        desenhaBloco(0.78f, 1.34f, 0.0f, 0.48f, 0.62f, 0.25f,
                     28.0f, 0.95f, 0.94f, 0.90f);
        desenhaBloco(-0.78f, 1.08f, 0.132f, 0.43f, 0.09f, 0.025f,
                     -28.0f, 0.06f, 0.06f, 0.07f);
        desenhaBloco(0.78f, 1.08f, 0.132f, 0.43f, 0.09f, 0.025f,
                     28.0f, 0.06f, 0.06f, 0.07f);

        glPushMatrix();
            glTranslatef(0.0f, 1.58f, 0.0f);
            glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            glColor3f(0.06f, 0.06f, 0.07f);
            glutSolidTorus(0.035, 0.20, 12, 24);
        glPopMatrix();
    glPopMatrix();
}

void desenhaTacaLibertadores(void)
{
    /* Os cilindros GLU ficam verticais; a copa e as alcas compoem a taca. */
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.0f);
        glRotatef(0.0f, 0.0f, 1.0f, 0.0f);
        glScalef(1.0f, 1.0f, 1.0f);

        glColor3f(0.45f, 0.28f, 0.08f);
        desenhaCilindroY(0.0f, 0.05f, 0.0f, 0.36f, 0.36f, 0.18f);
        glColor3f(0.78f, 0.55f, 0.16f);
        desenhaCilindroY(0.0f, 0.23f, 0.0f, 0.26f, 0.26f, 0.16f);
        desenhaCilindroY(0.0f, 0.39f, 0.0f, 0.12f, 0.12f, 0.48f);

        glColor3f(0.86f, 0.65f, 0.20f);
        desenhaCilindroY(0.0f, 0.86f, 0.0f, 0.22f, 0.49f, 0.65f);

        glPushMatrix();
            glTranslatef(-0.44f, 1.22f, 0.0f);
            glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
            glutSolidTorus(0.055, 0.24, 12, 24);
        glPopMatrix();
        glPushMatrix();
            glTranslatef(0.44f, 1.22f, 0.0f);
            glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
            glutSolidTorus(0.055, 0.24, 12, 24);
        glPopMatrix();

        glPushMatrix();
            glTranslatef(0.0f, 1.51f, 0.0f);
            glColor3f(0.96f, 0.75f, 0.26f);
            glutSolidTorus(0.06, 0.48, 12, 28);
        glPopMatrix();
    glPopMatrix();
}

/* A bola e construida como um icosaedro truncado: 12 pentagonos pretos
   e 20 hexagonos brancos. Cada face e projetada sobre uma esfera para dar
   o aspecto arredondado de uma bola de futebol tradicional. */
#define ICOSA_VERTICES 12
#define ICOSA_FACES 20

typedef struct { float x, y, z; } Vetor3;

static Vetor3 normalizaVetor(Vetor3 v)
{
    const float tamanho = sqrtf(v.x*v.x + v.y*v.y + v.z*v.z);
    if (tamanho > 0.0f) { v.x /= tamanho; v.y /= tamanho; v.z /= tamanho; }
    return v;
}

static Vetor3 somaVetor(Vetor3 a, Vetor3 b)
{ Vetor3 r = {a.x+b.x, a.y+b.y, a.z+b.z}; return r; }

static Vetor3 subtraiVetor(Vetor3 a, Vetor3 b)
{ Vetor3 r = {a.x-b.x, a.y-b.y, a.z-b.z}; return r; }

static Vetor3 multiplicaVetor(Vetor3 a, float k)
{ Vetor3 r = {a.x*k, a.y*k, a.z*k}; return r; }

static float produtoEscalar(Vetor3 a, Vetor3 b)
{ return a.x*b.x + a.y*b.y + a.z*b.z; }

static Vetor3 produtoVetorial(Vetor3 a, Vetor3 b)
{
    Vetor3 r = {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
    return r;
}

static void desenhaFaceBola(const Vetor3 *pontos, int quantidade,
                            float vermelho, float verde, float azul)
{
    Vetor3 centro = {0.0f, 0.0f, 0.0f};
    Vetor3 normal;
    int i;
    for (i = 0; i < quantidade; ++i) centro = somaVetor(centro, pontos[i]);
    centro = multiplicaVetor(centro, 1.0f / (float)quantidade);
    normal = normalizaVetor(centro);

    glColor3f(vermelho, verde, azul);
    glBegin(GL_POLYGON);
        glNormal3f(normal.x, normal.y, normal.z);
        for (i = 0; i < quantidade; ++i)
            glVertex3f(pontos[i].x, pontos[i].y, pontos[i].z);
    glEnd();

    {
        const GLboolean iluminacaoAnterior = glIsEnabled(GL_LIGHTING);
        glDisable(GL_LIGHTING);
        glColor3f(0.025f, 0.025f, 0.025f);
        glLineWidth(1.5f);
        glBegin(GL_LINE_LOOP);
            for (i = 0; i < quantidade; ++i)
                glVertex3f(pontos[i].x * 1.001f, pontos[i].y * 1.001f,
                           pontos[i].z * 1.001f);
        glEnd();
        if (iluminacaoAnterior)
            glEnable(GL_LIGHTING);
    }
}

static void desenhaBolaFutebol(void)
{
    const float phi = 1.61803398875f;
    Vetor3 vertices[ICOSA_VERTICES] = {
        {0,-1,-phi}, {0,-1,phi}, {0,1,-phi}, {0,1,phi},
        {-1,-phi,0}, {-1,phi,0}, {1,-phi,0}, {1,phi,0},
        {-phi,0,-1}, {phi,0,-1}, {-phi,0,1}, {phi,0,1}
    };
    int vizinhos[ICOSA_VERTICES][5];
    int contagem[ICOSA_VERTICES] = {0};
    int faces[ICOSA_FACES][3];
    int numeroFaces = 0;
    int i, j, k, m;

    for (i = 0; i < ICOSA_VERTICES; ++i) vertices[i] = normalizaVetor(vertices[i]);

    /* Descobre as 30 arestas pela menor distancia entre vertices. */
    for (i = 0; i < ICOSA_VERTICES; ++i)
        for (j = i + 1; j < ICOSA_VERTICES; ++j)
        {
            Vetor3 d = subtraiVetor(vertices[i], vertices[j]);
            if (produtoEscalar(d,d) < 1.11f)
            {
                if (contagem[i] < 5) vizinhos[i][contagem[i]++] = j;
                if (contagem[j] < 5) vizinhos[j][contagem[j]++] = i;
            }
        }

    /* Cada tripla coplanar que forma uma face convexa e um triangulo do icosaedro. */
    for (i = 0; i < ICOSA_VERTICES; ++i)
        for (j = i + 1; j < ICOSA_VERTICES; ++j)
            for (k = j + 1; k < ICOSA_VERTICES; ++k)
            {
                Vetor3 ab = subtraiVetor(vertices[j], vertices[i]);
                Vetor3 ac = subtraiVetor(vertices[k], vertices[i]);
                Vetor3 n = produtoVetorial(ab, ac);
                int positivos = 0, negativos = 0;
                for (m = 0; m < ICOSA_VERTICES; ++m)
                {
                    float lado;
                    if (m == i || m == j || m == k) continue;
                    lado = produtoEscalar(n, subtraiVetor(vertices[m], vertices[i]));
                    if (lado > 0.0001f) ++positivos;
                    if (lado < -0.0001f) ++negativos;
                }
                if (positivos == 0 || negativos == 0)
                {
                    if (numeroFaces < ICOSA_FACES)
                    {
                        int ib = j, ic = k;
                        if (produtoEscalar(n, vertices[i]) < 0.0f)
                        { int temp = ib; ib = ic; ic = temp; }
                        faces[numeroFaces][0] = i;
                        faces[numeroFaces][1] = ib;
                        faces[numeroFaces][2] = ic;
                        ++numeroFaces;
                    }
                }
            }

    glPushMatrix();
        glTranslatef(bolaX, alturaBola, POS_BOLA_Z);
        glRotatef(rotacaoBola, 0.0f, 0.0f, 1.0f);
        glScalef(RAIO_BOLA, RAIO_BOLA, RAIO_BOLA);

        /* Pentagono em cada um dos 12 vertices originais. */
        for (i = 0; i < ICOSA_VERTICES; ++i)
        {
            Vetor3 pontos[5];
            Vetor3 eixo = vertices[i];
            Vetor3 referencia = fabsf(eixo.y) < 0.85f ? (Vetor3){0,1,0} : (Vetor3){1,0,0};
            Vetor3 u = normalizaVetor(produtoVetorial(referencia, eixo));
            Vetor3 v = produtoVetorial(eixo, u);
            float angulos[5];
            int ordem[5];
            for (j = 0; j < 5; ++j)
            {
                Vetor3 p = normalizaVetor(somaVetor(multiplicaVetor(eixo, 2.0f/3.0f),
                                                    multiplicaVetor(vertices[vizinhos[i][j]], 1.0f/3.0f)));
                Vetor3 delta = subtraiVetor(p, multiplicaVetor(eixo, produtoEscalar(p,eixo)));
                angulos[j] = atan2f(produtoEscalar(delta,v), produtoEscalar(delta,u));
                ordem[j] = j;
                pontos[j] = p;
            }
            for (j = 0; j < 5; ++j)
                for (k = j+1; k < 5; ++k)
                    if (angulos[ordem[k]] < angulos[ordem[j]])
                    { int t=ordem[j]; ordem[j]=ordem[k]; ordem[k]=t; }
            {
                Vetor3 ordenados[5];
                for (j = 0; j < 5; ++j) ordenados[j] = pontos[ordem[j]];
                desenhaFaceBola(ordenados, 5, 0.025f, 0.025f, 0.028f);
            }
        }

        /* Hexagonos brancos nas 20 faces triangulares originais. */
        for (i = 0; i < numeroFaces; ++i)
        {
            const int a = faces[i][0], b = faces[i][1], c = faces[i][2];
            Vetor3 pontos[6];
            pontos[0] = normalizaVetor(somaVetor(multiplicaVetor(vertices[a],2.0f/3.0f), multiplicaVetor(vertices[b],1.0f/3.0f)));
            pontos[1] = normalizaVetor(somaVetor(multiplicaVetor(vertices[a],1.0f/3.0f), multiplicaVetor(vertices[b],2.0f/3.0f)));
            pontos[2] = normalizaVetor(somaVetor(multiplicaVetor(vertices[b],2.0f/3.0f), multiplicaVetor(vertices[c],1.0f/3.0f)));
            pontos[3] = normalizaVetor(somaVetor(multiplicaVetor(vertices[b],1.0f/3.0f), multiplicaVetor(vertices[c],2.0f/3.0f)));
            pontos[4] = normalizaVetor(somaVetor(multiplicaVetor(vertices[c],2.0f/3.0f), multiplicaVetor(vertices[a],1.0f/3.0f)));
            pontos[5] = normalizaVetor(somaVetor(multiplicaVetor(vertices[c],1.0f/3.0f), multiplicaVetor(vertices[a],2.0f/3.0f)));
            desenhaFaceBola(pontos, 6, 0.94f, 0.94f, 0.91f);
        }
    glPopMatrix();

    /* Sombra discreta diretamente abaixo da bola; preserva o estado de luz. */
    {
        const GLboolean iluminacaoAnterior = glIsEnabled(GL_LIGHTING);
        glDisable(GL_LIGHTING);
        glPushMatrix();
            glTranslatef(bolaX, 0.025f, POS_BOLA_Z);
            glScalef(0.38f, 0.012f, 0.30f);
            if (modoIluminacao != MODO_ESCURO)
                glColor3f(0.10f, 0.10f, 0.10f);
            else
                glColor3f(0.008f, 0.008f, 0.008f);
            glutSolidSphere(1.0, 24, 12);
        glPopMatrix();
        if (iluminacaoAnterior)
            glEnable(GL_LIGHTING);
    }
}

static void desenhaExposicoes(void)
{
    const GLfloat materialTecido[] = {0.16f, 0.16f, 0.16f, 1.0f};
    const GLfloat materialMetal[] = {0.62f, 0.58f, 0.42f, 1.0f};

    desenhaPedestal(POS_CORINTHIANS_X, POS_OBRAS_Z);
    desenhaPedestal(POS_TACA_X, POS_OBRAS_Z);
    desenhaPedestal(POS_ATLETICO_X, POS_OBRAS_Z);

    /* Esquerda: Corinthians. */
    glPushMatrix();
        glTranslatef(POS_CORINTHIANS_X, ALTURA_PEDESTAL, POS_OBRAS_Z);
        configuraMaterial(materialTecido, 18.0f);
        desenhaCamisaCorinthians();
    glPopMatrix();

    /* Centro: taça da Libertadores. A rotação usa o centro do troféu como pivô. */
    glPushMatrix();
        glTranslatef(POS_TACA_X, ALTURA_PEDESTAL + 0.82f, POS_OBRAS_Z);
        glRotatef(anguloAnimacao, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, -0.82f, 0.0f);
        configuraMaterial(materialMetal, 64.0f);
        desenhaTacaLibertadores();
    glPopMatrix();

    /* Direita: Atlético-MG. */
    glPushMatrix();
        glTranslatef(POS_ATLETICO_X, ALTURA_PEDESTAL, POS_OBRAS_Z);
        configuraMaterial(materialTecido, 18.0f);
        desenhaCamisaAtletico();
    glPopMatrix();

    /* A bola percorre a parte frontal da sala, sem atravessar os pedestais. */
    desenhaBolaFutebol();

    /* As placas ficam por ultimo para que nenhuma geometria cubra as letras. */
    desenhaPlaca(POS_CORINTHIANS_X, 1.03f, POS_OBRAS_Z + 0.84f,
                 "CORINTHIANS");
    desenhaPlaca(POS_TACA_X, 1.03f, POS_OBRAS_Z + 0.84f,
                 "LIBERTADORES");
    desenhaPlaca(POS_ATLETICO_X, 1.03f, POS_OBRAS_Z + 0.84f,
                 "ATLETICO MINEIRO");
}

void desenhaCena(void)
{
    glMatrixMode(GL_MODELVIEW);
    glShadeModel(sombreamentoSuave ? GL_SMOOTH : GL_FLAT);
    configuraIluminacao();
    desenhaAmbiente();
    /* Os cones sao desenhados antes das pecas para que camisas e trofeu
       interrompam visualmente a luz, em vez de parecerem transparentes. */
    desenhaFachosDeLuz();
    desenhaExposicoes();
}

void inicializaCena(void)
{
    glShadeModel(GL_SMOOTH);

    if (quadric == NULL)
    {
        quadric = gluNewQuadric();
        if (quadric != NULL)
            gluQuadricNormals(quadric, GLU_SMOOTH);
        else
            fprintf(stderr, "Erro: nao foi possivel criar o GLUquadric.\n");
    }

    ultimoTempoAnimacao = glutGet(GLUT_ELAPSED_TIME);
}

void alternaAnimacao(void)
{
    animacaoLigada = !animacaoLigada;
    ultimoTempoAnimacao = glutGet(GLUT_ELAPSED_TIME);
}

void atualizaAnimacao(void)
{
    const int tempoAtual = glutGet(GLUT_ELAPSED_TIME);

    if (animacaoLigada)
    {
        float deltaSegundos = (float)(tempoAtual - ultimoTempoAnimacao) / 1000.0f;
        float deslocamento;

        /* Evita saltos grandes quando a janela perde o foco por alguns instantes. */
        if (deltaSegundos < 0.0f)
            deltaSegundos = 0.0f;
        if (deltaSegundos > 0.05f)
            deltaSegundos = 0.05f;

        anguloAnimacao += VELOCIDADE_TACA * deltaSegundos;
        if (anguloAnimacao >= 360.0f)
            anguloAnimacao = fmodf(anguloAnimacao, 360.0f);

        deslocamento = direcaoBola * VELOCIDADE_BOLA * deltaSegundos;
        bolaX += deslocamento;
        if (bolaX >= LIMITE_BOLA_X)
        {
            bolaX = LIMITE_BOLA_X;
            direcaoBola = -1.0f;
        }
        else if (bolaX <= -LIMITE_BOLA_X)
        {
            bolaX = -LIMITE_BOLA_X;
            direcaoBola = 1.0f;
        }

        /* A bola gira enquanto avanca e sobe/desce em ciclos de quique. */
        rotacaoBola -= (deslocamento / RAIO_BOLA) * 57.2957795f;
        faseQuicada += 4.2f * deltaSegundos;
        alturaBola = RAIO_BOLA + 0.30f * fabsf(sinf(faseQuicada));
    }

    ultimoTempoAnimacao = tempoAtual;
}

void alternaIluminacao(void)
{
    modoIluminacao = (modoIluminacao + 1) % 3;

    if (modoIluminacao == MODO_ESCURO)
        printf("Modo escuro: fontes apagadas e iluminacao ambiente reduzida.\n");
    else if (modoIluminacao == MODO_PONTUAL)
        printf("Iluminacao original: duas fontes pontuais neutras, sem focos direcionais.\n");
    else
        printf("Modo extra: tres spots direcionais, fachos conicos e luz de preenchimento.\n");
}

void usaFlat(void)
{
    sombreamentoSuave = 0;
    glShadeModel(GL_FLAT);
    if (quadric != NULL)
        gluQuadricNormals(quadric, GLU_FLAT);
    printf("Sombreamento FLAT ativado: superficies curvas com facetas visiveis.\n");
}

void usaSmooth(void)
{
    sombreamentoSuave = 1;
    glShadeModel(GL_SMOOTH);
    if (quadric != NULL)
        gluQuadricNormals(quadric, GLU_SMOOTH);
    printf("Sombreamento SMOOTH ativado: transicoes suaves de luz nas superficies curvas.\n");
}
