#define _CRT_SECURE_NO_WARNINGS
#include<stdio.h>
#include<stdlib.h>
#include <GL/glut.h>
#include<math.h>
#include<time.h>
#include<windows.h>
#include <iostream>

// Laura Arteta
// Juan Acosta
// Jorge Ortega

#define PI 3.1416
#define TOTAL_PARTICULAS 200

GLuint texturaFondo;
GLuint texturaTierra;

// cámara movimiento
double camX = 0, camY = 2, camZ = 5;
double lookX = 0, lookY = 0, lookZ = 0;
float camSpeed = 0.1f;

int windowWidth = 1200, windowHeight = 900;

float anglMercurio = 0.0, anglVenus = 0.0, anglLuna = 0.0, anglTierra = 0.0;
float anglMarte = 0.0, anglJupiter = 0.0, anglSaturno = 0.0, anglUrano = 0.0, anglNeptuno = 0.0;
float anglLunas = 0.0;
float anglCometa = 0.0;
float windowsScale = 0.08f;

float masaSol = 1000, masaTierra = 200, masaMarte = 150, masaJupiter = 500;

GLfloat sx = 0.10, sy = 0.18, sz = 0.10;

float distanciaOrbita = 0.3f;
float escalaOrbita = 0.130f;

GLfloat sc[8] = {
    distanciaOrbita,
    escalaOrbita + distanciaOrbita,
    escalaOrbita * 2 + distanciaOrbita,
    escalaOrbita * 3 + distanciaOrbita,
    escalaOrbita * 4 + distanciaOrbita,
    escalaOrbita * 5 + distanciaOrbita,
    escalaOrbita * 6 + distanciaOrbita,
    escalaOrbita * 7 + distanciaOrbita
};

float distanciaMercurio = 0.387;
float distanciaVenus = 0.723;
float distanciaTierra = 1.000;
float distanciaMarte = 1.524;
float distanciaJupiter = 5.203;
float distanciaSaturno = 9.537;
float distanciaUrano = 19.191;
float distanciaNeptuno = 30.068;
float distanciaCometa = 4.0;

double ang = 2 * PI / 300;
double angular = 2 * PI / 50;

GLfloat negro[] = { 0.0f,0.0f,0.0f,1.0f };
GLfloat amarillo[] = { 0.7f,0.6f,0.0f,1.0f };
GLfloat ambiente[] = { 0.4f, 0.4f, 0.4f, 1.0f };
GLfloat difusa[] = { 1.0f, 0.9f, 0.6f, 1.0f };
GLfloat especular[] = { 1.0f, 1.0f, 0.8f, 1.0f };
GLfloat posicion[] = { 0.0f, 0.0f, 0.0f, 1.0f };

GLfloat sun_emission[] = { 1.0f, 0.8f, 0.2f, 1.0f };
float sunPulse = 0.0f;
float pulseDirection = 0.005f;

typedef struct {
    float x, y, z;
    float vx, vy, vz;
    float vida;
    float alpha;
    float desvanecer;
    float radio;
} particula;

particula Particula[TOTAL_PARTICULAS];
time_t t;


GLuint cargarTexturaBMP(const char* archivo) {
    FILE* f = fopen(archivo, "rb");
    if (!f) {
        printf("Error: No se pudo abrir el archivo %s\n", archivo);
        return 0;
    }

    unsigned char header[54];
    fread(header, 1, 54, f);

    int width = *(int*)&header[18];
    int height = *(int*)&header[22];
    int bitsPerPixel = *(short*)&header[28];
    int dataOffset = *(int*)&header[10];

    int rowSize = ((width * (bitsPerPixel / 8) + 3) / 4) * 4;
    int dataSize = rowSize * height;

    fseek(f, dataOffset, SEEK_SET);
    unsigned char* data = (unsigned char*)malloc(dataSize);
    fread(data, 1, dataSize, f);
    fclose(f);

    int bytesPerPixel = bitsPerPixel / 8;
    for (int i = 0; i < dataSize - 2; i += bytesPerPixel) {
        unsigned char temp = data[i];
        data[i] = data[i + 2];
        data[i + 2] = temp;
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLenum format = (bytesPerPixel == 4) ? GL_RGBA : GL_RGB;

    gluBuild2DMipmaps(GL_TEXTURE_2D, format, width, height, format, GL_UNSIGNED_BYTE, data);

    free(data);
    printf("Textura cargada: %dx%d, %d bpp (con mipmaps)\n", width, height, bitsPerPixel);
    return textureID;
}

void dibujarEsferaFondo(float radio) {
    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, texturaFondo);
    glColor3f(1.0f, 1.0f, 1.0f);

    glTranslatef(camX, camY, camZ);

    GLUquadricObj* esfera = gluNewQuadric();
    gluQuadricDrawStyle(esfera, GLU_FILL);
    gluQuadricNormals(esfera, GLU_SMOOTH);
    gluQuadricTexture(esfera, GL_TRUE);
    gluQuadricOrientation(esfera, GLU_INSIDE);

    gluSphere(esfera, radio, 64, 64);
    gluDeleteQuadric(esfera);

    glDepthMask(GL_TRUE);
    glPopAttrib();
    glPopMatrix();
}

