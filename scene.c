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

// A animacao comeca ativa para a taca e a bola ja se moverem ao abrir.
int animacaoLigada = 1;
#define MODO_ESCURO 0  // Estado inicial: sala escura.
#define MODO_PONTUAL 1 // Duas fontes pontuais.
#define MODO_SPOTS 2   // Tres luminarias direcionais.

// L alterna entre escuro, luz pontual e spots, nessa ordem.
int modoIluminacao = MODO_ESCURO;
int sombreamentoSuave = 1;
float anguloAnimacao = 0.0f;
float bolaX = -LIMITE_BOLA_X;
float direcaoBola = 1.0f;
float rotacaoBola = 0.0f;
float faseQuicada = 0.0f;
float alturaBola = RAIO_BOLA;
int ultimoTempoAnimacao = 0;
GLUquadric *quadric = NULL;

// Desenha um cubo unitario transformado e colorido para compor a sala.
void desenhaBloco(float x, float y, float z,
                         float largura, float altura, float profundidade,
                         float rotacaoZ, float vermelho, float verde, float azul) {
    glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(rotacaoZ, 0.0f, 0.0f, 1.0f);
        glScalef(largura, altura, profundidade);
        glColor3f(vermelho, verde, azul);
        glutSolidCube(1.0);
    glPopMatrix();
}

