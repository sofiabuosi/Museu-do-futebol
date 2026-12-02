#include <GL/freeglut.h>
#include <stdio.h>
#include <stdlib.h>
#include "camera.h"
#include "scene.h"

static int largura = 1000;
static int altura = 700;

// Renderiza um frame com a projecao, a camera e a cena atualizadas.
void desenho() {
    // Limpa a imagem anterior e o buffer de profundidade antes de desenhar.
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    configuraProjecao(largura, altura);
    aplicaCamera();
    desenhaCena();

    // Apresenta o frame pronto na janela com double buffering.
    glutSwapBuffers();
}

// Atualiza a area de desenho e evita dimensoes zero ao redimensionar a janela.
void reshape(int w, int h) {
    largura = (w > 0) ? w : 1;
    altura = (h > 0) ? h : 1;
    glViewport(0, 0, largura, altura);
}

// Avanca a animacao e solicita outro frame enquanto a janela esta ociosa.
void idle() {
    atualizaAnimacao();
    glutPostRedisplay();
}

// Encaminha as teclas para os controles de camera, cena e animacao.
void teclado(unsigned char tecla, int x, int y) {
    (void)x;
    (void)y;

    switch (tecla)
    {
        case 'w':
        case 'W':
            moveFrente(0.35f);
            break;
        case 's':
        case 'S':
            moveFrente(-0.35f);
            break;
        case 'a':
        case 'A':
            moveLateral(-0.35f);
            break;
        case 'd':
        case 'D':
            moveLateral(0.35f);
            break;
        case 'q':
        case 'Q':
            moveVertical(0.30f);
            break;
        case 'e':
        case 'E':
            moveVertical(-0.30f);
            break;
        case 'f':
        case 'F':
            usaFlat();
            break;
        case 'g':
        case 'G':
            usaSmooth();
            break;
        case 'l':
        case 'L':
            alternaIluminacao();
            break;
        case 'p':
        case 'P':
            usaPerspectiva();
            break;
        case 'o':
        case 'O':
            usaOrtografica();
            break;
        case ' ':
            alternaAnimacao();
            break;
        case 27:
            // Encerra o loop para que o programa retorne ao terminal.
            glutLeaveMainLoop();
            break;
        default:
            break;
    }

    glutPostRedisplay();
}

// Usa as setas para ajustar a orientacao da camera.
void tecladoEspecial(int tecla, int x, int y) {
    (void)x;
    (void)y;

    switch (tecla)
    {
        case GLUT_KEY_LEFT:
            giraYaw(-4.0f);
            break;
        case GLUT_KEY_RIGHT:
            giraYaw(4.0f);
            break;
        case GLUT_KEY_UP:
            giraPitch(4.0f);
            break;
        case GLUT_KEY_DOWN:
            giraPitch(-4.0f);
            break;
        default:
            break;
    }

    glutPostRedisplay();
}

// Configura os estados iniciais do OpenGL e inicializa camera e cena.
void inicializa() {
    glClearColor(0.08f, 0.08f, 0.10f, 1.0f);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    inicializaCamera();
    inicializaCena();
}

// Exibe no terminal os controles disponiveis durante a execucao.
void imprimeComandos() {
    printf("Controles do Museu 3D:\n");
    printf("W/S: frente/tras (em O tambem aproxima/afasta o enquadramento)\n");
    printf("A/D: esquerda/direita | Q/E: subir/descer sem inclinar a camera\n");
    printf("Setas: girar a camera | P: perspectiva | O: ortografica\n");
    printf("F: Flat Shading (facetas) | G: Smooth Shading (suave)\n");
    printf("L: ciclar iluminacao: escuro -> duas fontes pontuais originais -> tres spots (modo extra)\n");
    printf("   Ao iniciar: modo escuro. Pressione L uma vez para as duas fontes originais e duas vezes para os tres spots.\n");
    printf("Espaco: iniciar/pausar a animacao | ESC: sair\n");
}

// Cria a janela, registra os callbacks e inicia o loop principal do FreeGLUT.
int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(largura, altura);
    glutCreateWindow("Museu do Futebol");
    // Faz o fechamento da janela retornar do loop principal normalmente.
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);

    inicializa();
    imprimeComandos();

    glutDisplayFunc(desenho);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(teclado);
    glutSpecialFunc(tecladoEspecial);
    glutIdleFunc(idle);
    glutMainLoop();

    printf("Museu encerrado.\n");
    return 0;
}