float randomFloat(float min, float max) {
    return min + (float)(rand() / (double)(RAND_MAX) * (max - min));
}

void initParticles() {
    srand((unsigned)time(&t));
    for (int i = 0; i < TOTAL_PARTICULAS; i++) {
        Particula[i].radio = randomFloat(3.0f, 4.0f);
        float angulo = randomFloat(0, 2 * PI);
        Particula[i].x = cos(angulo) * Particula[i].radio;
        Particula[i].y = sin(angulo) * Particula[i].radio;
        Particula[i].z = randomFloat(-0.5f, 0.5f);
        Particula[i].vx = randomFloat(-0.01f, 0.01f);
        Particula[i].vy = randomFloat(-0.01f, 0.01f);
        Particula[i].vz = randomFloat(-0.01f, 0.01f);
        Particula[i].vida = 1.0f;
        Particula[i].alpha = 1.0f;
        Particula[i].desvanecer = randomFloat(0.002f, 0.008f);
    }
}

void drawParticles() {
    glDisable(GL_LIGHTING);
    glBegin(GL_POINTS);
    for (int i = 0; i < TOTAL_PARTICULAS; i++) {
        glColor4f(1.0, 1.0, 1.0, Particula[i].alpha);
        glVertex3f(Particula[i].x, Particula[i].y, Particula[i].z);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void updateParticles() {
    for (int i = 0; i < TOTAL_PARTICULAS; i++) {
        float ang = atan2(Particula[i].y, Particula[i].x) + 0.005f;
        float radio = sqrt(Particula[i].x * Particula[i].x + Particula[i].y * Particula[i].y);
        Particula[i].x = cos(ang) * radio;
        Particula[i].y = sin(ang) * radio;
        Particula[i].z += sin(glutGet(GLUT_ELAPSED_TIME) / 1000.0 + i) * 0.0005;
        Particula[i].vida -= Particula[i].desvanecer;
        if (Particula[i].vida < 0.0f) {
            Particula[i].vida = 1.0f;
            Particula[i].alpha = 1.0f;
            float newAngle = randomFloat(0, 2 * PI);
            Particula[i].x = cos(newAngle) * Particula[i].radio;
            Particula[i].y = sin(newAngle) * Particula[i].radio;
        }
    }
}

void initLight() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT1);

    GLfloat ambiente[] = { 0.3f, 0.3f, 0.35f, 1.0f };
    GLfloat difusa[] = { 1.0f, 0.95f, 0.8f, 1.0f };
    GLfloat especular[] = { 1.0f, 1.0f, 0.9f, 1.0f };

    glLightfv(GL_LIGHT1, GL_AMBIENT, ambiente);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, difusa);
    glLightfv(GL_LIGHT1, GL_SPECULAR, especular);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    GLfloat mat_specular[] = { 0.5f, 0.5f, 0.5f, 1.0f };
    GLfloat mat_shininess[] = { 50.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, mat_shininess);

    glShadeModel(GL_SMOOTH);  // Suavizado de iluminación

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);

    glEnable(GL_NORMALIZE);
}