// Desenha um cilindro vertical; depende do quadric criado na inicializacao.
void desenhaCilindroY(float x, float y, float z,
                             float raioInferior, float raioSuperior, float altura) {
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

// Cria uma parede entre dois pontos, com normal e cor informadas.
void desenhaParede(float x1, float z1, float x2, float z2,
                          float nx, float ny, float nz,
                          float vermelho, float verde, float azul) {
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

// Centraliza o texto no ponto indicado e restaura os estados de renderizacao.
void desenhaTextoCentralizado(float x, float y, float z,
                                       const char *texto, void *fonte) {
    // No modo escuro, as placas ficam sem letreiros visiveis.
    if (modoIluminacao == MODO_ESCURO)
        return;

    const GLboolean luzLigada = glIsEnabled(GL_LIGHTING);
    const GLboolean profundidadeLigada = glIsEnabled(GL_DEPTH_TEST);
    GLboolean escritaProfundidade;
    const int larguraTexto = glutBitmapLength(fonte, (const unsigned char *)texto);
    const char *letra;

    // O teste de profundidade deixa objetos proximos cobrirem o texto; a mascara
    // impede que as letras alterem o z-buffer usado pelo restante da cena.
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


// Desenha o letreiro principal na parede do fundo.
void desenhaPlacaTitulo() {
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

// Desenha a luminaria do teto e acende a lente apenas no modo de spots.
void desenhaLuminaria(float x, float z) {
    const GLfloat emissaoLenteAcesa[] = {0.95f, 0.78f, 0.52f, 1.0f};
    const GLfloat emissaoZero[] = {0.0f, 0.0f, 0.0f, 1.0f};

    // Corpo escuro, rente ao teto.
    desenhaBloco(x, 6.68f, z, 0.62f, 0.20f, 0.48f,
                 0.0f, 0.035f, 0.040f, 0.048f);

    // As lentes indicam apenas o modo de spots; a luz pontual nao as acende.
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

// Fecha a sala e posiciona uma luminaria sobre cada expositor.
void desenhaTeto() {
    // Laje escura alinhada ao topo das paredes.
    desenhaBloco(0.0f, 6.91f, 0.0f,
                 20.15f, 0.22f, 16.15f, 0.0f,
                 0.105f, 0.125f, 0.15f);

    // Um foco por expositor.
    desenhaLuminaria(POS_CORINTHIANS_X, POS_OBRAS_Z);
    desenhaLuminaria(POS_TACA_X, POS_OBRAS_Z);
    desenhaLuminaria(POS_ATLETICO_X, POS_OBRAS_Z);
}

// Monta piso, paredes, teto, rodapes e o titulo da sala.
void desenhaAmbiente() {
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

    // O tapete fica ligeiramente acima do piso para evitar sobreposicao visual.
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

    // Paredes do fundo e das laterais, com as faces voltadas para dentro.
    desenhaParede(-SALA_LIMITE_X, SALA_FUNDO_Z,
                   SALA_LIMITE_X, SALA_FUNDO_Z,
                   0.0f, 0.0f, 1.0f, 0.24f, 0.27f, 0.30f);
    desenhaParede(-SALA_LIMITE_X, SALA_FRENTE_Z,
                  -SALA_LIMITE_X, SALA_FUNDO_Z,
                   1.0f, 0.0f, 0.0f, 0.19f, 0.22f, 0.25f);
    desenhaParede(SALA_LIMITE_X, SALA_FUNDO_Z,
                  SALA_LIMITE_X, SALA_FRENTE_Z,
                  -1.0f, 0.0f, 0.0f, 0.19f, 0.22f, 0.25f);

    // Abertura central na parede frontal para formar a entrada.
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

    // O teto tambem sustenta os tres focos da exposicao.
    desenhaTeto();

    // Rodapes nas paredes sem abertura.
    desenhaBloco(0.0f, 0.16f, SALA_FUNDO_Z + 0.06f,
                 20.0f, 0.32f, 0.12f, 0.0f, 0.46f, 0.35f, 0.20f);
    desenhaBloco(-SALA_LIMITE_X + 0.06f, 0.16f, 0.0f,
                 0.12f, 0.32f, 16.0f, 0.0f, 0.46f, 0.35f, 0.20f);
    desenhaBloco(SALA_LIMITE_X - 0.06f, 0.16f, 0.0f,
                 0.12f, 0.32f, 16.0f, 0.0f, 0.46f, 0.35f, 0.20f);

    desenhaPlacaTitulo();
}

// Configura as fontes de luz conforme o modo selecionado.
void configuraIluminacao() {
    // O modo pontual usa duas fontes neutras, simetricas e sem direcao.
    const GLfloat ambienteGlobal[] = {0.24f, 0.24f, 0.26f, 1.0f};
    const GLfloat ambienteLuz[] = {0.02f, 0.02f, 0.02f, 1.0f};
    const GLfloat difusaEsquerda[] = {0.48f, 0.48f, 0.46f, 1.0f};
    const GLfloat difusaDireita[] = {0.38f, 0.40f, 0.44f, 1.0f};
    const GLfloat especularLuz[] = {0.16f, 0.16f, 0.16f, 1.0f};
    const GLfloat posicoesPontuais[2][4] = {
        {-4.0f, 5.5f, 1.0f, 1.0f},
        { 4.0f, 5.5f, 1.0f, 1.0f}
    };

    // Parametros usados pelo modo extra de tres spots.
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
    // Luz auxiliar de preenchimento; nao corresponde a um foco visivel.
    const GLfloat posicaoPreenchimento[] = {0.0f, 5.25f, 2.80f, 1.0f};
    const GLfloat ambientePreenchimento[] = {0.025f, 0.023f, 0.020f, 1.0f};
    const GLfloat difusaPreenchimento[] = {0.52f, 0.49f, 0.43f, 1.0f};
    const GLfloat especularPreenchimento[] = {0.035f, 0.032f, 0.028f, 1.0f};
    int i;

    glEnable(GL_LIGHTING);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);

    // Desliga as fontes anteriores antes de habilitar o conjunto atual.
    for (i = 0; i < 4; ++i)
        glDisable((GLenum)(GL_LIGHT0 + i));

    if (modoIluminacao == MODO_ESCURO)
    {
        // Pouca luz ambiente preserva a aparencia escura sem fontes ativas.
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambienteEscuro);
        return;
    }

    if (modoIluminacao == MODO_PONTUAL)
    {
        // As duas fontes sao pontuais, sem cone de concentracao.
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambienteGlobal);
        glEnable(GL_LIGHT0);
        glEnable(GL_LIGHT1);

        glLightfv(GL_LIGHT0, GL_AMBIENT, ambienteLuz);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, difusaEsquerda);
        glLightfv(GL_LIGHT0, GL_SPECULAR, especularLuz);
        glLightfv(GL_LIGHT0, GL_POSITION, posicoesPontuais[0]);
        // O cutoff de 180 graus remove o cone deixado pelo modo spot.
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

    // Configura os tres focos direcionais do modo extra.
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

// Desenha o volume translucido de luz de um spot.
void desenhaConeLuz(float centroX, float centroZ) {
    // Duas camadas suavizam o nucleo e as bordas do facho.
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

// Desenha os cones antes dos objetos para que a geometria os oculte.
void desenhaFachosDeLuz() {
    if (modoIluminacao != MODO_SPOTS)
        return;

    // O teste de profundidade impede o facho de atravessar paredes e pecas.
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

// Aplica brilho e reflexo especular ao material atual.
void configuraMaterial(const GLfloat especular[4], GLfloat brilho) {
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, especular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, brilho);
}

void desenhaPedestal(float x, float z) {
    // Empilha tres blocos na posicao do expositor.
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

void desenhaPlaca(float x, float y, float z, const char *texto) {
    // Desenha a base da placa e centraliza sua legenda.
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

// Monta o cabide que aparece atras das camisas.
void desenhaCabide() {
    desenhaBloco(0.0f, 1.60f, -0.14f, 1.42f, 0.07f, 0.07f,
                 0.0f, 0.50f, 0.34f, 0.16f);
    glColor3f(0.50f, 0.34f, 0.16f);
    desenhaCilindroY(0.0f, 1.62f, -0.14f, 0.035f, 0.035f, 0.28f);
}

// Desenha o escudo em camadas para dar contraste e relevo.
void desenhaEscudo() {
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

void desenhaCamisaCorinthians() {
    glPushMatrix();
        // Mantem todas as pecas da camisa no mesmo sistema de coordenadas.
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

void desenhaCamisaAtletico() {
    int i;

    glPushMatrix();
        // A frente da camisa fica voltada para +Z.
        glTranslatef(0.0f, 0.0f, 0.0f);
        glRotatef(0.0f, 0.0f, 1.0f, 0.0f);
        glScalef(1.0f, 1.0f, 1.0f);

        desenhaCabide();
        desenhaBloco(0.0f, 0.88f, 0.0f, 1.18f, 1.38f, 0.24f,
                     0.0f, 0.95f, 0.94f, 0.90f);

        // As cinco faixas formam o padrao listrado do uniforme.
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

void desenhaTacaLibertadores() {
    // Cilindros, alcas e aneis formam o trofeu.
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

// A bola usa 12 pentagonos e 20 hexagonos projetados sobre uma esfera.
#define ICOSA_VERTICES 12
#define ICOSA_FACES 20

typedef struct { float x, y, z; } Vetor3;

// Retorna o vetor com comprimento unitario.
Vetor3 normalizaVetor(Vetor3 v) {
    const float tamanho = sqrtf(v.x*v.x + v.y*v.y + v.z*v.z);
    if (tamanho > 0.0f) { v.x /= tamanho; v.y /= tamanho; v.z /= tamanho; }
    return v;
}

// Soma dois vetores componente a componente.
Vetor3 somaVetor(Vetor3 a, Vetor3 b) { Vetor3 r = {a.x+b.x, a.y+b.y, a.z+b.z}; return r; }

// Subtrai b de a.
Vetor3 subtraiVetor(Vetor3 a, Vetor3 b) { Vetor3 r = {a.x-b.x, a.y-b.y, a.z-b.z}; return r; }

// Escala um vetor pelo fator informado.
Vetor3 multiplicaVetor(Vetor3 a, float k) { Vetor3 r = {a.x*k, a.y*k, a.z*k}; return r; }

// Calcula o produto escalar entre dois vetores.
float produtoEscalar(Vetor3 a, Vetor3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }

// Calcula o vetor perpendicular a a e b.
Vetor3 produtoVetorial(Vetor3 a, Vetor3 b) {
    Vetor3 r = {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
    return r;
}

// Preenche uma face da bola e contorna seus vertices sem afetar a iluminacao.
void desenhaFaceBola(const Vetor3 *pontos, int quantidade,
                            float vermelho, float verde, float azul) {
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

// Calcula e desenha as faces pentagonais e hexagonais da bola.
void desenhaBolaFutebol() {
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

    // Vertices vizinhos sao os que estao a menor distancia entre si.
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

    // Seleciona triplas que formam as faces externas do icosaedro.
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

        // Cada vertice original define um dos 12 pentagonos pretos.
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

        // Cada face triangular define um dos 20 hexagonos brancos.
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

    // A sombra acompanha a bola e a iluminacao anterior e restaurada ao final.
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

// Posiciona os tres expositores, as pecas, a bola e suas placas.
void desenhaExposicoes() {
    const GLfloat materialTecido[] = {0.16f, 0.16f, 0.16f, 1.0f};
    const GLfloat materialMetal[] = {0.62f, 0.58f, 0.42f, 1.0f};

    desenhaPedestal(POS_CORINTHIANS_X, POS_OBRAS_Z);
    desenhaPedestal(POS_TACA_X, POS_OBRAS_Z);
    desenhaPedestal(POS_ATLETICO_X, POS_OBRAS_Z);

    // Camisa do Corinthians a esquerda.
    glPushMatrix();
        glTranslatef(POS_CORINTHIANS_X, ALTURA_PEDESTAL, POS_OBRAS_Z);
        configuraMaterial(materialTecido, 18.0f);
        desenhaCamisaCorinthians();
    glPopMatrix();

    // Rotaciona o trofeu em torno do proprio centro.
    glPushMatrix();
        glTranslatef(POS_TACA_X, ALTURA_PEDESTAL + 0.82f, POS_OBRAS_Z);
        glRotatef(anguloAnimacao, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, -0.82f, 0.0f);
        configuraMaterial(materialMetal, 64.0f);
        desenhaTacaLibertadores();
    glPopMatrix();

    // Camisa do Atletico-MG a direita.
    glPushMatrix();
        glTranslatef(POS_ATLETICO_X, ALTURA_PEDESTAL, POS_OBRAS_Z);
        configuraMaterial(materialTecido, 18.0f);
        desenhaCamisaAtletico();
    glPopMatrix();

    // A bola percorre a parte frontal da sala.
    desenhaBolaFutebol();

    // As placas sao desenhadas por ultimo para manter as legendas visiveis.
    desenhaPlaca(POS_CORINTHIANS_X, 1.03f, POS_OBRAS_Z + 0.84f,
                 "CORINTHIANS");
    desenhaPlaca(POS_TACA_X, 1.03f, POS_OBRAS_Z + 0.84f,
                 "LIBERTADORES");
    desenhaPlaca(POS_ATLETICO_X, 1.03f, POS_OBRAS_Z + 0.84f,
                 "ATLETICO MINEIRO");
}

void desenhaCena() {
    // Atualiza luz e sombreamento antes de desenhar a sala e as pecas.
    glMatrixMode(GL_MODELVIEW);
    glShadeModel(sombreamentoSuave ? GL_SMOOTH : GL_FLAT);
    configuraIluminacao();
    desenhaAmbiente();
    // Os objetos ocultam os cones de luz em vez de parecerem transparentes.
    desenhaFachosDeLuz();
    desenhaExposicoes();
}

void inicializaCena() {
    // Prepara o sombreamento e o quadric GLU usado pelos cilindros.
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

void alternaAnimacao() {
    // Inverte o estado da animacao e reinicia a referencia de tempo.
    animacaoLigada = !animacaoLigada;
    ultimoTempoAnimacao = glutGet(GLUT_ELAPSED_TIME);
}

void atualizaAnimacao() {
    // Avanca a animacao usando o tempo decorrido desde a ultima chamada.
    const int tempoAtual = glutGet(GLUT_ELAPSED_TIME);

    if (animacaoLigada)
    {
        float deltaSegundos = (float)(tempoAtual - ultimoTempoAnimacao) / 1000.0f;
        float deslocamento;

        // Limita o intervalo para evitar saltos apos uma pausa do aplicativo.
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

        // A rotacao acompanha o deslocamento; a senoide simula os quiques.
        rotacaoBola -= (deslocamento / RAIO_BOLA) * 57.2957795f;
        faseQuicada += 4.2f * deltaSegundos;
        alturaBola = RAIO_BOLA + 0.30f * fabsf(sinf(faseQuicada));
    }

    ultimoTempoAnimacao = tempoAtual;
}

void alternaIluminacao() {
    // Avanca pelo ciclo de tres modos de iluminacao.
    modoIluminacao = (modoIluminacao + 1) % 3;

    if (modoIluminacao == MODO_ESCURO)
        printf("Modo escuro: fontes apagadas e iluminacao ambiente reduzida.\n");
    else if (modoIluminacao == MODO_PONTUAL)
        printf("Iluminacao original: duas fontes pontuais neutras, sem focos direcionais.\n");
    else
        printf("Modo extra: tres spots direcionais, fachos conicos e luz de preenchimento.\n");
}

void usaFlat() {
    // Seleciona normais por face para destacar as facetas.
    sombreamentoSuave = 0;
    glShadeModel(GL_FLAT);
    if (quadric != NULL)
        gluQuadricNormals(quadric, GLU_FLAT);
    printf("Sombreamento FLAT ativado: superficies curvas com facetas visiveis.\n");
}

void usaSmooth() {
    // Interpola as normais para suavizar as superficies curvas.
    sombreamentoSuave = 1;
    glShadeModel(GL_SMOOTH);
    if (quadric != NULL)
        gluQuadricNormals(quadric, GLU_SMOOTH);
    printf("Sombreamento SMOOTH ativado: transicoes suaves de luz nas superficies curvas.\n");
}