void myinit()
{
    glClearColor(0.0, 0.0, 0.0, 0.0);
    glPointSize(1.0);
    glLineWidth(2.0);
    glShadeModel(GL_SMOOTH);

    // Cargar textura de fondo
    char* file = (char*)"C:/Users/Lau/Downloads/galaxia.bmp";
    char* fileTierra = (char*)"C:/Users/Lau/Downloads/tierra.bmp";

	texturaTierra = cargarTexturaBMP(fileTierra);
    texturaFondo = cargarTexturaBMP(file);
}


void reshape(int w, int h) {
    if (h == 0) h = 1;
    windowWidth = w;
    windowHeight = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)w / (GLfloat)h, 0.1, 500.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void orbita()
{
    for (int i = 0; i < 8; i++) {
        glPushMatrix();
        glRotatef(45, 0.6, 0.0, 0.0);
        glScalef(sc[i], sc[i], sc[i]);
        glDisable(GL_LIGHTING);
        glColor3f(1.0f, 1.0f, 1.0f);
        glLineWidth(0.5f);
        glBegin(GL_LINE_LOOP);
        double ang1 = 0.0;
        for (int j = 0; j < 300; j++) {
            glVertex2d(cos(ang1), sin(ang1));
            ang1 += ang;
        }
        glEnd();
        glEnable(GL_LIGHTING);
        glPopMatrix();
    }
}

void esfera(double radio, int longitud, int latitud)
{
    GLUquadricObj* q = gluNewQuadric();
    gluQuadricDrawStyle(q, GLU_FILL);
    gluQuadricNormals(q, GLU_SMOOTH);
    gluQuadricTexture(q, GL_TRUE);
    gluSphere(q, radio, longitud, latitud);
    gluDeleteQuadric(q);
}

void drawSun() {
    sunPulse += pulseDirection;
    if (sunPulse > 0.2f || sunPulse < 0.0f) {
        pulseDirection = -pulseDirection;
    }
    float currentPulse = 1.0f + sunPulse;
    GLfloat dynamic_emission[] = {
        sun_emission[0] * currentPulse,
        sun_emission[1] * currentPulse,
        sun_emission[2] * currentPulse,
        1.0f
    };
    glPushMatrix();
    glMaterialfv(GL_FRONT, GL_EMISSION, dynamic_emission);
    glColor3f(1.0f, 0.8f, 0.2f);
    glutSolidSphere(0.8f, 40, 40);
    glPopMatrix();
}

void jupiterMoons() {
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        float inclinacion = i * 30.0f;
        glRotatef(inclinacion, 1.0, 0.0, 0.0);
        glRotatef(anglLunas + i * 72, 0.0, 1.0, 0.0);
        glTranslatef(1.5 + i * 0.15, 0.0, 0.0);
        glColor3f(0.8, 0.8, 0.7);
        glScalef(0.1, 0.1, 0.1);
        esfera(1, 50, 50);
        glPopMatrix();
    }
}

void saturnRings(float distance) {
    for (int i = 0; i < 150; i++) {
        glPushMatrix();
        glRotatef(anglLunas + i * 5, 0.0, 3.0, -1);
        glTranslatef(distance, 0.0, 0.0);
        glColor3f(0.8, 0.8, 0.7);
        glScalef(0.1, 0.1, 0.1);
        esfera(1, 50, 50);
        glPopMatrix();
    }
}

void draw(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Configurar cámara
    gluLookAt(camX, camY, camZ, lookX, lookY, lookZ, 0.0, 1.0, 0.0);

    // Dibujar esfera de fondo (skybox)
    dibujarEsferaFondo(10.0f);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);

    glPushMatrix();

    // Órbitas y Sol
    glPushMatrix();
    orbita();
    glScalef(sx, sy, sz);
    glLightfv(GL_LIGHT1, GL_POSITION, posicion);
    drawSun();
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, negro);
    glPopMatrix();

    glScalef(0.2, 0.2, 0.2);

    // Mercurio
    glPushMatrix();
    glRotatef(anglMercurio, 0.0, 1.0, -1);
    glTranslatef(1.5, 0.0, 0.0);
    glColor3f(1.0, 0.9, 0.0);
    glScalef(0.08, 0.08, 0.08);
    esfera(1, 50, 50);
    glPopMatrix();

    // Venus
    glPushMatrix();
    glRotatef(anglVenus, 0.0, 1.0, -1);
    glTranslatef(2.15, 0.0, 0.0);
    glColor3f(0.9, 0.1, 0.0);
    glScalef(0.1, 0.1, 0.1);
    esfera(1, 50, 50);
    glPopMatrix();

    // Tierra
    glPushMatrix();
    glRotatef(anglTierra, 0.0, 1.0, -1);
    glTranslatef(2.8, 0.0, 0.0);
    glColor3f(0.1, 0.5, 0.8);
    glScalef(0.15, 0.15, 0.15);
    esfera(1, 50, 50);

    // Luna
    glPushMatrix();
    glRotatef(anglLuna, 0.0, 5.0, -1);
    glTranslatef(2.8, 0.0, 0.0);
    glColor3f(1, 1, 1);
    glRotatef(15, 1.0, 0.0, 0.0);
    glScalef(0.3, 0.3, 0.3);
    esfera(1, 50, 50);
    glPopMatrix();
    glPopMatrix();

    // Marte
    glPushMatrix();
    glRotatef(anglMarte, 0.0, 1.0, -1);
    glTranslatef(3.45, 0.0, 0.0);
    glColor3f(1, 0.0, 0.0);
    glScalef(0.13, 0.13, 0.13);
    esfera(1, 50, 50);
    glPopMatrix();

    // Júpiter
    glPushMatrix();
    glRotatef(anglJupiter, 0.0, 1.0, -1);
    glTranslatef(4.1, 0.0, 0.0);
    glColor3f(0.8, 0.3, 0.0);
    glScalef(0.28, 0.28, 0.28);
    esfera(1, 50, 50);
    jupiterMoons();
    glPopMatrix();

    // Saturno
    glPushMatrix();
    glRotatef(anglSaturno, 0.0, 1.0, -1);
    glTranslatef(4.8, 0.0, 0.0);
    glColor3f(0.8, 0.5, 0.0);
    glScalef(0.23, 0.23, 0.23);
    esfera(1, 50, 50);
    saturnRings(2);
    saturnRings(2.2f);
    glPopMatrix();

    // Urano
    glPushMatrix();
    glRotatef(anglUrano, 0.0, 1.0, -1);
    glTranslatef(5.4, 0.0, 0.0);
    glColor3f(0.0, 0.3, 0.7);
    glScalef(0.17, 0.17, 0.17);
    esfera(1, 50, 50);
    glPopMatrix();

    // Neptuno
    glPushMatrix();
    glRotatef(anglNeptuno, 0.0, 1.0, -1);
    glTranslatef(6, 0.0, 0.0);
    glColor3f(0.0, 0.0, 1.0);
    glScalef(0.17, 0.17, 0.17);
    esfera(1, 50, 50);
    glPopMatrix();

    // Cometa
    glPushMatrix();
    glRotatef(anglCometa, 0.0, 6.0, -1);
    glTranslatef(4, 0.0, 0.0);
    glColor3f(1.0, 1.0, 1.0);
    glScalef(0.05, 0.05, 0.05);
    esfera(1, 50, 50);
    glPopMatrix();

    drawParticles();

    glPopMatrix();

    glutSwapBuffers();
}


void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        // Movimiento de cámara en X
    case 'd': case 'D':
        camX += camSpeed;
        break;
    case 'a': case 'A':
        camX -= camSpeed;
        break;

        // Movimiento de cámara en Y (altura)
    case 'q': case 'Q':
        camY += camSpeed;
        break;
    case 'e': case 'E':
        camY -= camSpeed;
        break;

        // Movimiento de cámara en Z (profundidad)
    case 'w': case 'W':
        camZ -= camSpeed;
        break;
    case 's': case 'S':
        camZ += camSpeed;
        break;

        // Mover punto de mira en X
    case 'l': case 'L':
        lookX += camSpeed;
        break;
    case 'j': case 'J':
        lookX -= camSpeed;
        break;

        // Mover punto de mira en Y
    case 'u': case 'U':
        lookY += camSpeed;
        break;
    case 'o': case 'O':
        lookY -= camSpeed;
        break;

        // Mover punto de mira en Z
    case 'i': case 'I':
        lookZ -= camSpeed;
        break;
    case 'k': case 'K':
        lookZ += camSpeed;
        break;

        // Reset cámara
    case 'r': case 'R':
        camX = 0; camY = 2; camZ = 5;
        lookX = 0; lookY = 0; lookZ = 0;
        break;

        // Velocidad de cámara
    case '+':
        camSpeed += 0.05f;
        break;
    case '-':
        camSpeed -= 0.05f;
        if (camSpeed < 0.01f) camSpeed = 0.01f;
        break;

        // Salir
    case 27: // ESC
        exit(0);
        break;
    }
    glutPostRedisplay();
}

void flechas(int key, int x, int y) {
    switch (key) {
    case GLUT_KEY_RIGHT:
        camX += camSpeed;
        lookX += camSpeed;
        break;
    case GLUT_KEY_LEFT:
        camX -= camSpeed;
        lookX -= camSpeed;
        break;
    case GLUT_KEY_UP:
        camZ -= camSpeed;
        lookZ -= camSpeed;
        break;
    case GLUT_KEY_DOWN:
        camZ += camSpeed;
        lookZ += camSpeed;
        break;
    case GLUT_KEY_PAGE_UP:
        camY += camSpeed;
        lookY += camSpeed;
        break;
    case GLUT_KEY_PAGE_DOWN:
        camY -= camSpeed;
        lookY -= camSpeed;
        break;
    }
    glutPostRedisplay();
}

double lastTime = 0.0;
double G = 0.0003;

void update(int value) {
    double tiempo = glutGet(GLUT_ELAPSED_TIME) / 1000.0;
    double dt = tiempo - lastTime;
    if (lastTime == 0.0) dt = 3600 / 1000 * 24 / 1000;
    lastTime = tiempo;

    updateParticles();

    auto calcVelAng = [&](double r, double M) {
        if (r <= 0.0) return 0.0;
        double v = sqrt(G * M / r);
        double w = v / r;
        return w * (180.0 / PI) * dt;
        };

    anglMercurio += calcVelAng(distanciaMercurio, masaSol);
    anglVenus += calcVelAng(distanciaVenus, masaSol);
    anglTierra += calcVelAng(distanciaTierra, masaSol);
    anglMarte += calcVelAng(distanciaMarte, masaSol);
    anglJupiter += calcVelAng(distanciaJupiter, masaSol);
    anglSaturno += calcVelAng(distanciaSaturno, masaSol);
    anglUrano += calcVelAng(distanciaUrano, masaSol);
    anglNeptuno += calcVelAng(distanciaNeptuno, masaSol);
    anglLuna += calcVelAng(0.2, masaTierra);
    anglCometa += calcVelAng(distanciaCometa, masaSol);

    if (anglMercurio > 360) anglMercurio -= 360;
    if (anglVenus > 360) anglVenus -= 360;
    if (anglTierra > 360) anglTierra -= 360;
    if (anglMarte > 360) anglMarte -= 360;
    if (anglJupiter > 360) anglJupiter -= 360;
    if (anglSaturno > 360) anglSaturno -= 360;
    if (anglUrano > 360) anglUrano -= 360;
    if (anglNeptuno > 360) anglNeptuno -= 360;
    if (anglLuna > 360) anglLuna -= 360;
    if (anglCometa > 360) anglCometa -= 360;

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("Sistema Solar");

    initLight();
    myinit();
    initParticles();

    glutDisplayFunc(draw);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(flechas);
    glutTimerFunc(25, update, 0);

    printf("\n=== CONTROLES ===\n");
    printf("WASD: Mover camara\n");
    printf("Q/E: Subir/Bajar camara\n");
    printf("Flechas: Mover camara + punto de mira\n");
    printf("PageUp/PageDown: Subir/Bajar todo\n");
    printf("J/L: Mover punto de mira en X\n");
    printf("U/O: Mover punto de mira en Y\n");
    printf("I/K: Mover punto de mira en Z\n");
    printf("+/-: Cambiar velocidad\n");
    printf("R: Reset camara\n");
    printf("ESC: Salir\n");

    glutMainLoop();
    return 0;
}