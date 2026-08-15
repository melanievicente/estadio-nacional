#include <windows.h>
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265358979323846f
#define D2R(theta) ((theta) * PI / 180.0f)

//CONFIGURACION GENERAL DEL SISTEMA

int winW = 1280, winH = 720;
float camX = 0.0f, camY = 1.75f, camZ = 60.0f;
float camYaw = 180.0f, camPitch = 0.0f;
int mouseCap = 0;
int isFS = 0;
int mostrarPublico = 1;
int enModoTunel = 0;

#define TRACK_A 48.0f
#define TRACK_B 34.0f
#define FILAS_DEF 40
#define ROW_D 0.95f
#define ROW_H 0.42f
#define NUM_VOMITOS 26
#define TUNNEL_EXT 4.0f
#define TUNNEL_DIST 12.0f

#define EXT_TOWER_H 40.0f + (FILAS_DEF * 0.5f)
#define EXT_TOWER_R 0.7f
#define numExteriorTowers 6

typedef struct {
    float x, z;
} TowerPos;

TowerPos extTowerPositions[numExteriorTowers];

//FUNCIONES GEOMETRICAS COMPACTAS
static void c3i(int r, int g, int b) {
    glColor3f(r / 255.0f, g / 255.0f, b / 255.0f);
}

static void box(float x0, float y0, float z0, float x1, float y1, float z1) {
    glBegin(GL_QUADS);
    /* Frontal */
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(x0, y0, z1); glVertex3f(x1, y0, z1); glVertex3f(x1, y1, z1); glVertex3f(x0, y1, z1);
    /* Trasera */
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(x0, y0, z0); glVertex3f(x0, y1, z0); glVertex3f(x1, y1, z0); glVertex3f(x1, y0, z0);
    /* Izquierda */
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(x0, y0, z0); glVertex3f(x0, y0, z1); glVertex3f(x0, y1, z1); glVertex3f(x0, y1, z0);
    /* Derecha */
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(x1, y0, z0); glVertex3f(x1, y1, z0); glVertex3f(x1, y1, z1); glVertex3f(x1, y0, z1);
    /* Superior */
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(x0, y1, z1); glVertex3f(x1, y1, z1); glVertex3f(x1, y1, z0); glVertex3f(x0, y1, z0);
    /* Inferior */
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(x0, y0, z0); glVertex3f(x1, y0, z0); glVertex3f(x1, y0, z1); glVertex3f(x0, y0, z1);
    glEnd();
}

static void floor2d(float x0, float z0, float x1, float z1, float h) {
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(x0, h, z0); glVertex3f(x0, h, z1); glVertex3f(x1, h, z1); glVertex3f(x1, h, z0);
    glEnd();
}

// ==========================================================
//ARQUITECTURA DETALLADA DE UNA BUTACA
// ==========================================================

static void drawRealSeat(float x, float y, float z, float rot, float r, float g, float b) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotated(rot, 0.0, 1.0, 0.0);

    glColor3f(0.12f, 0.12f, 0.12f);
    box(-0.04f, 0.0f, -0.04f, 0.04f, 0.11f, 0.04f);

    glColor3f(r, g, b);
    box(-0.23f, 0.11f, -0.21f, 0.23f, 0.15f, 0.21f);

    glPushMatrix();
    glTranslatef(0.0f, 0.15f, -0.19f);
    glRotated(-7.0, 1.0, 0.0, 0.0);
    box(-0.23f, 0.0f, -0.04f, 0.23f, 0.36f, 0.0f);
    glPopMatrix();

    glPopMatrix();
}

// ==========================================================
//PÚBLICO
// ==========================================================
static void drawSpectator(float x, float y, float z, float rot, int id, int enPasillo) {
    // Probabilidad de ocupación (92% lleno)
    int isOccupied = (id * 101) % 100;
    if (isOccupied > 92) return;

    // Determinar la postura (0=Sentado, 1=Parado normal, 2=Celebrando)
    int pose = (id * 23) % 3;

    // Si están en pasillo o escalera, los obligamos a pararse o celebrar (nunca sentarse)
    if (enPasillo) {
        pose = 1 + (id % 2);
    }

    glPushMatrix();

    // Posicionado exactamente en el centro de su asiento
    glTranslatef(x, y + 0.11f, z);
    glRotated(rot, 0.0, 1.0, 0.0);

    // Paleta de colores y ropa
    int shirtType = (id * 137) % 100;
    int isPeruShirt = 0;
    float rT, gT, bT; // Color Torso

    if (shirtType < 30) {
        rT = 0.95f; gT = 0.95f; bT = 0.95f; // Blanca pura
    } else if (shirtType < 65) {
        rT = 0.95f; gT = 0.95f; bT = 0.95f; isPeruShirt = 1; // Camiseta de Perú
    } else if (shirtType < 90) {
        rT = 0.85f; gT = 0.1f; bT = 0.1f; // Roja pura
    } else {
        rT = 0.15f; gT = 0.15f; bT = 0.2f; // Casaca oscura
    }

    float rP = 0.2f, gP = 0.2f, bP = 0.25f; // Pantalón Jean Oscuro
    if ((id * 31) % 2 == 0) { rP = 0.6f; gP = 0.6f; bP = 0.6f; } // Pantalón Claro

    int skinType = (id * 17) % 3;
    float rS, gS, bS; // Color de Piel
    if (skinType == 0) { rS = 0.85f; gS = 0.70f; bS = 0.55f; } // Claro
    else if (skinType == 1) { rS = 0.65f; gS = 0.45f; bS = 0.30f; } // Mestizo
    else { rS = 0.40f; gS = 0.25f; bS = 0.15f; } // Oscuro

    int hairType = (id * 43) % 4;


    // CONSTRUCCIÓN DEL CUERPO SEGÚN EL ESTADO

    if (pose == 0) {
        // ESTADO 0: Sentado

        // Torso
        glColor3f(rT, gT, bT);
        box(-0.14f, 0.0f, -0.1f, 0.14f, 0.35f, 0.1f);
        if (isPeruShirt) { // Franja de Perú sentado
            c3i(210, 30, 40); glPushMatrix(); glTranslatef(0.0f, 0.175f, 0.101f); glRotated(-40.0, 0.0, 0.0, 1.0); box(-0.04f, -0.2f, 0.0f, 0.04f, 0.2f, 0.01f); glPopMatrix();
        }

        // Piernas dobladas
        glColor3f(rP, gP, bP);
        box(-0.13f, 0.0f, 0.0f, -0.02f, 0.1f, 0.22f); box(0.02f, 0.0f, 0.0f, 0.13f, 0.1f, 0.22f);
        box(-0.13f, -0.11f, 0.12f, -0.02f, 0.1f, 0.22f); box(0.02f, -0.11f, 0.12f, 0.13f, 0.1f, 0.22f);

        // Brazos a los lados
        glColor3f(rS, gS, bS);
        box(-0.21f, 0.05f, -0.06f, -0.15f, 0.3f, 0.06f); box(0.15f, 0.05f, -0.06f, 0.21f, 0.3f, 0.06f);

        // Cabeza
        box(-0.09f, 0.35f, -0.09f, 0.09f, 0.53f, 0.09f);

        // Rostro Sentado
        float fZ = 0.091f;
        c3i(20, 20, 20); box(-0.05f, 0.46f, fZ, -0.02f, 0.48f, fZ + 0.01f); box(0.02f, 0.46f, fZ, 0.05f, 0.48f, fZ + 0.01f); // Ojos
        glColor3f(rS * 0.8f, gS * 0.8f, bS * 0.8f); box(-0.015f, 0.41f, fZ, 0.015f, 0.45f, fZ + 0.02f); // Nariz
        c3i(50, 20, 20); box(-0.04f, 0.38f, fZ, 0.04f, 0.39f, fZ + 0.01f); // Boca

        // Pelo
        if (hairType != 3) {
            if (hairType == 0) c3i(25, 25, 25); else if (hairType == 1) c3i(75, 38, 12); else c3i(204, 153, 25);
            box(-0.1f, 0.5f, -0.1f, 0.1f, 0.57f, 0.1f);
        }

    } else {
        // ESTADO 1 y 2: Parados (Relajados o Celebrando)

        // Los movemos un poquito hacia adelante (+Z) para que estén parados frente al respaldar de su butaca
        glTranslatef(0.0f, 0.0f, 0.25f);

        // Torso erguido
        glColor3f(rT, gT, bT);
        box(-0.14f, 0.25f, -0.08f, 0.14f, 0.6f, 0.08f);
        if (isPeruShirt) { // Franja de Perú parado
            c3i(210, 30, 40); glPushMatrix(); glTranslatef(0.0f, 0.425f, 0.081f); glRotated(-40.0, 0.0, 0.0, 1.0); box(-0.04f, -0.2f, 0.0f, 0.04f, 0.2f, 0.01f); glPopMatrix();
        }

        // Piernas rectas bajando hasta el piso (-0.11f)
        glColor3f(rP, gP, bP);
        box(-0.13f, -0.11f, -0.08f, -0.02f, 0.25f, 0.08f);
        box(0.02f, -0.11f, -0.08f, 0.13f, 0.25f, 0.08f);

        // Brazos según postura
        glColor3f(rS, gS, bS);
        if (pose == 2) { // Brazos alzados gritando un gol
            box(-0.21f, 0.45f, -0.06f, -0.15f, 0.8f, 0.06f);
            box(0.15f, 0.45f, -0.06f, 0.21f, 0.8f, 0.06f);
        } else { // Brazos relajados a los lados
            box(-0.21f, 0.25f, -0.06f, -0.15f, 0.55f, 0.06f);
            box(0.15f, 0.25f, -0.06f, 0.21f, 0.55f, 0.06f);
        }

        // Cabeza más alta
        box(-0.09f, 0.6f, -0.09f, 0.09f, 0.78f, 0.09f);

        // Rostro Parado
        float fZ = 0.091f;
        c3i(20, 20, 20); box(-0.05f, 0.71f, fZ, -0.02f, 0.73f, fZ + 0.01f); box(0.02f, 0.71f, fZ, 0.05f, 0.73f, fZ + 0.01f); // Ojos
        glColor3f(rS * 0.8f, gS * 0.8f, bS * 0.8f); box(-0.015f, 0.66f, fZ, 0.015f, 0.7f, fZ + 0.02f); // Nariz
        c3i(50, 20, 20); box(-0.04f, 0.63f, fZ, 0.04f, 0.64f, fZ + 0.01f); // Boca

        // Pelo
        if (hairType != 3) {
            if (hairType == 0) c3i(25, 25, 25); else if (hairType == 1) c3i(75, 38, 12); else c3i(204, 153, 25);
            box(-0.1f, 0.75f, -0.1f, 0.1f, 0.82f, 0.1f);
        }
    }

    glPopMatrix();
}

// ==========================================================
//CONTROLADOR DE TECLADO
// ==========================================================

#define SPD 0.65f
#define TSP 2.8f

static void keyboard(unsigned char k, int x, int y) {
    (void)x; (void)y;
    float yr = D2R(camYaw);
    float fx = sinf(yr), fz = -cosf(yr);
    float sx = cosf(yr), sz = sinf(yr);

    // GUARDAR ESTADO PREVIO PARA COLISIONES
    float oldCamX = camX;
    float oldCamZ = camZ;
    float currentFloorY = camY - 1.75f;
    int isWalking = 0;

    switch (k) {
        case 'w': case 'W': camX += fx * SPD; camZ += fz * SPD; isWalking = 1; break;
        case 's': case 'S': camX -= fx * SPD; camZ -= fz * SPD; isWalking = 1; break;
        case 'a': case 'A': camX -= sx * SPD; camZ -= sz * SPD; isWalking = 1; break;
        case 'd': case 'D': camX += sx * SPD; camZ += sz * SPD; isWalking = 1; break;
        case 'q': case 'Q': camY += SPD; break;
        case 'e': case 'E': camY -= SPD; break;
        case '1': case '2': case '3': case '4': {
            // Detecta matemáticamente si estás parado adentro del pasillo/cabina de algún ascensor
            int enAscensorOriente = (camX > 9.0f && camX < 15.0f && camZ > 86.0f && camZ < 92.0f);
            int enAscensorOccidente = (camX > 9.0f && camX < 15.0f && camZ > -92.0f && camZ < -86.0f);

            if (enAscensorOriente || enAscensorOccidente) {
                // Alturas de tu estadio: Piso, Nivel 1, Nivel 2, Nivel 3
                float alturasPalcos[] = {1.75f, 18.5f + 1.75f, 21.5f + 1.75f, 24.5f + 1.75f};
                int pisoSeleccionado = k - '1';

                camY = alturasPalcos[pisoSeleccionado]; // Subimos el ascensor

                // Si elegiste subir (2, 3 o 4), te empujamos un poquito hacia adelante para que salgas al pasillo VIP
                if (pisoSeleccionado > 0) {
                    if (enAscensorOriente) camZ = 85.0f;
                    if (enAscensorOccidente) camZ = -85.0f;
                } else {
                    // Si presionas 1 para bajar, te dejamos en la calle
                    if (enAscensorOriente) camZ = 92.0f;
                    if (enAscensorOccidente) camZ = -92.0f;
                }
            } else {
                // Si presionas los números pero NO estás adentro del ascensor,
                // funcionan como las cámaras rápidas originales
                if (k == '1') { camX = 0.0f;  camY = 1.75f;  camZ = 0.0f;  camYaw = 180.0f; camPitch = 0.0f; }
                if (k == '2') { camX = 130.0f; camY = 2.0f;   camZ = 0.0f;  camYaw = -90.0f; camPitch = 15.0f; }
                if (k == '3') { camX = 100.0f; camY = 30.0f;  camZ = 0.0f;  camYaw = -90.0f; camPitch = 0.0f; }
                if (k == '4') { camX = 0.0f;  camY = 220.0f; camZ = 0.1f;  camYaw = 180.0f; camPitch = -89.0f; }
            }
            break;
        }
        case 'p': case 'P':
            mostrarPublico = !mostrarPublico;
            break;
        case 'f': case 'F':
            isFS = !isFS; if (isFS) glutFullScreen(); else { glutReshapeWindow(winW, winH); glutPositionWindow(50, 40); }
            break;
        case 27:
            if (mouseCap) { mouseCap = 0; glutSetCursor(GLUT_CURSOR_INHERIT); } else exit(0); break;
    }

    if (camPitch >= -85.0f) {
        float radiusGapX = TRACK_A + 10.5f;
        float radiusGapZ = TRACK_B + 10.5f;
        float angRad = atan2f(camZ * radiusGapX, camX * radiusGapZ);
        float angDeg = angRad * 180.0f / PI;
        if (angDeg < 0.0f) angDeg += 360.0f;

        float distAnilloInicio = sqrtf(powf(radiusGapX * cosf(angRad), 2) + powf(radiusGapZ * sinf(angRad), 2));
        float distAnilloFin    = distAnilloInicio + (FILAS_DEF * ROW_D);
        float distJugador      = sqrtf(camX * camX + camZ * camZ);
        float targetFloorY = 0.0f;

        if (distJugador >= distAnilloInicio && distJugador <= distAnilloFin) {
            float prof = distJugador - distAnilloInicio;
            int filaActual = (int)(prof / ROW_D);

            int enEntradaBaja = 0;
            float angulosEntradas[6] = { 45.0f, 90.0f, 135.0f, 180.0f, 225.0f, 315.0f };

            // COLISIÓN EXACTA BASADA EN VECTORES DE LA GEOMETRÍA
            for (int e = 0; e < 6; e++) {
                float anguloCentro = angulosEntradas[e];
                float a = D2R(anguloCentro);

                float cx_in = radiusGapX * cosf(a);
                float cz_in = radiusGapZ * sinf(a);
                float cx_out = (radiusGapX + 9.0f * ROW_D) * cosf(a);
                float cz_out = (radiusGapZ + 9.0f * ROW_D) * sinf(a);

                float dx = cx_out - cx_in;
                float dz = cz_out - cz_in;
                float dist = sqrtf(dx*dx + dz*dz);

                float fX = dx / dist;
                float fZ = dz / dist;
                float rX = fZ;
                float rZ = -fX;

                float vX = camX - cx_in;
                float vZ = camZ - cz_in;

                float profundidad = vX * fX + vZ * fZ;
                float lateral     = vX * rX + vZ * rZ;

                float margenAncho = (anguloCentro == 180.0f) ? 4.0f : 2.5f;
                float a_izq = D2R(anguloCentro - margenAncho);
                float a_der = D2R(anguloCentro + margenAncho);
                float x_izq = radiusGapX * cosf(a_izq); float z_izq = radiusGapZ * sinf(a_izq);
                float x_der = radiusGapX * cosf(a_der); float z_der = radiusGapZ * sinf(a_der);
                float anchoReal = sqrtf(powf(x_der - x_izq, 2) + powf(z_der - z_izq, 2));
                float w = (anchoReal / 2.0f) + 0.1f;

                float zonaSegura = w - 0.4f;

                if (profundidad > -2.0f && profundidad < (dist + 35.0f) && fabs(lateral) < zonaSegura) {
                    enEntradaBaja = 1;
                    break;
                }
            }

            if (!enEntradaBaja) {
                int dentroDeVomito = 0;
                float angulosEscape[16] = {
                    11.25f, 33.75f, 56.25f, 78.75f, 101.25f, 123.75f, 146.25f, 168.75f,
                    191.25f, 213.75f, 236.25f, 258.75f, 281.25f, 303.75f, 326.25f, 348.75f
                };

                for (int v = 0; v < 16; v++) {
                    if (fabs(angDeg - angulosEscape[v]) < 5.0f) {

                        if (v % 2 == 0) {
                            float hSup = 0.1f + 27 * ROW_H;
                            float hInf = 0.1f + 6 * ROW_H;
                            float hMid = (hSup + hInf) / 2.0f;
                            float pZ = 1.8f;
                            float zDescanso = pZ + 9.5f;

                            float local_z_sup = prof - (27 * ROW_D);
                            float inicioInferior = -(21.0f * ROW_D);

                            if (local_z_sup > inicioInferior - 2.0f && local_z_sup < zDescanso + 15.0f) {
                                if (camY > hMid + 1.2f) {
                                    if (local_z_sup <= pZ) targetFloorY = hSup;
                                    else if (local_z_sup < zDescanso) {
                                        float progreso = (local_z_sup - pZ) / (zDescanso - pZ);
                                        targetFloorY = hSup - progreso * (hSup - hMid);
                                    } else targetFloorY = hMid;
                                }
                                else if (camY > hInf + 1.2f) {
                                    if (local_z_sup >= zDescanso) targetFloorY = hMid;
                                    else if (local_z_sup > pZ) {
                                        float progreso = (zDescanso - local_z_sup) / (zDescanso - pZ);
                                        targetFloorY = hMid - progreso * (hMid - hInf);
                                    } else targetFloorY = hInf;
                                }
                                else {
                                    if (local_z_sup <= pZ) targetFloorY = hInf;
                                    else if (local_z_sup < zDescanso) {
                                        float progreso = (local_z_sup - pZ) / (zDescanso - pZ);
                                        targetFloorY = hInf - progreso * hInf;
                                    } else targetFloorY = 0.0f;
                                }
                                dentroDeVomito = 1;
                                break;
                            }
                        } else {
                            float hArriba = 0.1f + 15 * ROW_H;
                            float local_z = prof - (15 * ROW_D);
                            float pZ = 1.8f;
                            float profEscalera = 9.0f;

                            if (local_z > -2.0f && local_z < pZ + profEscalera + 15.0f) {
                                if (local_z <= pZ) targetFloorY = hArriba;
                                else if (local_z <= pZ + profEscalera) {
                                    float progreso = (local_z - pZ) / profEscalera;
                                    targetFloorY = hArriba * (1.0f - progreso);
                                } else targetFloorY = 0.0f;
                                dentroDeVomito = 1;
                                break;
                            }
                        }
                    }
                }

                if (!dentroDeVomito && filaActual >= 0 && filaActual < FILAS_DEF) {
                    targetFloorY = 0.1f + filaActual * ROW_H;
                }
            }
        } else if (distJugador > distAnilloFin) {
            targetFloorY = 0.0f;
        }

        // COLISIÓN DE PAREDES Y GRAVEDAD
        if (isWalking) {
            float difSubida = targetFloorY - currentFloorY;

            // Impide traspasar muros o escalones muy altos
            if (difSubida > 1.2f) {
                camX = oldCamX;
                camZ = oldCamZ;
                targetFloorY = currentFloorY;
            }

            // Solo aplica gravedad si estás relativamente cerca del piso
            if (camY < targetFloorY + 4.0f) {
                camY = targetFloorY + 1.75f;
            }
        }
    }
    glutPostRedisplay();
}


static void specialKey(int k, int x, int y) {
    (void)x; (void)y;
    switch (k) {
        case GLUT_KEY_LEFT:  camYaw -= TSP; break;
        case GLUT_KEY_RIGHT: camYaw += TSP; break;
        case GLUT_KEY_UP:    camPitch += TSP; if (camPitch > 85.0f) camPitch = 85.0f; break;
        case GLUT_KEY_DOWN:  camPitch -= TSP; if (camPitch < -89.5f) camPitch = -89.5f; break;
    }
    glutPostRedisplay();
}

static void passiveMotion(int x, int y) {
    if (!mouseCap) return;
    int cx = winW / 2, cy = winH / 2;
    if (x == cx && y == cy) return;
    camYaw += (x - cx) * 0.15f; camPitch -= (y - cy) * 0.15f;
    if (camPitch > 85.0f) camPitch = 85.0f;
    if (camPitch < -89.5f) camPitch = -89.5f;
    glutWarpPointer(cx, cy); glutPostRedisplay();
}

static void mouseClick(int btn, int state, int x, int y) {
    (void)x; (void)y;
    if (btn == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        mouseCap = 1; glutSetCursor(GLUT_CURSOR_NONE); glutWarpPointer(winW / 2, winH / 2);
    }
}

static void reshape(int w, int h) {
    if (h == 0) h = 1;
    winW = w;
    winH = h;
    glViewport(0, 0, w, h); glMatrixMode(GL_PROJECTION); glLoadIdentity();

    gluPerspective(45.0, (double)w / h, 1.0, 900.0);
    glMatrixMode(GL_MODELVIEW);
}

static void drawTunnelExitPortico(float w, float hTecho) {
    c3i(100, 100, 105);
    // Marco exterior (puerta)
    box(-w - 0.2f, 0.0f, 0.0f, -w, hTecho, 0.1f);      // Izq
    box(w, 0.0f, 0.0f, w + 0.2f, hTecho, 0.1f);        // Der
    box(-w, hTecho - 0.2f, 0.0f, w, hTecho, 0.1f);     // Sup
}

// ==========================================================
//VIGAS Y CABLES
// ==========================================================
static void drawBeam(float x1, float y1, float z1, float x2, float y2, float z2, float thickness, int r, int g, int b) {
    float dx = x2 - x1, dy = y2 - y1, dz = z2 - z1;
    float length = sqrtf(dx*dx + dy*dy + dz*dz);
    if (length < 0.001f) return;

    c3i(r, g, b);
    glPushMatrix();
    glTranslatef(x1, y1, z1);

    float yaw = atan2f(dx, dz) * 180.0f / PI;
    float pitch = asinf(dy / length) * -180.0f / PI;

    glRotated(yaw, 0.0, 1.0, 0.0);
    glRotated(pitch, 1.0, 0.0, 0.0);

    float t2 = thickness / 2.0f;
    box(-t2, -t2, 0.0f, t2, t2, length);
    glPopMatrix();
}

// ==========================================================
//PIRÁMIDES
// ==========================================================
static void drawRoofPyramid(float cx, float cz, float dirX, float dirZ, float h_base, float apex_h, float width, float depth, int r, int g, int b) {
    c3i(r, g, b);
    float pX = -dirZ, pZ = dirX; // Vector perpendicular
    float hw = width / 2.0f, hd = depth / 2.0f;

    float p1x = cx + dirX * hd - pX * hw, p1z = cz + dirZ * hd - pZ * hw;
    float p2x = cx + dirX * hd + pX * hw, p2z = cz + dirZ * hd + pZ * hw;
    float p3x = cx - dirX * hd + pX * hw, p3z = cz - dirZ * hd + pZ * hw;
    float p4x = cx - dirX * hd - pX * hw, p4z = cz - dirZ * hd - pZ * hw;

    glBegin(GL_TRIANGLES);
    glNormal3f(dirX, 0.5f, dirZ);
    glVertex3f(p1x, h_base, p1z); glVertex3f(p2x, h_base, p2z); glVertex3f(cx, apex_h, cz);
    glNormal3f(-dirX, 0.5f, -dirZ);
    glVertex3f(p3x, h_base, p3z); glVertex3f(p4x, h_base, p4z); glVertex3f(cx, apex_h, cz);
    glNormal3f(-pX, 0.5f, -pZ);
    glVertex3f(p4x, h_base, p4z); glVertex3f(p1x, h_base, p1z); glVertex3f(cx, apex_h, cz);
    glNormal3f(pX, 0.5f, pZ);
    glVertex3f(p2x, h_base, p2z); glVertex3f(p3x, h_base, p3z); glVertex3f(cx, apex_h, cz);
    glEnd();
}

// ==========================================================
// TECHO
// ==========================================================
static void drawRoofStructures() {
    int segs = 180;

    // Radios base
    float radioInteriorX = TRACK_A + FILAS_DEF * ROW_D;
    float radioInteriorZ = TRACK_B + FILAS_DEF * ROW_D;

    float roofH = 30.2f;

    for (int i = 0; i < segs; i++) {
        float angDeg = i * 360.0f / segs;


        // HUECO PARA LA TORRE NORTE

        float margenTorre = 12.0f;
        if (angDeg > (180.0f - margenTorre) && angDeg < (180.0f + margenTorre)) {
            continue;
        }

        if (angDeg > (360.0f - margenTorre) || angDeg < margenTorre) {
            continue;
        }

        int dibujarEstructura = 0;

        if ((angDeg >= 45.0f && angDeg <= 135.0f) || (angDeg >= 225.0f && angDeg <= 315.0f)) {
            if (i % 6 == 0) dibujarEstructura = 1;
        } else {
            if (i % 3 == 0) dibujarEstructura = 1;
        }

        if (!dibujarEstructura) continue;

        float a = D2R(angDeg);
        float cosA = cosf(a), sinA = sinf(a);

        // POSICIÓN DE INICIO DEL BRAZO

        float offsetAtras = 16.0f;

        float rStart = radioInteriorX + offsetAtras;
        float rStartZ = radioInteriorZ + offsetAtras;

        // Posición de la pirámide
        float cx = rStart * cosA;
        float cz = rStartZ * sinA;

        float elevacion = 0.25f;
        float basePiramide = roofH + elevacion;
        float apexH = roofH + 4.5f;
        drawRoofPyramid(cx, cz, cosA, sinA, basePiramide, apexH, 1.2f, 1.2f, 108, 117, 125);

        // CONTROL DE LONGITUD DE LOS BRAZOS

        float rEnd = rStart - 17.0f;
        float rEndZ = rStartZ - 17.0f;

        //  CABLES / TENSORES SUPERIORES
        float distanciaCableTrasero = 24.5f;
        float pBackX = (radioInteriorX + distanciaCableTrasero) * cosA;
        float pBackZ = (radioInteriorZ + distanciaCableTrasero) * sinA;

        float pFrontX = rEnd * cosA;
        float pFrontZ = rEndZ * sinA;

        // Dibujar los cables (color naranja)
        drawBeam(cx, apexH, cz, pBackX, roofH + 0.3f, pBackZ, 0.08f, 255, 120, 0); // Tensor hacia atrás
        drawBeam(cx, apexH, cz, pFrontX, roofH + 0.3f, pFrontZ, 0.08f, 255, 120, 0); // Tensor hacia la punta

        // Brazos del techo
        int N_pasos = 4;
        float alt_superior = roofH;
        float alt_inferior = roofH - 2.5f;
        float alt_final = roofH;

        float Tx[5], Ty[5], Tz[5];
        float Bx[5], By[5], Bz[5];

        for (int k = 0; k <= N_pasos; k++) {
            float t = (float)k / N_pasos;
            float currentRx = rStart + (rEnd - rStart) * t;
            float currentRz = rStartZ + (rEndZ - rStartZ) * t;

            Tx[k] = currentRx * cosA; Ty[k] = alt_superior + (alt_final - alt_superior) * t; Tz[k] = currentRz * sinA;
            Bx[k] = currentRx * cosA; By[k] = alt_inferior + (alt_final - alt_inferior) * t; Bz[k] = currentRz * sinA;
        }

        // Vigas principales
        drawBeam(Tx[0], Ty[0], Tz[0], Tx[N_pasos], Ty[N_pasos], Tz[N_pasos], 0.35f, 73, 80, 87);
        drawBeam(Bx[0], By[0], Bz[0], Bx[N_pasos], By[N_pasos], Bz[N_pasos], 0.35f, 73, 80, 87);

        drawBeam(Tx[0], Ty[0], Tz[0], Bx[0], By[0], Bz[0], 0.35f, 73, 80, 87);
        // Estructura interna en Zig-zag
        for (int k = 0; k < N_pasos; k++) {
            drawBeam(Tx[k], Ty[k], Tz[k], Bx[k+1], By[k+1], Bz[k+1], 0.12f, 73, 80, 87);
            drawBeam(Bx[k+1], By[k+1], Bz[k+1], Tx[k+1], Ty[k+1], Tz[k+1], 0.12f, 73, 80, 87);
        }
    }
}

// ==========================================================
//TRIBUNAS Y SALIDAS
// ==========================================================
static void drawGrandstandsAndExits() {
    int i, fila;
    float radiusGapX = TRACK_A + 10.5f; float radiusGapZ = TRACK_B + 10.5f;

    // CONTROL DE ANCHURA DE LAS 5 ENTRADAS DE ABAJO
    float ANCHO_ENTRADA_NORMAL = 1.8f;
    float ANCHO_ENTRADA_180    = 2.3f;

    float angulosVomitos[16] = {
        11.25f, 33.75f, 56.25f, 78.75f, 101.25f, 123.75f, 146.25f, 168.75f,
        191.25f, 213.75f, 236.25f, 258.75f, 281.25f, 303.75f, 326.25f, 348.75f
    };

    int NUM_ENTRADAS = 5;
    float angulosEntradas[5] = { 45.0f, 90.0f, 135.0f, 225.0f, 315.0f };

    int FILA_PASADIZO_INF = 5;
    int FILA_PASADIZO_MED = 14;
    int FILA_PASADIZO_SUP = 26;

    // Arreglos temporales para almacenar los márgenes ya calculados de la fila actual
    float margenesEntradasFila[5] = { 0 };
    float margenesVomitosFila[16] = { 0 };

    // RECORTE RÁPIDO (Solo comparaciones lógicas)

    auto esUnHueco = [&](float angDeg) -> int {
        if (fila <= 8) {
            for (int e = 0; e < NUM_ENTRADAS; e++) {
                float diff = fabs(angDeg - angulosEntradas[e]);
                if (diff > 180.0f) diff = 360.0f - diff;
                if (diff < margenesEntradasFila[e]) return 1;
            }
        }

        for (int v = 0; v < 16; v++) {
            if (v % 2 == 0) {
                if ((fila >= 6 && fila <= 11) || (fila >= 27 && fila <= 32)) {
                    float diff = fabs(angDeg - angulosVomitos[v]);
                    if (diff > 180.0f) diff = 360.0f - diff;
                    if (diff < margenesVomitosFila[v]) return 1;
                }
            } else {
                if (fila >= 15 && fila <= 20) {
                    float diff = fabs(angDeg - angulosVomitos[v]);
                    if (diff > 180.0f) diff = 360.0f - diff;
                    if (diff < margenesVomitosFila[v]) return 1;
                }
            }
        }
        return 0;
    };

    // GEOMETRÍA DE CONCRETO
    int segs_concreto = 720;
    for (fila = 0; fila < FILAS_DEF; fila++) {

    /* ------------------------------------------------------------- */
        // trigonometría UNA VEZ por fila

        float rX_fila = radiusGapX + fila * ROW_D + (ROW_D * 0.5f);
        float rZ_fila = radiusGapZ + fila * ROW_D + (ROW_D * 0.5f);
        float r_promedio = (rX_fila + rZ_fila) * 0.5f;

        if (fila <= 8) {
            for (int e = 0; e < NUM_ENTRADAS; e++) {
                float angCentro = angulosEntradas[e];
                float mPared = (angCentro == 180.0f) ? ANCHO_ENTRADA_180 : ANCHO_ENTRADA_NORMAL;
                float x_izq = radiusGapX * cosf(D2R(angCentro - mPared));
                float z_izq = radiusGapZ * sinf(D2R(angCentro - mPared));
                float x_der = radiusGapX * cosf(D2R(angCentro + mPared));
                float z_der = radiusGapZ * sinf(D2R(angCentro + mPared));
                float w = (sqrtf((x_der - x_izq) * (x_der - x_izq) + (z_der - z_izq) * (z_der - z_izq)) / 2.0f) + 0.45f;
                margenesEntradasFila[e] = asinf(w / r_promedio) * 180.0f / PI + 0.25f;
            }
        }

        for (int v = 0; v < 16; v++) {
            float angCentro = angulosVomitos[v];
            int filaBase = (v % 2 == 0) ? 6 : 15;
            float mPared = 1.4f;
            float rX_base = radiusGapX + filaBase * ROW_D;
            float rZ_base = radiusGapZ + filaBase * ROW_D;
            float x_izq = rX_base * cosf(D2R(angCentro - mPared));
            float z_izq = rZ_base * sinf(D2R(angCentro - mPared));
            float x_der = rX_base * cosf(D2R(angCentro + mPared));
            float z_der = rZ_base * sinf(D2R(angCentro + mPared));
            float w = (sqrtf((x_der - x_izq) * (x_der - x_izq) + (z_der - z_izq) * (z_der - z_izq)) / 2.0f) + 0.35f;

            margenesVomitosFila[v] = asinf(w / r_promedio) * 180.0f / PI;
        }
        /* ------------------------------------------------------------- */

        float rX0 = radiusGapX + fila * ROW_D;   float rZ0 = radiusGapZ + fila * ROW_D;
        float rX1 = rX0 + ROW_D;                 float rZ1 = rZ0 + ROW_D;
        float y0  = 0.1f + fila * ROW_H;
        float y1  = y0 + ROW_H;

        if (fila == FILA_PASADIZO_INF || fila == FILA_PASADIZO_MED || fila == FILA_PASADIZO_SUP) {
            c3i(230, 190, 20);
        } else {
            c3i(155, 155, 160);
        }

        // 1. Dibujo del Piso de la grada
        glBegin(GL_QUADS);
        for (i = 0; i < segs_concreto; i++) {
            float angDeg1 = i * 360.0f / segs_concreto;
            float angDeg2 = (i + 1) * 360.0f / segs_concreto;
            float angMid = (angDeg1 + angDeg2) / 2.0f;

            if (esUnHueco(angMid)) continue;

            float a1 = D2R(angDeg1); float a2 = D2R(angDeg2);
            glVertex3f(rX0 * cosf(a1), y0, rZ0 * sinf(a1));
            glVertex3f(rX1 * cosf(a1), y0, rZ1 * sinf(a1));
            glVertex3f(rX1 * cosf(a2), y0, rZ1 * sinf(a2));
            glVertex3f(rX0 * cosf(a2), y0, rZ0 * sinf(a2));
        }
        glEnd();

        // 2. Dibujo de la Contrahuella
        c3i(130, 130, 135);
        glBegin(GL_QUADS);
        for (i = 0; i < segs_concreto; i++) {
            float angDeg1 = i * 360.0f / segs_concreto;
            float angDeg2 = (i + 1) * 360.0f / segs_concreto;
            float angMid = (angDeg1 + angDeg2) / 2.0f;

            if (esUnHueco(angMid)) continue;

            float a1 = D2R(angDeg1); float a2 = D2R(angDeg2);
            float cosA1 = cosf(a1), sinA1 = sinf(a1);
            float cosA2 = cosf(a2), sinA2 = sinf(a2);

            glNormal3f(cosA1, 0.0f, sinA1);
            glVertex3f(rX1 * cosA1, y0, rZ1 * sinA1);
            glVertex3f(rX1 * cosA1, y1, rZ1 * sinA1);

            glNormal3f(cosA2, 0.0f, sinA2);
            glVertex3f(rX1 * cosA2, y1, rZ1 * sinA2);
            glVertex3f(rX1 * cosA2, y0, rZ1 * sinA2);
        }
        glEnd();
    }
// ==========================================================
// SILLAS Y ESCALERAS
// ==========================================================
    int numAsientos = 240;
    for (fila = 0; fila < FILAS_DEF; fila++) {

        // DEJAMOS LOS PASILLOS HORIZONTALES LIBRES DE GENTE Y BUTACAS
        if (fila == FILA_PASADIZO_INF || fila == FILA_PASADIZO_MED || fila == FILA_PASADIZO_SUP) continue;

        float rX = radiusGapX + fila * ROW_D + (ROW_D * 0.5f);
        float rZ = radiusGapZ + fila * ROW_D + (ROW_D * 0.5f);
        float y  = 0.1f + fila * ROW_H + 0.01f;

        for (i = 0; i < numAsientos; i++) {
            float angDeg = i * 360.0f / numAsientos;
            int enHueco = 0;

            for (int e = 0; e < NUM_ENTRADAS; e++) {
                float margen = (angulosEntradas[e] == 180.0f) ? 2.2f : 2.0f;
                if (fabs(angDeg - angulosEntradas[e]) < margen && fila <= 8) { enHueco = 1; break; }
            }

            if (!enHueco) {
                for (int v = 0; v < 16; v++) {
                    if (fabs(angDeg - angulosVomitos[v]) < 1.2f) {
                        if (v % 2 == 0) {
                            if (fila >= 6 && fila <= 11) { enHueco = 1; break; }
                            if (fila >= 27 && fila <= 32) { enHueco = 1; break; }
                        } else {
                            if (fila >= 15 && fila <= 20) { enHueco = 1; break; }
                        }
                    }
                }
            }

            if (enHueco) continue;

            int esEscalera = 0;
            float modA = fmodf(angDeg, 22.5f);
            if (modA < 1.2f || modA > 21.3f) esEscalera = 1;

            if (esEscalera) {
                for (int e = 0; e < NUM_ENTRADAS; e++) {
                    float margen = (angulosEntradas[e] == 180.0f) ? 3.0f : 2.5f;
                    if (fabs(angDeg - angulosEntradas[e]) < margen) { esEscalera = 0; break; }
                }
            }

            float a = D2R(angDeg);
            float rotAng = 270.0f - angDeg;

            // DEJAMOS LAS ESCALERAS AMARILLAS LIBRES DE GENTE Y BUTACAS
            if (esEscalera) {
                c3i(230, 180, 15);
                for (int step = 0; step < 2; step++) {
                    float subY = y + (step * (ROW_H / 2.0f));
                    float sX = rX + (step * (ROW_D / 2.0f)) - 0.18f;
                    float sZ = rZ + (step * (ROW_D / 2.0f)) - 0.18f;
                    box(sX * cosf(a) - 0.33f, subY, sZ * sinf(a) - 0.33f, sX * cosf(a) + 0.33f, subY + 0.04f, sZ * sinf(a) + 0.33f);
                }
                continue; // evita que se dibuje un espectador encima de la escalera
            }

            // DIBUJAMOS BUTACA Y ESPECTADOR
            float r = 0.88f, g = 0.04f, b = 0.04f;
            if (fmodf(angDeg, 45.0f) > 22.5f) { r = 0.95f; g = 0.95f; b = 0.95f; }

            // Dibuja la silla
            drawRealSeat(rX * cosf(a), y, rZ * sinf(a), rotAng, r, g, b);

            // sienta al espectador
            if (mostrarPublico == 1) {
                int seatId = fila * 1000 + i;
                drawSpectator(rX * cosf(a), y, rZ * sinf(a), rotAng, seatId, 0);
            }
        }
    }
// ==========================================================
// VÓMITOS  APILADOS
// ==========================================================
    for (int v = 0; v < 16; v++) {
        float anguloCentro = angulosVomitos[v];
        float a = D2R(anguloCentro);
        float margenPared = 1.4f;
        float a_izq = D2R(anguloCentro - margenPared);
        float a_der = D2R(anguloCentro + margenPared);

        if (v % 2 == 0) {
            // ==============================================================
            // TIPO A: ESCALERAS EN "U" + SALIDA A CALLE
            // ==============================================================
            int filaBaseInf = 6, filaTechoInf = 11;
            int filaBaseSup = 27, filaTechoSup = 32;

            float cx_in = (radiusGapX + filaBaseInf * ROW_D) * cosf(a);
            float cz_in = (radiusGapZ + filaBaseInf * ROW_D) * sinf(a);
            float dx = (radiusGapX + (filaTechoInf + 1) * ROW_D) * cosf(a) - cx_in;
            float dz = (radiusGapZ + (filaTechoInf + 1) * ROW_D) * sinf(a) - cz_in;
            float physAng = atan2f(dz, dx) * 180.0f / PI;

            float x_izq = (radiusGapX + filaBaseInf * ROW_D) * cosf(a_izq); float z_izq = (radiusGapZ + filaBaseInf * ROW_D) * sinf(a_izq);
            float x_der = (radiusGapX + filaBaseInf * ROW_D) * cosf(a_der); float z_der = (radiusGapZ + filaBaseInf * ROW_D) * sinf(a_der);
            float w = (sqrtf(powf(x_der - x_izq, 2) + powf(z_der - z_izq, 2)) / 2.0f) + 0.35f;

            float hSueloInf = 0.1f + filaBaseInf * ROW_H; float hTechoInf = 0.1f + (filaTechoInf + 1) * ROW_H;
            float hSueloSup = 0.1f + filaBaseSup * ROW_H; float hTechoSup = 0.1f + (filaTechoSup + 1) * ROW_H;
            float hMid = (hSueloSup + hSueloInf) / 2.0f;

            float distInf = sqrtf(dx*dx + dz*dz);
            float zOffsetSup = (filaBaseSup - filaBaseInf) * ROW_D;
            float distSup = (filaTechoSup - filaBaseSup + 1) * ROW_D;
            float zStartEscalera = zOffsetSup + distSup;
            float zDescansoMid = zStartEscalera + 7.5f;
            float zDescansoEnd = zDescansoMid + 2.5f;

            float rFachadaX = TRACK_A + FILAS_DEF * ROW_D + 25.0f;
            float rFachadaZ = TRACK_B + FILAS_DEF * ROW_D + 25.0f;
            float extZ = sqrtf(powf(rFachadaX * cosf(a) - cx_in, 2) + powf(rFachadaZ * sinf(a) - cz_in, 2));

            glPushMatrix();
            glTranslatef(cx_in, 0.0f, cz_in);
            glRotated(90.0f - physAng, 0.0, 1.0, 0.0);

            // BOCAS DE LOS VOMITORIOS

            c3i(90, 90, 95);
            glBegin(GL_TRIANGLES);
                glNormal3f(1.0f, 0.0f, 0.0f);
                glVertex3f(-w, hSueloInf, 0.0f);
                glVertex3f(-w, hSueloInf, distInf);
                glVertex3f(-w, hTechoInf, distInf);
                glNormal3f(-1.0f, 0.0f, 0.0f);
                glVertex3f(w, hSueloInf, 0.0f);
                glVertex3f(w, hTechoInf, distInf);
                glVertex3f(w, hSueloInf, distInf);
                glVertex3f(-w, hSueloSup, zOffsetSup);
                glVertex3f(-w, hSueloSup, zStartEscalera);
                glVertex3f(-w, hTechoSup, zStartEscalera);
                glVertex3f(w, hSueloSup, zOffsetSup);
                glVertex3f(w, hTechoSup, zStartEscalera);
                glVertex3f(w, hSueloSup, zStartEscalera);
            glEnd();

            c3i(100, 100, 105);
            box(-w, hTechoInf - 0.2f, distInf - 0.2f, w, hTechoInf, distInf);
            box(-w, hTechoSup - 0.2f, zStartEscalera - 0.2f, w, hTechoSup, zStartEscalera);

            // =========================================================
            // ESCALERAS EN "U" (Conectando Planta Alta con Baja)
            // =========================================================
            c3i(130, 130, 135); floor2d(-w, zOffsetSup, w, zStartEscalera, hSueloSup); // Piso superior
            c3i(150, 150, 155); box(0.0f, hSueloSup, zStartEscalera - 0.1f, w, hSueloSup + 1.0f, zStartEscalera);

            int numSteps = 16;
            float stepZ = (zDescansoMid - zStartEscalera) / numSteps;
            float stepY = (hSueloSup - hMid) / numSteps;

            c3i(110, 110, 115);
            for (int i = 0; i < numSteps; i++) { // Bajar primer tramo
                float curZ = zStartEscalera + i * stepZ; float curY = hSueloSup - i * stepY;
                box(-w, curY - stepY, curZ, 0.0f, curY, curZ + stepZ);
            }
            c3i(130, 130, 135); box(-w, hMid - 0.3f, zDescansoMid, w, hMid, zDescansoEnd); // Descanso intermedio

            c3i(110, 110, 115);
            for (int i = 0; i < numSteps; i++) { // Bajar segundo tramo de regreso
                float curZ = zDescansoMid - i * stepZ; float curY = hMid - i * stepY;
                box(0.0f, curY - stepY, curZ - stepZ, w, curY, curZ);
            }
            c3i(80, 80, 85); box(-0.05f, hSueloInf, zStartEscalera, 0.05f, hSueloSup + 1.0f, zDescansoMid); // Baranda central

            // =========================================================
            // ESCALERA DE SALIDA (Desde Planta Baja hacia Nivel Calle)
            // =========================================================
            float zEscaleraExitStart = zDescansoEnd + 1.0f;
            float zEscaleraExitEnd = extZ - 2.0f;
            int numStepsExit = 20;
            float stepZExit = (zEscaleraExitEnd - zEscaleraExitStart) / numStepsExit;
            float stepYExit = hSueloInf / numStepsExit;

            // Pasillo interior conectando vomitorio con la escalera de salida
            c3i(125, 125, 130);
            floor2d(-w, 0.0f, w, zEscaleraExitStart, hSueloInf);

            // Peldaños hacia la calle
            c3i(110, 110, 115);
            for (int i = 0; i < numStepsExit; i++) {
                float curZ = zEscaleraExitStart + i * stepZExit;
                float curY = hSueloInf - i * stepYExit;
                box(-w, curY - stepYExit, curZ, w, curY, curZ + stepZExit);
            }

            // Descanso a nivel de calle
            c3i(125, 125, 130);
            floor2d(-w, zEscaleraExitEnd, w, extZ, 0.0f);

            // =========================================================
            // MUROS
            // =========================================================

            c3i(170, 170, 175);
            glBegin(GL_QUADS);
                // MURO IZQUIERDO
                glNormal3f(1.0f, 0.0f, 0.0f);
                // Zona pasillo inferior
                glVertex3f(-w, 0.0f, distInf); glVertex3f(-w, 0.0f, zStartEscalera);
                glVertex3f(-w, hTechoInf, zStartEscalera); glVertex3f(-w, hTechoInf, distInf);
                // Zona núcleo Escalera U (Más alta)
                glVertex3f(-w, 0.0f, zStartEscalera); glVertex3f(-w, 0.0f, zDescansoEnd);
                glVertex3f(-w, hTechoSup, zDescansoEnd); glVertex3f(-w, hTechoSup, zStartEscalera);
                // Zona pasillo salida
                glVertex3f(-w, 0.0f, zDescansoEnd); glVertex3f(-w, 0.0f, extZ);
                glVertex3f(-w, hTechoInf, extZ); glVertex3f(-w, hTechoInf, zDescansoEnd);

                // MURO DERECHO
                glNormal3f(-1.0f, 0.0f, 0.0f);
                // Zona pasillo inferior
                glVertex3f(w, 0.0f, distInf);
                glVertex3f(w, hTechoInf, distInf);
                glVertex3f(w, hTechoInf, zStartEscalera);
                glVertex3f(w, 0.0f, zStartEscalera);
                // Zona núcleo Escalera U (Más alta)
                glVertex3f(w, 0.0f, zStartEscalera);
                glVertex3f(w, hTechoSup, zStartEscalera);
                glVertex3f(w, hTechoSup, zDescansoEnd);
                glVertex3f(w, 0.0f, zDescansoEnd);
                // Zona pasillo salida
                glVertex3f(w, 0.0f, zDescansoEnd);
                glVertex3f(w, hTechoInf, zDescansoEnd);
                glVertex3f(w, hTechoInf, extZ);
                glVertex3f(w, 0.0f, extZ);

                // MUROS TRANSVERSALES
                glNormal3f(0.0f, 0.0f, 1.0f);
                glVertex3f(w, hTechoInf, zDescansoEnd);
                glVertex3f(-w, hTechoInf, zDescansoEnd);
                glVertex3f(-w, hTechoSup, zDescansoEnd);
                glVertex3f(w, hTechoSup, zDescansoEnd);
            glEnd();

            // Techos exactos para sellar por encima
            c3i(160, 160, 165);
            floor2d(-w, distInf, w, zStartEscalera, hTechoInf);      // Techo inferior
            floor2d(-w, zStartEscalera, w, zDescansoEnd, hTechoSup); // Techo núcleo U
            floor2d(-w, zDescansoEnd, w, extZ, hTechoInf);           // Techo salida

            // Pared frontal conteniendo el hueco de la puerta final
            float anchoPuerta = 1.2f;
            float altoPuerta = 3.2f;
            c3i(165, 165, 170);
            glBegin(GL_QUADS);
                glNormal3f(0.0f, 0.0f, -1.0f);
                // Izquierda de la puerta
                glVertex3f(-w, 0.0f, extZ); glVertex3f(-w, hTechoInf, extZ);
                glVertex3f(-anchoPuerta, hTechoInf, extZ); glVertex3f(-anchoPuerta, 0.0f, extZ);
                // Derecha de la puerta
                glVertex3f(anchoPuerta, 0.0f, extZ); glVertex3f(anchoPuerta, hTechoInf, extZ);
                glVertex3f(w, hTechoInf, extZ); glVertex3f(w, 0.0f, extZ);
                // Sobre la puerta
                glVertex3f(-anchoPuerta, altoPuerta, extZ); glVertex3f(-anchoPuerta, hTechoInf, extZ);
                glVertex3f(anchoPuerta, hTechoInf, extZ); glVertex3f(anchoPuerta, altoPuerta, extZ);
            glEnd();


            // =========================================================
            // BARANDAS DE SEGURIDAD (CRISTAL + METAL) - HUECO INFERIOR
            // =========================================================
            float bh = 0.85f; float t = 0.04f;
            glDepthMask(GL_FALSE);
            glColor4f(0.85f, 0.90f, 0.95f, 0.35f); // Cristal templado
            glBegin(GL_QUADS);
                // Panel Izquierdo (sigue la pendiente de la grada inferior)
                glNormal3f(1.0f, 0.0f, 0.0f);
                glVertex3f(-w + 0.05f, hSueloInf, 0.0f);
                glVertex3f(-w + 0.05f, hTechoInf, distInf);
                glVertex3f(-w + 0.05f, hTechoInf + bh, distInf);
                glVertex3f(-w + 0.05f, hSueloInf + bh, 0.0f);

                // Panel Derecho (sigue la pendiente de la grada inferior)
                glNormal3f(-1.0f, 0.0f, 0.0f);
                glVertex3f(w - 0.05f, hSueloInf, 0.0f);
                glVertex3f(w - 0.05f, hSueloInf + bh, 0.0f);
                glVertex3f(w - 0.05f, hTechoInf + bh, distInf);
                glVertex3f(w - 0.05f, hTechoInf, distInf);

                // Panel Trasero (protección superior en la fila trasera)
                glNormal3f(0.0f, 0.0f, 1.0f);
                glVertex3f(-w, hTechoInf, distInf);
                glVertex3f(w, hTechoInf, distInf);
                glVertex3f(w, hTechoInf + bh, distInf);
                glVertex3f(-w, hTechoInf + bh, distInf);
            glEnd();
            glDepthMask(GL_TRUE);

            // Pasamanos metálicos superiores (Hueco Inferior)
            c3i(150, 150, 155);
            glBegin(GL_QUADS);
                // Pasamanos Izquierdo
                glNormal3f(1.0f, 1.0f, 0.0f);
                glVertex3f(-w + t, hSueloInf + bh - t, 0.0f);
                glVertex3f(-w + t, hTechoInf + bh - t, distInf);
                glVertex3f(-w + t, hTechoInf + bh + t, distInf);
                glVertex3f(-w + t, hSueloInf + bh + t, 0.0f);
                // Pasamanos Derecho
                glNormal3f(-1.0f, 1.0f, 0.0f);
                glVertex3f(w - t, hSueloInf + bh - t, 0.0f);
                glVertex3f(w - t, hSueloInf + bh + t, 0.0f);
                glVertex3f(w - t, hTechoInf + bh + t, distInf);
                glVertex3f(w - t, hTechoInf + bh - t, distInf);
            glEnd();
            // Barra horizontal trasera
            box(-w, hTechoInf + bh - t, distInf - t, w, hTechoInf + bh + t, distInf + t);

            // =========================================================
            // BARANDAS DE SEGURIDAD (CRISTAL + METAL) - HUECO SUPERIOR
            // =========================================================
            glDepthMask(GL_FALSE);
            glColor4f(0.85f, 0.90f, 0.95f, 0.35f);
            glBegin(GL_QUADS);
                // Panel Izquierdo (sigue la pendiente de la grada superior)
                glNormal3f(1.0f, 0.0f, 0.0f);
                glVertex3f(-w + 0.05f, hSueloSup, zOffsetSup);
                glVertex3f(-w + 0.05f, hTechoSup, zStartEscalera);
                glVertex3f(-w + 0.05f, hTechoSup + bh, zStartEscalera);
                glVertex3f(-w + 0.05f, hSueloSup + bh, zOffsetSup);

                // Panel Derecho (sigue la pendiente de la grada superior)
                glNormal3f(-1.0f, 0.0f, 0.0f);
                glVertex3f(w - 0.05f, hSueloSup, zOffsetSup);
                glVertex3f(w - 0.05f, hSueloSup + bh, zOffsetSup);
                glVertex3f(w - 0.05f, hTechoSup + bh, zStartEscalera);
                glVertex3f(w - 0.05f, hTechoSup, zStartEscalera);

                // Panel Trasero
                glNormal3f(0.0f, 0.0f, 1.0f);
                glVertex3f(-w, hTechoSup, zStartEscalera);
                glVertex3f(w, hTechoSup, zStartEscalera);
                glVertex3f(w, hTechoSup + bh, zStartEscalera);
                glVertex3f(-w, hTechoSup + bh, zStartEscalera);
            glEnd();
            glDepthMask(GL_TRUE);

            // Pasamanos metálicos superiores (Hueco Superior)
            c3i(150, 150, 155);
            glBegin(GL_QUADS);
                // Pasamanos Izquierdo
                glNormal3f(1.0f, 1.0f, 0.0f);
                glVertex3f(-w + t, hSueloSup + bh - t, zOffsetSup);
                glVertex3f(-w + t, hTechoSup + bh - t, zStartEscalera);
                glVertex3f(-w + t, hTechoSup + bh + t, zStartEscalera);
                glVertex3f(-w + t, hSueloSup + bh + t, zOffsetSup);
                // Pasamanos Derecho
                glNormal3f(-1.0f, 1.0f, 0.0f);
                glVertex3f(w - t, hSueloSup + bh - t, zOffsetSup);
                glVertex3f(w - t, hSueloSup + bh + t, zOffsetSup);
                glVertex3f(w - t, hTechoSup + bh + t, zStartEscalera);
                glVertex3f(w - t, hTechoSup + bh - t, zStartEscalera);
            glEnd();
            // Barra horizontal trasera superior
            box(-w, hTechoSup + bh - t, zStartEscalera - t, w, hTechoSup + bh + t, zStartEscalera + t);

            glPopMatrix();
        } else {

            int filaBase = 15;
            int filaTecho = 20;
            float cx_in = (radiusGapX + filaBase * ROW_D) * cosf(a);
            float cz_in = (radiusGapZ + filaBase * ROW_D) * sinf(a);
            float dx = (radiusGapX + (filaTecho + 1) * ROW_D) * cosf(a) - cx_in;
            float dz = (radiusGapZ + (filaTecho + 1) * ROW_D) * sinf(a) - cz_in;
            float dist = sqrtf(dx*dx + dz*dz);
            float physAng = atan2f(dz, dx) * 180.0f / PI;

            float x_izq = (radiusGapX + filaBase * ROW_D) * cosf(a_izq); float z_izq = (radiusGapZ + filaBase * ROW_D) * sinf(a_izq);
            float x_der = (radiusGapX + filaBase * ROW_D) * cosf(a_der); float z_der = (radiusGapZ + filaBase * ROW_D) * sinf(a_der);
            float w = (sqrtf(powf(x_der - x_izq, 2) + powf(z_der - z_izq, 2)) / 2.0f) + 0.35f;

            float hSuelo = 0.1f + filaBase * ROW_H;
            float hTecho = 0.1f + (filaTecho + 1) * ROW_H;

            float rFachadaX = TRACK_A + FILAS_DEF * ROW_D + 25.0f;
            float rFachadaZ = TRACK_B + FILAS_DEF * ROW_D + 25.0f;
            float extZ = sqrtf(powf(rFachadaX * cosf(a) - cx_in, 2) + powf(rFachadaZ * sinf(a) - cz_in, 2));

            glPushMatrix();
            glTranslatef(cx_in, 0.0f, cz_in);
            glRotated(90.0f - physAng, 0.0, 1.0, 0.0);

            float hTechoSalida = 4.2f;
            float pZ = 1.8f;
            float profEscalera = 9.0f;
            float finEscaleraZ = pZ + profEscalera;
            float zFinal = extZ + 0.05f;

            float hGrada_pZ = hSuelo + (pZ / dist) * (hTecho - hSuelo);
            float hStair_dist = hSuelo - ((dist - pZ) / profEscalera) * hSuelo;

            c3i(130, 130, 135);
            floor2d(-w, 0.0f, w, pZ, hSuelo);

            c3i(90, 90, 95);
            glBegin(GL_QUADS);
            glNormal3f(1.0f, 0.0f, 0.0f);
            glVertex3f(-w, hStair_dist, dist);
            glVertex3f(-w, hTecho, dist);
            glVertex3f(-w, hGrada_pZ, pZ);
            glVertex3f(-w, hSuelo, pZ);
            glVertex3f(-w, 0.0f, finEscaleraZ);
            glVertex3f(-w, hTechoSalida, finEscaleraZ);
            glVertex3f(-w, hTecho, dist);
            glVertex3f(-w, hStair_dist, dist);
            glVertex3f(-w, 0.0f, zFinal);
            glVertex3f(-w, hTechoSalida, zFinal);
            glVertex3f(-w, hTechoSalida, finEscaleraZ);
            glVertex3f(-w, 0.0f, finEscaleraZ);

            glNormal3f(-1.0f, 0.0f, 0.0f);
            glVertex3f(w, hSuelo, pZ); glVertex3f(w, hGrada_pZ, pZ); glVertex3f(w, hTecho, dist); glVertex3f(w, hStair_dist, dist);
            glVertex3f(w, hStair_dist, dist); glVertex3f(w, hTecho, dist); glVertex3f(w, hTechoSalida, finEscaleraZ); glVertex3f(w, 0.0f, finEscaleraZ);
            glVertex3f(w, 0.0f, finEscaleraZ); glVertex3f(w, hTechoSalida, finEscaleraZ); glVertex3f(w, hTechoSalida, zFinal); glVertex3f(w, 0.0f, zFinal);
            glEnd();

            glBegin(GL_TRIANGLES);
            glNormal3f(1.0f, 0.0f, 0.0f);
            glVertex3f(-w, hSuelo, 0.0f);
            glVertex3f(-w, hSuelo, pZ);
            glVertex3f(-w, hGrada_pZ, pZ);
            glNormal3f(-1.0f, 0.0f, 0.0f);
            glVertex3f(w, hSuelo, 0.0f);
            glVertex3f(w, hGrada_pZ, pZ);
            glVertex3f(w, hSuelo, pZ);
            glEnd();

            c3i(100, 100, 105);
            box(-w, hTecho - 0.2f, dist - 0.2f, w, hTecho, dist);

            glBegin(GL_QUADS);
            glNormal3f(0.0f, -1.0f, 0.0f);
            glVertex3f(-w, hTecho, dist); glVertex3f(w, hTecho, dist);
            glVertex3f(w, hTechoSalida, finEscaleraZ);
            glVertex3f(-w, hTechoSalida, finEscaleraZ);
            glVertex3f(-w, hTechoSalida, finEscaleraZ);
            glVertex3f(w, hTechoSalida, finEscaleraZ);
            glVertex3f(w, hTechoSalida, zFinal);
            glVertex3f(-w, hTechoSalida, zFinal);

            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(-w, hTecho + 0.2f, dist); glVertex3f(-w, hTechoSalida + 0.2f, finEscaleraZ); glVertex3f(w, hTechoSalida + 0.2f, finEscaleraZ); glVertex3f(w, hTecho + 0.2f, dist);
            glVertex3f(-w, hTechoSalida + 0.2f, finEscaleraZ); glVertex3f(-w, hTechoSalida + 0.2f, zFinal); glVertex3f(w, hTechoSalida + 0.2f, zFinal); glVertex3f(w, hTechoSalida + 0.2f, finEscaleraZ);
            glEnd();

            c3i(130, 130, 135);
            for (int p = 0; p < 30; p++) {
                float r1 = (float)p / 30.0f; float r2 = (float)(p + 1) / 30.0f;
                box(-w, hSuelo - (r1 * hSuelo), pZ + r1 * profEscalera, w, hSuelo - (r1 * hSuelo) + 0.02f, pZ + r2 * profEscalera);
                box(-w, hSuelo - (r2 * hSuelo), pZ + r2 * profEscalera, w, hSuelo - (r1 * hSuelo), pZ + r2 * profEscalera + 0.05f);
            }

            c3i(40, 40, 45);
            floor2d(-w, finEscaleraZ, w, zFinal, 0.008f);

            glPushMatrix();
            glTranslatef(0.0f, 0.0f, zFinal);
            drawTunnelExitPortico(w, hTechoSalida);
            glPopMatrix();

            // =========================================================
            // BARANDAS DE SEGURIDAD (CRISTAL + METAL) - GRADAS INTERMEDIAS
            // =========================================================
            float bh = 0.85f; float t = 0.04f;
            glDepthMask(GL_FALSE);
            glColor4f(0.85f, 0.90f, 0.95f, 0.35f);
            glBegin(GL_QUADS);
                // Panel Izquierdo
                glNormal3f(1.0f, 0.0f, 0.0f);
                glVertex3f(-w + 0.05f, hSuelo, 0.0f);
                glVertex3f(-w + 0.05f, hTecho, dist);
                glVertex3f(-w + 0.05f, hTecho + bh, dist);
                glVertex3f(-w + 0.05f, hSuelo + bh, 0.0f);

                // Panel Derecho
                glNormal3f(-1.0f, 0.0f, 0.0f);
                glVertex3f(w - 0.05f, hSuelo, 0.0f);
                glVertex3f(w - 0.05f, hSuelo + bh, 0.0f);
                glVertex3f(w - 0.05f, hTecho + bh, dist);
                glVertex3f(w - 0.05f, hTecho, dist);

                // Panel Trasero
                glNormal3f(0.0f, 0.0f, 1.0f);
                glVertex3f(-w, hTecho, dist);
                glVertex3f(w, hTecho, dist);
                glVertex3f(w, hTecho + bh, dist);
                glVertex3f(-w, hTecho + bh, dist);
            glEnd();
            glDepthMask(GL_TRUE);

            c3i(150, 150, 155);
            glBegin(GL_QUADS);
                glNormal3f(1.0f, 1.0f, 0.0f);
                glVertex3f(-w + t, hSuelo + bh - t, 0.0f);
                glVertex3f(-w + t, hTecho + bh - t, dist);
                glVertex3f(-w + t, hTecho + bh + t, dist);
                glVertex3f(-w + t, hSuelo + bh + t, 0.0f);
                glNormal3f(-1.0f, 1.0f, 0.0f);
                glVertex3f(w - t, hSuelo + bh - t, 0.0f);
                glVertex3f(w - t, hSuelo + bh + t, 0.0f);
                glVertex3f(w - t, hTecho + bh + t, dist);
                glVertex3f(w - t, hTecho + bh - t, dist);
            glEnd();
            box(-w, hTecho + bh - t, dist - t, w, hTecho + bh + t, dist + t);

            glPopMatrix();
        }
    }

    //=========================================================
    // ENTRADAS A RAS DE PISTA
    //=========================================================
    for (int e = 0; e < NUM_ENTRADAS; e++) {
        float anguloCentro = angulosEntradas[e];
        float a = D2R(anguloCentro);
        int filaTecho = 8;

        float cx_in = radiusGapX * cosf(a);
        float cz_in = radiusGapZ * sinf(a);

        float rX_out = radiusGapX + (filaTecho + 1) * ROW_D;
        float rZ_out = radiusGapZ + (filaTecho + 1) * ROW_D;
        float cx_out = rX_out * cosf(a);
        float cz_out = rZ_out * sinf(a);

        float dx = cx_out - cx_in; float dz = cz_out - cz_in;
        float dist = sqrtf(dx*dx + dz*dz);
        float physAng = atan2f(dz, dx) * 180.0f / PI;

        float margenPared = (anguloCentro == 180.0f) ? ANCHO_ENTRADA_180 : ANCHO_ENTRADA_NORMAL;
        float a_izq = D2R(anguloCentro - margenPared);
        float a_der = D2R(anguloCentro + margenPared);
        float x_izq = radiusGapX * cosf(a_izq); float z_izq = radiusGapZ * sinf(a_izq);
        float x_der = radiusGapX * cosf(a_der); float z_der = radiusGapZ * sinf(a_der);

        float w = (sqrtf(powf(x_der - x_izq, 2) + powf(z_der - z_izq, 2)) / 2.0f) + 0.45f;

        float hTecho = 0.1f + (filaTecho + 1) * ROW_H;
        float longitudExterior = 45.0f;
        float distTotBajoButaal = dist + longitudExterior;

        glPushMatrix();
        glTranslatef(cx_in, 0.0f, cz_in);
        glRotated(90.0f - physAng, 0.0, 1.0, 0.0);

        c3i(60, 60, 65);
        glBegin(GL_TRIANGLES);
        glNormal3f(1.0f, 0.0f, 0.0f); glVertex3f(-w, 0.0f, 0.0f); glVertex3f(-w, 0.0f, dist); glVertex3f(-w, hTecho, dist);
        glNormal3f(-1.0f, 0.0f, 0.0f); glVertex3f(w, 0.0f, 0.0f); glVertex3f(w, hTecho, dist); glVertex3f(w, 0.0f, dist);
        glEnd();

        float bh = 0.85f; float t = 0.04f;
        glDepthMask(GL_FALSE);
        glColor4f(0.85f, 0.90f, 0.95f, 0.35f);
        glBegin(GL_QUADS);
        glNormal3f(1.0f, 0.0f, 0.0f); glVertex3f(-w + 0.05f, 0.0f, 0.0f); glVertex3f(-w + 0.05f, hTecho, dist); glVertex3f(-w + 0.05f, hTecho + bh, dist); glVertex3f(-w + 0.05f, bh, 0.0f);
        glNormal3f(-1.0f, 0.0f, 0.0f); glVertex3f(w - 0.05f, 0.0f, 0.0f); glVertex3f(w - 0.05f, bh, 0.0f); glVertex3f(w - 0.05f, hTecho + bh, dist); glVertex3f(w - 0.05f, hTecho, dist);
        glNormal3f(0.0f, 0.0f, 1.0f); glVertex3f(-w, hTecho, dist); glVertex3f(w, hTecho, dist); glVertex3f(w, hTecho + bh, dist); glVertex3f(-w, hTecho + bh, dist);
        glEnd();
        glDepthMask(GL_TRUE);

        c3i(150, 150, 155);
        glBegin(GL_QUADS);
        glNormal3f(1.0f, 1.0f, 0.0f); glVertex3f(-w + t, bh - t, 0.0f); glVertex3f(-w + t, hTecho + bh - t, dist); glVertex3f(-w + t, hTecho + bh + t, dist); glVertex3f(-w + t, bh + t, 0.0f);
        glNormal3f(-1.0f, 1.0f, 0.0f); glVertex3f(w - t, bh - t, 0.0f); glVertex3f(w - t, bh + t, 0.0f); glVertex3f(w - t, hTecho + bh + t, dist); glVertex3f(w - t, hTecho + bh - t, dist);
        glEnd();
        box(-w, hTecho + bh - t, dist - t, w, hTecho + bh + t, dist + t);

        c3i(60, 60, 65);
        box(-w, 0.0f, dist, -w + 0.2f, hTecho, distTotBajoButaal);
        box(w - 0.2f, 0.0f, dist, w, hTecho, distTotBajoButaal);

        c3i(80, 80, 85);
        floor2d(-w, dist, w, distTotBajoButaal, hTecho);

        c3i(40, 40, 45);
        floor2d(-w, 0.5f, w, distTotBajoButaal, 0.05f);

        glPushMatrix();
        glTranslatef(0.0f, 0.0f, distTotBajoButaal);
        drawTunnelExitPortico(w, hTecho);
        glPopMatrix();

        glPopMatrix();
    }
}

void dibujarBloque(float w, float h, float d) {
    float x = w / 2.0f;
    float z = d / 2.0f;
    glBegin(GL_QUADS);
        // Arriba
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(-x, h, z); glVertex3f(x, h, z); glVertex3f(x, h, -z); glVertex3f(-x, h, -z);
        // Frente (+X)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(x, 0, z); glVertex3f(x, h, z); glVertex3f(x, h, -z); glVertex3f(x, 0, -z);
        // Atrás (-X)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(-x, 0, -z); glVertex3f(-x, h, -z); glVertex3f(-x, h, z); glVertex3f(-x, 0, z);
        // Lado derecho (+Z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(x, 0, z); glVertex3f(-x, 0, z); glVertex3f(-x, h, z); glVertex3f(x, h, z);
        // Lado izquierdo (-Z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(-x, 0, -z); glVertex3f(x, 0, -z); glVertex3f(x, h, -z); glVertex3f(-x, h, -z);
    glEnd();
}

void drawGrandstandsAndBoxes() {
    int segs = 180;
    float rX_front = 96.5f;   float rZ_front = 82.5f;
    float rX_back  = 110.5f;  float rZ_back  = 98.0f;

    float pasillo_ancho = 1.5f;
    float rX_div_back = rX_back - pasillo_ancho;
    float rZ_div_back = rZ_back - pasillo_ancho;

    float h_base_tribuna = 16.9f;
    float h_levels[] = {18.5f, 21.5f, 24.5f, 27.5f};
    float fixed_grwall_h = 0.8f;
    float glass_height = 0.6f;
    int sep_paredes = 2;

    /* Abertura para la Torre */
    float towerAngCenter = 180.0f;
    float towerAngMargen = 4.0f; // Margen en grados de separación para no tocar la torre

    for (int i = 0; i < segs; i++) {
        float angDegCentro = (i + 0.5f) * 360.0f / segs;

        // =====================================================================
        // CORTE: Evitamos dibujar palcos donde está la Torre Miguel Dasso
        // =====================================================================
        float dTower = fabs(angDegCentro - towerAngCenter);
        if (dTower > 180.0f) dTower = 360.0f - dTower;
        if (dTower < towerAngMargen) continue; // Si está dentro del margen de la torre, saltamos el dibujo

        //CORTE PARA LA TORRE SUR
        float dTowerSur = fabs(angDegCentro - 0.0f);
        if (dTowerSur > 180.0f) dTowerSur = 360.0f - dTowerSur;
        if (dTowerSur < towerAngMargen) continue;

        float a0 = D2R(i * 360.0f / segs);
        float a1 = D2R((i + 1) * 360.0f / segs);

        float cos0 = cosf(a0), sin0 = sinf(a0);
        float cos1 = cosf(a1), sin1 = sinf(a1);

        // Muro de separación frontal
        c3i(110, 110, 115);
        glBegin(GL_QUADS);
            glNormal3f(cos0, 0.0f, sin0);
            glVertex3f(rX_front * cos0, h_base_tribuna, rZ_front * sin0);
            glVertex3f(rX_front * cos1, h_base_tribuna, rZ_front * sin1);
            glVertex3f(rX_front * cos1, h_levels[0],    rZ_front * sin1);
            glVertex3f(rX_front * cos0, h_levels[0],    rZ_front * sin0);
        glEnd();

        // Pared trasera perimetral
        c3i(120, 120, 125);
        glBegin(GL_QUADS);
            glNormal3f(cos0, 0.0f, sin0);
            glVertex3f(rX_back * cos0, h_levels[0], rZ_back * sin0);
            glVertex3f(rX_back * cos1, h_levels[0], rZ_back * sin1);
            glVertex3f(rX_back * cos1, h_levels[3], rZ_back * sin1);
            glVertex3f(rX_back * cos0, h_levels[3], rZ_back * sin0);
        glEnd();

        // Dibujo de los 3 niveles de palcos continuos
        for (int lvl = 0; lvl < 3; lvl++) {
            float hb = h_levels[lvl];
            float ht = h_levels[lvl+1];

            // 1. Suelo
            c3i(130, 130, 130);
            glBegin(GL_QUADS);
                glNormal3f(0.0f, 1.0f, 0.0f);
                glVertex3f(rX_front * cos0, hb, rZ_front * sin0);
                glVertex3f(rX_front * cos1, hb, rZ_front * sin1);
                glVertex3f(rX_back * cos1,  hb, rZ_back * sin1);
                glVertex3f(rX_back * cos0,  hb, rZ_back * sin0);
            glEnd();

            // 2. Muro base frontal
            float h_mid = hb + fixed_grwall_h;
            c3i(155, 155, 160);
            glBegin(GL_QUADS);
                glNormal3f(cos0, 0.0f, sin0);
                glVertex3f(rX_front * cos0, hb,    rZ_front * sin0);
                glVertex3f(rX_front * cos1, hb,    rZ_front * sin1);
                glVertex3f(rX_front * cos1, h_mid, rZ_front * sin1);
                glVertex3f(rX_front * cos0, h_mid, rZ_front * sin0);
            glEnd();

            // 3. Vidrios templados
            float h_glass_top = h_mid + glass_height;

            // Activamos la mezcla de colores
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

            glColor4ub(45, 110, 195, 100);

            glBegin(GL_QUADS);
                glNormal3f(cos0, 0.0f, sin0);
                glVertex3f(rX_front * cos0, h_mid,       rZ_front * sin0);
                glVertex3f(rX_front * cos1, h_mid,       rZ_front * sin1);
                glVertex3f(rX_front * cos1, h_glass_top, rZ_front * sin1);
                glVertex3f(rX_front * cos0, h_glass_top, rZ_front * sin0);
            glEnd();

            //Desactivamos el blending para que el resto del estadio siga siendo sólido
            glDisable(GL_BLEND);

            // Paredes divisorias sólidas
            if (i % sep_paredes == 0) {
                c3i(210, 210, 215);
                glDisable(GL_LIGHTING);
                glBegin(GL_QUADS);
                    glNormal3f(-sin0, 0.0f, cos0);
                    glVertex3f(rX_front * cos0,    hb, rZ_front * sin0);
                    glVertex3f(rX_div_back * cos0, hb, rZ_div_back * sin0);
                    glVertex3f(rX_div_back * cos0, ht, rZ_div_back * sin0);
                    glVertex3f(rX_front * cos0,    ht, rZ_front * sin0);
                glEnd();
                glEnable(GL_LIGHTING);

            // ==========================================================
            // MOBILIARIO DEL PALCO (Sillón, Mesa, Sillas)
            // ==========================================================
            glPushMatrix();

            // A. Calcular el centro EXACTO del palco en una elipse
            float a_center = D2R(angDegCentro);
            float cx = ((rX_front + rX_back) / 2.0f) * cosf(a_center);
            float cz = ((rZ_front + rZ_back) / 2.0f) * sinf(a_center);

            // Nos paramos en el centro exacto y rotamos
            glTranslatef(cx, hb, cz);
            glRotatef(angDegCentro, 0.0f, -1.0f, 0.0f);

            // SILLÓN PEGADO A LA PARED DIVISORIA IZQUIERDA
            glPushMatrix();
                glTranslatef(0.0f, 0.0f, -0.8f); // Lo movemos hacia la pared lateral izquierda
                glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
                c3i(60, 60, 65);                 // Color Gris Oscuro
                dibujarBloque(0.8f, 0.5f, 1.8f); // Asiento
                glTranslatef(0.2f, 0.5f, 0.0f);
                dibujarBloque(0.2f, 0.6f, 1.8f); // Respaldo pegado a la pared divisoria
            glPopMatrix();

            // CENTRO DE MESA (En el medio)
            glPushMatrix();
                c3i(139, 69, 19);                // Color Marrón Madera
                dibujarBloque(0.7f, 0.4f, 0.7f); // Mesa cuadrada
            glPopMatrix();

            // DOS SILLAS PEGADAS AL VIDRIO
            c3i(200, 40, 40); // Color Rojo Monumental

            // Silla Izquierda
            glPushMatrix();
                glTranslatef(-5.0f, 0.0f, -0.5f);
                dibujarBloque(0.5f, 0.5f, 0.5f);  // Asiento
                glTranslatef(0.2f, 0.5f, 0.0f);
                dibujarBloque(0.1f, 0.5f, 0.5f);  // Respaldo
            glPopMatrix();

            // Silla Derecha
            glPushMatrix();
                glTranslatef(-5.0f, 0.0f, 0.3f);
                dibujarBloque(0.5f, 0.5f, 0.5f);
                glTranslatef(0.2f, 0.5f, 0.0f);
                dibujarBloque(0.1f, 0.5f, 0.5f);
            glPopMatrix();

            glPushMatrix();
                glTranslatef(-5.0f, 0.0f, 1.1f);
                dibujarBloque(0.5f, 0.5f, 0.5f);
                glTranslatef(0.2f, 0.5f, 0.0f);
                dibujarBloque(0.1f, 0.5f, 0.5f);
            glPopMatrix();

            glPushMatrix();
                glTranslatef(-5.0f, 0.0f, 1.9f);
                dibujarBloque(0.5f, 0.5f, 0.5f);
                glTranslatef(0.2f, 0.5f, 0.0f);
                dibujarBloque(0.1f, 0.5f, 0.5f);
            glPopMatrix();

            glPushMatrix();
                glTranslatef(-5.0f, 0.0f, 2.7f);
                dibujarBloque(0.5f, 0.5f, 0.5f);
                glTranslatef(0.2f, 0.5f, 0.0f);
                dibujarBloque(0.1f, 0.5f, 0.5f);
            glPopMatrix();

            glPopMatrix();
            // ==========================================================

            }
        }

        // Techo individual de los palcos
        c3i(140, 140, 145);
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(rX_front * cos0, h_levels[3], rZ_front * sin0);
            glVertex3f(rX_front * cos1, h_levels[3], rZ_front * sin1);
            glVertex3f(rX_back * cos1,  h_levels[3], rZ_back * sin1);
            glVertex3f(rX_back * cos0,  h_levels[3], rZ_back * sin0);
        glEnd();
    }
}

// ==========================================================
//ARQUITECTURA DEL CAMPO DE JUEGO Y PISTA
// ==========================================================

static void drawField() {
    #define FX 36.0f
    #define FZ 22.0f

    // Cesped
    c3i(34, 139, 34);
    floor2d(-FX, -FZ, FX, FZ, 0.002f);

    float LY = 0.005f;
    float lw = 0.09f;
    c3i(255, 255, 255);

    // Perímetro
    floor2d(-FX,    -FZ,      FX,    -FZ+lw, LY);
    floor2d(-FX,     FZ-lw,   FX,     FZ,    LY);
    floor2d(-FX,    -FZ,     -FX+lw,  FZ,    LY);
    floor2d( FX-lw, -FZ,      FX,     FZ,    LY);

    /* Línea de medio campo */
    floor2d(-lw/2, -FZ, lw/2, FZ, LY);

    /* Círculo central */
    {
        float CR = 8.2f;
        glBegin(GL_TRIANGLE_STRIP);
        c3i(255, 255, 255);
        for (int i = 0; i <= 80; i++) {
            float a = i * 2.0f * PI / 80;
            glVertex3f((CR+lw)*cosf(a), LY, (CR+lw)*sinf(a));
            glVertex3f((CR-lw)*cosf(a), LY, (CR-lw)*sinf(a));
        }
        glEnd();

        /* Punto central */
        glBegin(GL_TRIANGLE_FAN);
        c3i(255, 255, 255);
        glVertex3f(0.0f, LY, 0.0f);
        for (int i = 0; i <= 24; i++) {
            float a = i * 2.0f * PI / 24;
            glVertex3f(0.18f*cosf(a), LY, 0.18f*sinf(a));
        }
        glEnd();
    }

    /* Arcos de esquina (radio 1u, en cada esquina apuntando hacia adentro) */
    {

        float CX[4]  = { -FX, -FX,  FX,  FX };
        float CZ[4]  = { -FZ,  FZ, -FZ,  FZ };
        float A0[4]  = {  0.0f, 270.0f,  90.0f, 180.0f };
        float A1[4]  = { 90.0f, 360.0f, 180.0f, 270.0f };
        float CR2 = 1.0f;
        for (int c2 = 0; c2 < 4; c2++) {
            glBegin(GL_TRIANGLE_STRIP);
            c3i(255, 255, 255);
            for (int j = 0; j <= 20; j++) {
                float a = D2R(A0[c2] + j*(A1[c2]-A0[c2])/20.0f);
                glVertex3f(CX[c2]+(CR2+lw)*cosf(a), LY, CZ[c2]+(CR2+lw)*sinf(a));
                glVertex3f(CX[c2]+(CR2-lw)*cosf(a), LY, CZ[c2]+(CR2-lw)*sinf(a));
            }
            glEnd();
        }
    }

    /* Áreas y porterías — ambos lados */
    for (int side = 0; side < 2; side++) {
        float sign  = (side == 0) ? -1.0f :  1.0f;
        float fondo = sign * FX;
        float ag_in = sign * (FX - 14.8f);
        float ac_in = sign * (FX -  4.9f);

        float ag_x0 = (side==0) ? ag_in : fondo;
        float ag_x1 = (side==0) ? fondo : ag_in;
        float ac_x0 = (side==0) ? ac_in : fondo;
        float ac_x1 = (side==0) ? fondo : ac_in;

        /* --- Área grande --- */
        floor2d(ag_x0, -16.5f,      ag_x1, -16.5f+lw, LY); /* línea sur */
        floor2d(ag_x0,  16.5f-lw,   ag_x1,  16.5f,    LY); /* línea norte */
        floor2d(ag_in-lw/2, -16.5f, ag_in+lw/2, 16.5f, LY); /* línea interior */

        /* --- Área chica --- */
        floor2d(ac_x0, -7.3f,     ac_x1, -7.3f+lw, LY);
        floor2d(ac_x0,  7.3f-lw,  ac_x1,  7.3f,    LY);
        floor2d(ac_in-lw/2, -7.3f, ac_in+lw/2, 7.3f, LY);

        /* --- Punto penal --- */
        float px = sign * (FX - 9.9f);
        glBegin(GL_TRIANGLE_FAN);
        c3i(255, 255, 255);
        glVertex3f(px, LY, 0.0f);
        for (int i = 0; i <= 24; i++) {
            float a = i * 2.0f * PI / 24;
            glVertex3f(px + 0.18f*cosf(a), LY, 0.18f*sinf(a));
        }
        glEnd();

        // --- Arco del área ---

        {
            float CR    = 8.2f;
            float a_cut = acosf(4.9f / CR);
            float acd   = a_cut * 180.0f / PI;

            float a0, a1;
            if (side == 0) {
                /* portería izquierda */
                a0 = -acd;        /*  ~-53° */
                a1 =  acd;        /*  ~+53° */
            } else {
                /* portería derecha */
                a0 = 180.0f - acd;
                a1 = 180.0f + acd;
            }

            glBegin(GL_TRIANGLE_STRIP);
            c3i(255, 255, 255);
            for (int j = 0; j <= 40; j++) {
                float a = D2R(a0 + j*(a1-a0)/40.0f);
                glVertex3f(px + (CR+lw)*cosf(a), LY, (CR+lw)*sinf(a));
                glVertex3f(px + (CR-lw)*cosf(a), LY, (CR-lw)*sinf(a));
            }
            glEnd();
        }

        // --- Portería ---

        float bx   = fondo;
        float into = -sign;
        float dep  = 1.8f;
        float pw   = 3.3f;
        float ph   = 2.44f;
        float pt   = 0.07f;

        c3i(248, 248, 250);
        /* Postes frontales */
        box(bx,           0.0f,  -pw,    bx+pt*into, ph,  -pw+pt);
        box(bx,           0.0f,   pw-pt, bx+pt*into, ph,   pw   );
        /* Larguero frontal */
        box(bx,           ph-pt, -pw,    bx+pt*into, ph,   pw   );
        /* Postes traseros */
        box(bx+dep*into,  0.0f,  -pw,    bx+dep*into+pt*into, ph, -pw+pt);
        box(bx+dep*into,  0.0f,   pw-pt, bx+dep*into+pt*into, ph,  pw   );
        /* Larguero trasero */
        box(bx+dep*into,  ph-pt, -pw,    bx+dep*into+pt*into, ph,  pw   );
        /* Bases laterales al suelo */
        box(bx+dep*into,  0.0f,  -pw,    bx,  pt,  -pw+pt);
        box(bx+dep*into,  0.0f,   pw-pt, bx,  pt,   pw   );

        /* --- Red --- */
        c3i(235, 235, 235);
        glLineWidth(0.7f);
        glBegin(GL_LINES);
        int nV = 22, nH = 13;

        /* Cara frontal - verticales */
        for (int n = 0; n <= nV; n++) {
            float rz = -pw + n*(pw*2.0f/nV);
            glVertex3f(bx, 0.0f, rz);
            glVertex3f(bx, ph,   rz);
        }
        /* Cara frontal - horizontales */
        for (int n = 0; n <= nH; n++) {
            float ry = n*(ph/nH);
            glVertex3f(bx, ry, -pw);
            glVertex3f(bx, ry,  pw);
        }
        /* Techo - longitudinales */
        for (int n = 0; n <= nV; n++) {
            float rz = -pw + n*(pw*2.0f/nV);
            glVertex3f(bx,           ph, rz);
            glVertex3f(bx+dep*into,  ph, rz);
        }
        /* Techo - transversales */
        for (int n = 0; n <= 8; n++) {
            float rx = bx + dep*into*(float)n/8.0f;
            glVertex3f(rx, ph, -pw);
            glVertex3f(rx, ph,  pw);
        }

        /* Lateral izquierdo */
        for (int n = 0; n <= nH; n++) {
            float ry = n*(ph/nH);
            glVertex3f(bx,          ry, -pw);
            glVertex3f(bx+dep*into, ry, -pw);
        }
        for (int n = 0; n <= 8; n++) {
            float rx = bx + dep*into*(float)n/8.0f;
            glVertex3f(rx, 0.0f, -pw);
            glVertex3f(rx, ph,   -pw);
        }
        /* Lateral derecho */
        for (int n = 0; n <= nH; n++) {
            float ry = n*(ph/nH);
            glVertex3f(bx,          ry, pw);
            glVertex3f(bx+dep*into, ry, pw);
        }
        for (int n = 0; n <= 8; n++) {
            float rx = bx + dep*into*(float)n/8.0f;
            glVertex3f(rx, 0.0f, pw);
            glVertex3f(rx, ph,   pw);
        }
        glEnd();
        glLineWidth(1.0f);
    }

    #undef FX
    #undef FZ
}

// ==========================================================
//ESTRUCTURA: FACHADA Y TECHO
// ==========================================================

static void drawFacadeAndRoof() {
    int i, j;

    // Radios dinámicos basados en la estructura del estadio-sachy.txt
    float radioInternoX = TRACK_A + FILAS_DEF * ROW_D + 10.0f;
    float radioInternoZ = TRACK_B + FILAS_DEF * ROW_D + 10.0f;
    float radioFachadaX = radioInternoX + 15.0f;
    float radioFachadaZ = radioInternoZ + 15.0f;

    // Alturas generales del estadio
    float wallH = 30.4f; // Altura donde se ubica el techo

    // --- PARÁMETROS DEL NUEVO DISEÑO (FACHADA SUSPENDIDA) ---
    float alturaInferior = 4.0f;  // Se separa del suelo (las entradas pasan por debajo)
    float alturaSuperior = 26.0f; // Se separa del techo (que está en 36.5f)
    float abombamiento = 4.0f;

    int numSlices = 200; // Alta resolución horizontal
    int numStacks = 15;  // Segmentos verticales para los paneles

    float colorMetal[3] = {0.53f, 0.54f, 0.57f};
    float colorRojo[3] = {0.80f, 0.10f, 0.10f};

    /* Abertura para que la Torre Norte no choque con la fachada (Oeste = 180°) */
    float towerAngCenter = 180.0f;
    float towerAngMargen = 4.2f;

    /* ---------------------------------------------------------
     * A. GEOMETRÍA DE LA NUEVA FACHADA EXTERIOR SUSPENDIDA
     * --------------------------------------------------------- */
    for (j = 0; j < numStacks; j++) {
        // Progreso vertical (0.0 a 1.0)
        float v1 = (float)j / (float)numStacks;
        float v2 = (float)(j + 1) / (float)numStacks;

        // Curva seno para el abombamiento en el centro de la fachada
        float curva1 = sinf(v1 * PI) * abombamiento;
        float curva2 = sinf(v2 * PI) * abombamiento;

        float rX1 = radioFachadaX + curva1;
        float rZ1 = radioFachadaZ + curva1;
        float rX2 = radioFachadaX + curva2;
        float rZ2 = radioFachadaZ + curva2;

        float y1 = alturaInferior + v1 * (alturaSuperior - alturaInferior);
        float y2 = alturaInferior + v2 * (alturaSuperior - alturaInferior);

        // Cálculo de normales aproximadas para la iluminación
        float ny1 = cosf(v1 * PI);
        float ny2 = cosf(v2 * PI);

        for (i = 0; i < numSlices; i++) {
            float angCentro = (i + 0.5f) * 360.0f / numSlices;

            // Respetar el hueco de la Torre Exterior
            float dTower = fabs(angCentro - towerAngCenter);
            if (dTower > 180.0f) dTower = 360.0f - dTower;
            if (dTower < towerAngMargen) continue;

            // --- AÑADIR HUECO PARA LA TORRE SUR ---
            float dTowerSur = fabs(angCentro - 0.0f);
            if (dTowerSur > 180.0f) dTowerSur = 360.0f - dTowerSur;
            if (dTowerSur < towerAngMargen) continue;

            float theta1 = 2.0f * PI * (float)i / (float)numSlices;
            float theta2 = 2.0f * PI * (float)(i + 1) / (float)numSlices;

            float cos1 = cosf(theta1), sin1 = sinf(theta1);
            float cos2 = cosf(theta2), sin2 = sinf(theta2);

            // Patrón de colores de los paneles
            if ((i % 6 == 0 || i % 9 == 0) && (j % 3 == 0) && (i + j) % 2 != 0) {
                glColor3fv(colorRojo);
            } else {
                glColor3fv(colorMetal);
            }

            // 1. Dibujar el panel sólido (Plancha)
            glBegin(GL_QUADS);
                glNormal3f(cos1, ny1, sin1);
                glVertex3f(rX1 * cos1, y1, rZ1 * sin1); // Abajo izquierda

                glNormal3f(cos2, ny1, sin2);
                glVertex3f(rX1 * cos2, y1, rZ1 * sin2); // Abajo derecha

                glNormal3f(cos2, ny2, sin2);
                glVertex3f(rX2 * cos2, y2, rZ2 * sin2); // Arriba derecha

                glNormal3f(cos1, ny2, sin1);
                glVertex3f(rX2 * cos1, y2, rZ2 * sin1); // Arriba izquierda
            glEnd();

            // 2. Dibujar la línea oscura de separación (marco/unión)
            glColor3f(0.1f, 0.1f, 0.1f);
            glBegin(GL_LINE_LOOP);
                glVertex3f(rX1 * cos1, y1, rZ1 * sin1);
                glVertex3f(rX1 * cos2, y1, rZ1 * sin2);
                glVertex3f(rX2 * cos2, y2, rZ2 * sin2);
                glVertex3f(rX2 * cos1, y2, rZ2 * sin1);
            glEnd();
        }

        // =========================================================
        // 3. PAREDES LATERALES (Cierra Fachada + Palco)
        // =========================================================
        float angulosCorte[4] = {
            180.0f - towerAngMargen,
            180.0f + towerAngMargen,
            360.0f - towerAngMargen,
            0.0f   + towerAngMargen
        };

        for (int k = 0; k < 4; k++) {
            float a = D2R(angulosCorte[k]);
            float cosA = cosf(a), sinA = sinf(a);

            float ex1 = rX1 * cosA, ez1 = rZ1 * sinA;
            float ex2 = rX2 * cosA, ez2 = rZ2 * sinA;
            float ix1 = radioInternoX * cosA, iz1 = radioInternoZ * sinA;
            float ix2 = radioInternoX * cosA, iz2 = radioInternoZ * sinA;

            float nx = -sinA, nz = cosA;
            if (k == 1 || k == 2) { nx = sinA; nz = -cosA; }

            c3i(210, 210, 215);
            glDisable(GL_LIGHTING);
            glBegin(GL_QUADS);
                glNormal3f(nx, 0.0f, nz);
                if (k == 0 || k == 3) {
                    glVertex3f(ix1, y1, iz1); glVertex3f(ex1, y1, ez1);
                    glVertex3f(ex2, y2, ez2); glVertex3f(ix2, y2, iz2);
                } else {
                    glVertex3f(ex1, y1, ez1); glVertex3f(ix1, y1, iz1);
                    glVertex3f(ix2, y2, iz2); glVertex3f(ex2, y2, ez2);
                }
            glEnd();
            glEnable(GL_LIGHTING);

            glColor3f(0.1f, 0.1f, 0.1f);
            glBegin(GL_LINES);
                glVertex3f(ex1, y1, ez1); glVertex3f(ix1, y1, iz1);
                glVertex3f(ex2, y2, ez2); glVertex3f(ix2, y2, iz2);
            glEnd();
        }
    }

    // =========================================================
    // 4. MURO INFERIOR  QUE CIERRA HASTA EL PISO
    // =========================================================
    c3i(100, 100, 105);
    glBegin(GL_QUADS);
    for (i = 0; i < numSlices; i++) {
        float angDeg1 = i * 360.0f / numSlices;
        float angDeg2 = (i + 1) * 360.0f / numSlices;
        float angMid = (angDeg1 + angDeg2) / 2.0f;

        int esHueco = 0;

        // A. Evitar tapar el hueco de las Torres
        float dT1 = fabs(angMid - 180.0f); if (dT1 > 180.0f) dT1 = 360.0f - dT1;
        float dT2 = fabs(angMid - 0.0f);   if (dT2 > 180.0f) dT2 = 360.0f - dT2;
        if (dT1 < towerAngMargen || dT2 < towerAngMargen) esHueco = 1;

        // B. Evitar tapar las Entradas Principales
        float angsEntradas[5] = { 45.0f, 90.0f, 135.0f, 225.0f, 315.0f };
        for(int e=0; e<5; e++) {
            float diff = fabs(angMid - angsEntradas[e]);
            if (diff > 180.0f) diff = 360.0f - diff;
            if (diff < 2.5f) esHueco = 1; // 2.5 grados de margen para liberar la puerta
        }

        // C. Evitar tapar las salidas de evacuación (Vómitos)
        float angsVomitos[16] = { 11.25f, 33.75f, 56.25f, 78.75f, 101.25f, 123.75f, 146.25f, 168.75f, 191.25f, 213.75f, 236.25f, 258.75f, 281.25f, 303.75f, 326.25f, 348.75f };
        for(int v=0; v<16; v++) {
            float diff = fabs(angMid - angsVomitos[v]);
            if (diff > 180.0f) diff = 360.0f - diff;
            if (diff < 1.3f) esHueco = 1; // 1.3 grados para salvar el pasillo del vómito
        }

        // D. Evitar tapar LOS ASCENSORES VIP (Oriente y Occidente)
        float angsAscensores[2] = { 82.3f, 277.7f };
        for(int a=0; a<2; a++) {
            float diff = fabs(angMid - angsAscensores[a]);
            if (diff > 180.0f) diff = 360.0f - diff;
            if (diff < 1.8f) esHueco = 1; // 1.8 grados de margen para la cabina del ascensor
        }

        // Si la computadora detectó que es zona de paso (o ascensor), saltamos al siguiente tramo sin dibujar pared
        if (esHueco) continue;

        float a1 = D2R(angDeg1), a2 = D2R(angDeg2);
        float cos1 = cosf(a1), sin1 = sinf(a1);
        float cos2 = cosf(a2), sin2 = sinf(a2);

        // Trazar el zócalo plomo desde el piso (y=0) hasta la base de la fachada (y=alturaInferior)
        glNormal3f(cos1, 0.0f, sin1);
        glVertex3f(radioFachadaX * cos1, 0.0f, radioFachadaZ * sin1);
        glVertex3f(radioFachadaX * cos2, 0.0f, radioFachadaZ * sin2);
        glVertex3f(radioFachadaX * cos2, alturaInferior, radioFachadaZ * sin2);
        glVertex3f(radioFachadaX * cos1, alturaInferior, radioFachadaZ * sin1);
    }
    glEnd();

    /* ---------------------------------------------------------
     * B. ESTRUCTURA DEL TECHO INDEPENDIENTE
     * --------------------------------------------------------- */
    c3i(238, 238, 242);
    float roofInX = TRACK_A + FILAS_DEF * ROW_D - 10.0f;
    float roofInZ = TRACK_B + FILAS_DEF * ROW_D - 10.0f;

    // Le damos un borde un poco más amplio al techo para que actúe como un "alero" sobre la fachada
    float radioTechoExteriorX = radioFachadaX + 6.0f;
    float radioTechoExteriorZ = radioFachadaZ + 6.0f;

    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= numSlices; i++) {
        float angDegI = i * 360.0f / numSlices;

        float dT = fabs(angDegI - towerAngCenter);
        if (dT > 180.0f) dT = 360.0f - dT;

        // --- Distancia a la Torre Sur (0°) ---
        float dTowerSur = fabs(angDegI - 0.0f);
        if (dTowerSur > 180.0f) dTowerSur = 360.0f - dTowerSur;

        // Hueco de las torres en el techo
        if (dT < towerAngMargen) {
            glEnd(); glBegin(GL_QUAD_STRIP); continue;
        }
        if (dTowerSur < towerAngMargen) {
            glEnd(); glBegin(GL_QUAD_STRIP); continue;
        }

        float a = i * 2.0f * PI / numSlices;
        float cosA = cosf(a);
        float sinA = sinf(a);

        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(radioTechoExteriorX * cosA, wallH, radioTechoExteriorZ * sinA);
        glVertex3f(roofInX * cosA, wallH, roofInZ * sinA);
    }
    glEnd();
}

// ==========================================================
//INTERIORES: PANTALLAS
// ==========================================================

static void drawScreen() {

    float wallH = 32.8f;

   /* PANTALLAS GIGANTES */
    float screenW = 10.0f; float screenH = 6.0f;
    float screenY0 = wallH - 5.8f; // MODIFICADO: Bajado de -1.5f a -5.5f para que cuelguen debajo del techo
    float roofInX = TRACK_A + FILAS_DEF * ROW_D - 8.0f;

    /* Pantalla Este */
    glPushMatrix();
    glTranslatef(roofInX, screenY0, -12.0f); glRotated(-90.0, 0, 1, 0);
    c3i(185, 185, 190); box(-screenW/2.0f - 0.2f, -screenH/2.0f - 0.2f, -0.1f, screenW/2.0f + 0.2f, screenH/2.0f + 0.2f, 0.1f);
    c3i(20, 20, 25); box(-screenW/2.0f, -screenH/2.0f, 0.09f, screenW/2.0f, screenH/2.0f, 0.11f);
    glPopMatrix();

    /* Pantalla Oeste */
    glPushMatrix();
    glTranslatef(-roofInX, screenY0, 18.0f); glRotated(90.0, 0, 1, 0);
    c3i(185, 185, 190); box(-screenW/2.0f - 0.2f, -screenH/2.0f - 0.2f, -0.1f, screenW/2.0f + 0.2f, screenH/2.0f + 0.2f, 0.1f);
    c3i(20, 20, 25); box(-screenW/2.0f, -screenH/2.0f, 0.09f, screenW/2.0f, screenH/2.0f, 0.11f);
    glPopMatrix();
}

// ==========================================================
//TORRE SUR
// ==========================================================
static void drawSouthTower() {
    // Posición opuesta a la torre Norte (+X).
    float tx = TRACK_A + FILAS_DEF * 0.95f + 18.0f;
    float tz = 0.0f;
    float th = 38.0f; // Altura del balcón
    int segs = 32;

    glPushMatrix();
    glTranslatef(tx, 0.0f, tz);

    // =========================================================
    // 1. COLUMNA CENTRAL (Tallo base recto)
    // =========================================================
    c3i(190, 190, 195);
    float rBase = 3.2f;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = i * 2.0f * PI / segs;
        float cosA = cosf(a), sinA = sinf(a);
        glNormal3f(cosA, 0.0f, sinA);
        glVertex3f(rBase * cosA, 0.0f, rBase * sinA);
        glVertex3f(rBase * cosA, th, rBase * sinA);
    }
    glEnd();

    // =========================================================
    // 2. NERVADURAS ESTRUCTURALES (Soportes diagonales)
    // =========================================================
    float rTop = 7.5f;
    float hCuello = 21.0f; // Altura desde dónde nacen los soportes
    c3i(175, 175, 180);
    int numNervaduras = 16;

    for (int i = 0; i < numNervaduras; i++) {
        glPushMatrix();
        glRotatef(i * 360.0f / numNervaduras, 0, 1, 0);

        float grosor = 0.2f;
        glBegin(GL_QUADS);
        // Cara lateral derecha
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(rBase, hCuello, grosor);
        glVertex3f(rTop - 0.2f, th, grosor);
        glVertex3f(rBase, th, grosor);
        glVertex3f(rBase, hCuello, grosor);

        // Cara lateral izquierda
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(rBase, hCuello, -grosor);
        glVertex3f(rBase, th, -grosor);
        glVertex3f(rTop - 0.2f, th, -grosor);
        glVertex3f(rBase, hCuello, -grosor);

        // Cara frontal externa (diagonal)
        glNormal3f(0.8f, -0.6f, 0.0f);
        glVertex3f(rBase, hCuello, grosor);
        glVertex3f(rBase, hCuello, -grosor);
        glVertex3f(rTop - 0.2f, th, -grosor);
        glVertex3f(rTop - 0.2f, th, grosor);
        glEnd();
        glPopMatrix();
    }

    // =========================================================
    // 3. BALCÓN PANORÁMICO Y BARANDA
    // =========================================================
    c3i(130, 130, 135);
    // Piso del balcón
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, th, 0.0f);
    for (int i = 0; i <= segs; i++) {
        glVertex3f(rTop * cosf(i * 2.0f * PI / segs), th, rTop * sinf(i * 2.0f * PI / segs));
    }
    glEnd();

    // Zócalo de concreto
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = i * 2.0f * PI / segs;
        glNormal3f(cosf(a), 0.0f, sinf(a));
        glVertex3f(rTop * cosf(a), th, rTop * sinf(a));
        glVertex3f(rTop * cosf(a), th + 0.4f, rTop * sinf(a));
    }
    glEnd();

    // Vidrio semicurvo
    glDepthMask(GL_FALSE);
    glColor4f(0.7f, 0.75f, 0.8f, 0.45f);
    float hVidrio = th + 1.8f;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = i * 2.0f * PI / segs;
        glVertex3f(rTop * cosf(a), th + 0.4f, rTop * sinf(a));
        glVertex3f(rTop * cosf(a), hVidrio, rTop * sinf(a));
    }
    glEnd();
    glDepthMask(GL_TRUE);

    // Pasamanos Superior
    c3i(160, 60, 50);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = i * 2.0f * PI / segs;
        glVertex3f((rTop - 0.05f) * cosf(a), hVidrio, (rTop - 0.05f) * sinf(a));
        glVertex3f((rTop + 0.05f) * cosf(a), hVidrio, (rTop + 0.05f) * sinf(a));
    }
    glEnd();

    // =========================================================
    // 4. NÚCLEO INTERNO SOBRE EL BALCÓN
    // =========================================================
    float hCoreBase = th;
    float hCoreTop = th + 4.5f;
    float rCore = 4.0f;
    c3i(160, 160, 165);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = i * 2.0f * PI / segs;
        glNormal3f(cosf(a), 0.0f, sinf(a));
        glVertex3f(rCore * cosf(a), hCoreBase, rCore * sinf(a));
        glVertex3f(rCore * cosf(a), hCoreTop, rCore * sinf(a));
    }
    glEnd();

    // =========================================================
    // 5. RED METÁLICA INTERIOR (Andamiaje)
    // =========================================================
    c3i(90, 90, 95);
    glLineWidth(2.0f);
    for(int lvl = 1; lvl <= 5; lvl++) {
        float t = lvl / 6.0f;
        float y = hCoreTop + t * 9.0f;
        float rBulge = sinf(t * PI) * 3.5f;
        float rM = rCore - 0.2f + rBulge; // Sigue la curva por dentro

        glBegin(GL_LINE_LOOP);
        for(int i=0; i<segs; i++) {
            float a = i * 2.0f * PI / segs;
            glVertex3f(rM * cosf(a), y, rM * sinf(a));
        }
        glEnd();
    }
    glLineWidth(1.0f);

    // =========================================================
    // 6. PÉTALOS SUPERPUESTOS (Capa Exterior e Interior)
    // =========================================================
    int pasosV = 12;

    // Dibujamos 2 capas (Capa 1: Interior alta, Capa 0: Exterior abombada)
    for(int capa = 1; capa >= 0; capa--) {
        int numPetalos = 8;

        float offsetAng = (capa == 1) ? (PI / 8.0f) : 0.0f;

        // La capa interior nace más arriba y termina más en punta
        float hBase = hCoreTop - 1.0f + (capa * 1.5f);
        float hTop = th + 12.0f + (capa * 2.5f);

        for(int p = 0; p < numPetalos; p++) {
            float angCentro = p * 2.0f * PI / numPetalos + offsetAng;

            // Color distinto para resaltar la profundidad
            if (capa == 0) c3i(140, 140, 145); // Exterior
            else c3i(110, 110, 115);           // Interior oscuro

            glBegin(GL_QUAD_STRIP);
            for(int i = 0; i <= pasosV; i++) {
                float t = (float)i / pasosV;
                float y = hBase + t * (hTop - hBase);

                // La capa exterior (0) es más abombada que la interior (1)
                float rBulge = sinf(t * PI) * (4.5f - capa * 0.8f);
                float r = rCore + rBulge;

                // Forzamos la curva hacia adentro en la punta superior
                if(t > 0.6f) r -= (t - 0.6f) * 4.0f;

                // Grosor angular del pétalo (se traslapan en la base)
                float anchoBase = (capa == 0) ? 0.22f : 0.15f;
                float anchoAngulo = anchoBase + sinf(t * PI) * 0.1f;
                if(i == pasosV) anchoAngulo = 0.0f;

                float aL = angCentro - anchoAngulo;
                float aR = angCentro + anchoAngulo;

                float ny = (t < 0.5f) ? 0.4f : -0.4f;

                glNormal3f(cosf(aL), ny, sinf(aL));
                glVertex3f(r * cosf(aL), y, r * sinf(aL));

                glNormal3f(cosf(aR), ny, sinf(aR));
                glVertex3f(r * cosf(aR), y, r * sinf(aR));
            }
            glEnd();
        }
    }
    glPopMatrix();
}


// ==========================================================
//TORRE NORTE
// ==========================================================


static void drawNorthTower() {

    float tx = -(TRACK_A + FILAS_DEF * ROW_D + 12.5f);
    float tz = 0.0f;
    float th = 47.0f;

    /* ---- Dimensiones Clave ---- */
    float bW  = 2.8f;   // Semi-ancho frontal de la torre base
    float bD  = 3.2f;   // Semi-profundidad base
    float mW  = 1.6f;   // Grosor robusto de los 4 niveles cilíndricos

    /* =========================================================================
     * 1. CUERPO PRINCIPAL INFERIOR
     * ========================================================================= */
    c3i(215, 35, 35);
    box(tx - bW,        0.0f, tz - bD,        tx + bW,        22.0f, tz + bD);
    box(tx - (bW+0.3f), 0.0f, tz - (bD-0.4f), tx + (bW+0.3f), 22.0f, tz + (bD-0.4f));
    box(tx - (bW-0.4f), 0.0f, tz - (bD+0.2f), tx + (bW-0.4f), 22.0f, tz + (bD+0.2f));

    // Fachada interior: Ventanales verticales de la base
    c3i(140, 185, 205);
    box(tx - bW - 0.32f, 6.0f, tz - 0.8f, tx - bW, 18.0f, tz + 0.8f);

    // Fachada exterior: Pequeñas ventanas traseras
    c3i(20, 20, 25);
    for (int h = 0; h < 4; h++) {
        float hY = 3.0f + (h * 4.5f);
        box(tx + bW, hY, tz - 0.3f, tx + bW + 0.05f, hY + 1.2f, tz + 0.3f);
    }


    /* =========================================================================
     * 2. GRAN MIRADOR CON LAS 3 VENTANAS
     * ========================================================================= */
    float platW = 4.8f;
    float platD = 5.2f;

    // Base inferior del mirador
    c3i(180, 30, 30);
    box(tx - platW + 0.4f, 21.5f, tz - platD + 0.4f, tx + platW - 0.4f, 22.0f, tz + platD - 0.4f);

    // Cuerpo principal del Mirador
    c3i(215, 35, 35);
    box(tx - platW, 22.0f, tz - platD, tx + platW, 25.5f, tz + platD);
    box(tx - (platW + 0.5f), 22.0f, tz - (platD - 0.8f), tx + (platW + 0.5f), 25.5f, tz + (platD - 0.8f));
    box(tx - (platW - 0.8f), 22.0f, tz - (platD + 0.5f), tx + (platW - 0.8f), 25.5f, tz + (platD + 0.5f));

    // Dividimos el espacio en el eje Z de la fachada frontal del mirador
    float zStart = -platD + 1.0f;
    float zEnd   =  platD - 1.0f;
    float totalZSpan = zEnd - zStart;
    float windowZWidth = totalZSpan / 3.0f;

    for (int w = 0; w < 3; w++) {
        float wZMin = zStart + (w * windowZWidth) + 0.2f; // Espaciado entre ventanas
        float wZMax = zStart + ((w + 1) * windowZWidth) - 0.2f;

        // Marco oscuro de la ventana
        c3i(30, 30, 35);
        box(tx - platW - 0.05f, 23.2f, wZMin - 0.05f, tx - platW + 0.05f, 24.6f, wZMax + 0.05f);

        // Vidrio celeste claro
        c3i(140, 185, 205);
        box(tx - platW - 0.12f, 23.3f, wZMin, tx - platW + 0.02f, 24.5f, wZMax);
    }

    // Techo / Visera del mirador
    c3i(190, 30, 30);
    box(tx - platW - 0.2f, 25.5f, tz - platD - 0.2f, tx + platW + 0.2f, 26.5f, tz + platD + 0.2f);


    /* =========================================================================
     * 3. LOS 4 NIVELES SUPERIORES (VERTICULADOS OK)
     * ========================================================================= */
    float startY = 26.5f;
    float levelHeight = 4.2f;

    for (int n = 0; n < 4; n++) {
        float currentY = startY + (n * levelHeight);
        float nextY = currentY + levelHeight;
        float glassMinY = currentY + 0.7f;
        float glassMaxY = nextY - 0.7f;

        // Estructura de concreto Octogonal
        c3i(215, 35, 35);
        box(tx - mW,        currentY, tz - mW,        tx + mW,        nextY, tz + mW);
        box(tx - (mW+0.15f), currentY, tz - (mW-0.2f),  tx + (mW+0.15f), nextY, tz + (mW-0.2f));
        box(tx - (mW-0.2f),  currentY, tz - (mW+0.15f), tx + (mW-0.2f),  nextY, tz + (mW+0.15f));

        // Marcos negros de las ventanas
        c3i(25, 25, 30);
        box(tx - mW - 0.04f, glassMinY - 0.05f, tz - mW - 0.04f, tx + mW + 0.04f, glassMaxY + 0.05f, tz + mW + 0.04f);

        // Vidrios celestes claros
        c3i(140, 185, 205);
        box(tx - mW - 0.08f, glassMinY, tz - mW - 0.08f, tx + mW + 0.08f, glassMaxY, tz + mW + 0.08f);
        box(tx - mW - 0.22f, glassMinY, tz - mW + 0.25f,  tx + mW + 0.22f, glassMaxY, tz + mW - 0.25f);
        box(tx - mW + 0.25f, glassMinY, tz - mW - 0.22f,  tx + mW - 0.25f, glassMaxY, tz + mW + 0.22f);

        // Moldura intermedia de separación
        c3i(170, 25, 25);
        box(tx - mW - 0.15f, nextY - 0.4f, tz - mW - 0.15f, tx + mW + 0.15f, nextY, tz + mW + 0.15f);
    }


    /* =========================================================================
     * 4. CIMA DEL MÁSTIL DELGADA
     * ========================================================================= */
    float topTowerY = startY + (4 * levelHeight);

    c3i(215, 35, 35);
    box(tx - mW, topTowerY, tz - mW, tx + mW, th, tz + mW);
    box(tx - (mW + 0.1f), topTowerY, tz - (mW - 0.1f), tx + (mW + 0.1f), th, tz + (mW - 0.1f));
    box(tx - (mW - 0.1f), topTowerY, tz - (mW + 0.1f), tx + (mW - 0.1f), th, tz + (mW + 0.1f));


    /* =========================================================================
     * 5. ASTA METÁLICA Y BANDERA
     * ========================================================================= */
    c3i(230, 230, 235);
    box(tx - 0.06f, th, tz - 0.06f, tx + 0.06f, th + 8.5f, tz + 0.06f);

    float bY0 = th + 5.0f;
    float bY1 = th + 8.0f;
    float fS  = 1.1f;

    c3i(215, 20, 30);
    box(tx - 0.03f, bY0, tz - fS, tx + 0.03f, bY1, tz);
    c3i(245, 245, 245);
    box(tx - 0.03f, bY0, tz - (fS * 2.0f), tx + 0.03f, bY1, tz - fS);
    c3i(215, 20, 30);
    box(tx - 0.03f, bY0, tz - (fS * 3.0f), tx + 0.03f, bY1, tz - (fS * 2.0f));
}

// ==========================================================
// PISTA DE ATLETISMO
// ==========================================================

static void drawTrack() {
    int i, segs = 180;

    /* Pista Azul */
    c3i(35, 95, 185);
    glBegin(GL_QUAD_STRIP);
    for (i = 0; i <= segs; i++) {
        float a = i * 2.0f * PI / segs;
        glVertex3f( TRACK_A          * cosf(a), 0.001f,  TRACK_B          * sinf(a));
        glVertex3f((TRACK_A + 10.0f) * cosf(a), 0.001f, (TRACK_B + 10.0f) * sinf(a));
    }
    glEnd();

    /* Líneas de carril */
    c3i(255, 255, 255);
    for (int lane = 1; lane <= 6; lane++) {
        float rA = TRACK_A + (lane * 1.6f);
        float rB = TRACK_B + (lane * 1.6f);
        glBegin(GL_LINE_LOOP);
        for (i = 0; i < segs; i++) {
            float a = i * 2.0f * PI / segs;
            glVertex3f(rA * cosf(a), 0.003f, rB * sinf(a));
        }
        glEnd();
    }
}

// ==========================================================
//REFLECTORES INTERIORES
// ==========================================================
static void drawInteriorReflectorRing() {
    int r;
    float wallH = 30.1f;

    float roofInnerX = TRACK_A + FILAS_DEF * ROW_D - 6.0f;
    float roofInnerZ = TRACK_B + FILAS_DEF * ROW_D - 6.0f;

    int numReflectors = 32;
    float reflectorY = wallH;
    float aimAngleDown = -25.0f;

    for (r = 0; r < numReflectors; r++) {
        float angleDeg = (float)r * 360.0f / (float)numReflectors;

        // Evitar dibujar reflectores en el hueco de la torre del marcador
        float towerAngCenter = 180.0f;
        float towerAngMargen = 5.0f;
        float dT = fabs(angleDeg - towerAngCenter);
        if (dT > 180.0f) dT = 360.0f - dT;
        if (dT < towerAngMargen) continue;

        float dTowerSur = fabs(angleDeg - 0.0f);
        if (dTowerSur > 180.0f) dTowerSur = 360.0f - dTowerSur;
        if (dTowerSur < towerAngMargen) continue;

        float angRad = D2R(angleDeg);
        float cosA = cosf(angRad);
        float sinA = sinf(angRad);

        glPushMatrix();
        // Posicionamiento exacto en el perímetro interno del techo
        glTranslatef(roofInnerX * cosA, reflectorY, roofInnerZ * sinA);

        /* Soporte vertical que se ancla al techo */
        glPushMatrix();
        c3i(40, 40, 45); // Metal oscuro estructural
        box(-0.05f, 0.0f, -0.05f, 0.05f, 0.2f, 0.05f);
        glPopMatrix();

        // Orientación: Apuntar hacia el centro de la cancha e inclinar hacia abajo
        glRotated(angleDeg + 180.0, 0.0, 1.0, 0.0);
        glRotated(aimAngleDown, 1.0, 0.0, 0.0);

        // Carcasa del Reflector
        c3i(20, 20, 22);
        box(-0.25f, -0.12f, -0.12f, 0.25f, 0.12f, 0.12f);

        // Lente emisor de luz (Efecto incandescente)
        c3i(255, 255, 210);
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-0.22f, -0.09f, 0.121f);
        glVertex3f( 0.22f, -0.09f, 0.121f);
        glVertex3f( 0.22f,  0.09f, 0.121f);
        glVertex3f(-0.22f,  0.09f, 0.121f);
        glEnd();

        glPopMatrix();
    }
}

// ==========================================================
//TORRES DE ILUMINACIÓN EXTERIOR
// ==========================================================

static void drawPolygonalExtrusion(int sides, float inner_r, float height, int caps) {
    float angle_step = 360.0f / sides;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= sides; i++) {
        float angle_rad = D2R(i * angle_step);
        float cos_a = cosf(angle_rad);
        float sin_a = sinf(angle_rad);
        glNormal3f(cos_a, 0.0f, sin_a); // Normal lateral
        glVertex3f(inner_r * cos_a, 0.0f, inner_r * sin_a); // Vértice inferior
        glVertex3f(inner_r * cos_a, height, inner_r * sin_a); // Vértice superior
    }
    glEnd();

    if (caps) {
        // Tapa inferior
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(0.0f, 0.0f, 0.0f);
        for (int i = 0; i <= sides; i++) {
            float angle_rad = D2R(i * angle_step);
            glVertex3f(inner_r * cosf(angle_rad), 0.0f, inner_r * sinf(angle_rad));
        }
        glEnd();
        // Tapa superior
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        for (int i = sides; i >= 0; i--) {
            float angle_rad = D2R(i * angle_step);
            glVertex3f(inner_r * cosf(angle_rad), height, inner_r * sinf(angle_rad));
        }
        glEnd();
    }
}

static void drawSteps(float radius) {
    c3i(140, 140, 145);
    int numSteps = (int)(EXT_TOWER_H * 0.9f); // Escalones hasta casi la cima
    for (int i = 1; i < numSteps; i++) {
        float y = i * 1.0f; // Un escalón cada metro
        glPushMatrix();
        glTranslatef(0.0f, y, radius + 0.01f); // Posición radial del poste

        // Soporte horizontal
        box(-0.02f, -0.02f, -0.1f, 0.02f, 0.02f, 0.1f);

        // Gancho vertical
        glTranslatef(0.0f, 0.0f, 0.1f);
        box(-0.02f, -0.02f, 0.0f, 0.02f, 0.1f, 0.04f);
        glPopMatrix();
    }
}

static void drawLightTowerHead() {
    // Soporte octogonal principal
    c3i(120, 120, 125);
    glPushMatrix();
    glRotated(22.5, 0, 1, 0); // Orientar el octógono
    drawPolygonalExtrusion(8, 2.0f, 0.2f, 1); // Soporte octogonal principal con tapas
    glPopMatrix();

    // 8 Paneles de iluminación rectangulares
    for (int i = 0; i < 8; i++) {
        float angle = i * 45.0f;
        glPushMatrix();
        glRotated(angle, 0, 1, 0);
        glTranslatef(2.3f, 0.1f, 0.0f); // Posición radial
        glRotated(-15.0, 0, 0, 1); // Inclinación hacia abajo (de las fotos)

        // Panel frontal emisora (luz)
        c3i(230, 230, 180);
        box(-0.3f, 0.0f, -0.4f, 0.3f, 0.01f, 0.4f);

        // Marco metálico posterior
        c3i(100, 100, 105);
        box(-0.35f, -0.05f, -0.45f, 0.35f, 0.0f, 0.45f);
        glPopMatrix();
    }
}
static void drawExteriorLightTower() {
    // 1. Base de concreto y metal con pernos
    c3i(180, 180, 185);
    drawPolygonalExtrusion(12, EXT_TOWER_R * 1.5f, 0.8f, 1);

    // Placa base de metal
    c3i(160, 160, 165);
    glTranslatef(0.0f, 0.8f, 0.0f);
    drawPolygonalExtrusion(12, EXT_TOWER_R * 1.3f, 0.15f, 1);

    // Pernos (6 pernos visibles)
    c3i(120, 120, 125);
    for (int p = 0; p < 6; p++) {
        float angle = p * 60.0f;
        glPushMatrix();
        glRotated(angle, 0, 1, 0);
        glTranslatef(EXT_TOWER_R * 1.1f, 0.0f, 0.0f);
        drawPolygonalExtrusion(6, 0.06f, 0.2f, 1);
        glPopMatrix();
    }
    glTranslatef(0.0f, 0.15f, 0.0f);

    // 2. Poste metálico segmentado y estriado - CORREGIDO
    c3i(160, 160, 165);
    float posteHeight = EXT_TOWER_H - 0.5f; // Altura total que debe alcanzar
    int numSegments = 6; // Aumentar segmentos
    float segmentHeight = posteHeight / numSegments;

    for (int s = 0; s < numSegments; s++) {
        glPushMatrix();
        glTranslatef(0.0f, s * segmentHeight, 0.0f);
        drawPolygonalExtrusion(12, EXT_TOWER_R, segmentHeight, 0);
        glPopMatrix();
    }

    // 3. Escalones en forma de L
    drawSteps(EXT_TOWER_R);

    // 4. Cabezal de iluminación complejo de 8 paneles
    glTranslatef(0.0f, posteHeight + 0.3f, 0.0f);
    drawLightTowerHead();
}
static void drawExteriorLightTowers() {
    float extX = TRACK_A + FILAS_DEF * ROW_D + 6.0f; // Fachada exterior


    if (extTowerPositions[0].x == 0.0f && extTowerPositions[0].z == 0.0f) {

        float baseOffset = 45.0f; // Más separación base del estadio (eje X)
        float triangularDepth = 14.0f;
        float towerSpacingZ = 25.0f; // Distancia entre las torres de la base

        /* Grupo Derecho en Triángulo */
        extTowerPositions[0] = (TowerPos){ extX + baseOffset, -towerSpacingZ }; // Base inferior
        extTowerPositions[1] = (TowerPos){ extX + baseOffset + triangularDepth, 0.0f };
        extTowerPositions[2] = (TowerPos){ extX + baseOffset, towerSpacingZ }; // Base superior

        /* Grupo Izquierdo  en Triángulo (espejado) */
        extTowerPositions[3] = (TowerPos){ -(extX + baseOffset), -towerSpacingZ }; // Base inferior
        extTowerPositions[4] = (TowerPos){ -(extX + baseOffset + triangularDepth), 0.0f };
        extTowerPositions[5] = (TowerPos){ -(extX + baseOffset), towerSpacingZ }; // Base superior
    }

    for (int i = 0; i < numExteriorTowers; i++) {
        glPushMatrix();
        glTranslatef(extTowerPositions[i].x, 0.0f, extTowerPositions[i].z);
        drawExteriorLightTower();
        glPopMatrix();
    }
}

// ==========================================================
//EXPLANADA Y REJAS PERIMETRALES
// ==========================================================

static void drawPlazaExterior() {
    /* Piso de concreto claro solo en el EXTERIOR (forma de dona) */
    c3i(130, 130, 135);

    // Radios exteriores (donde están las rejas)
    float fRx = 165.0f;
    float fRz = 135.0f;

    // Radios interiores (justo pegados a la fachada exterior del estadio)
    float inRx = 100.0f;
    float inRz = 86.0f;

    glBegin(GL_QUAD_STRIP);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for(int i = 0; i <= 360; i += 2) {
        float a = D2R(i);
        // Vértice interior (pegado al estadio)
        glVertex3f(inRx * cosf(a), -0.005f, inRz * sinf(a));
        // Vértice exterior (pegado a las rejas)
        glVertex3f(fRx * cosf(a), -0.005f, fRz * sinf(a));
    }
    glEnd();
}

static void drawPerimeterFence() {
    float fRx = 165.0f; // Radio en X
    float fRz = 135.0f; // Radio en Z

    float baseHeight = 0.6f;  // Altura del zócalo
    float fenceHeight = 4.5f; // Altura total
    int numBars = 1000;

    /* 1. Zócalo / Murito base de concreto */
    c3i(160, 160, 165);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 360; i += 2) {
        float a = D2R(i);

        if ((i > 80 && i < 100) || (i > 260 && i < 280)) {
            glEnd(); glBegin(GL_QUAD_STRIP); continue;
        }
        glNormal3f(cosf(a), 0.0f, sinf(a));
        glVertex3f(fRx * cosf(a), 0.0f, fRz * sinf(a));
        glVertex3f(fRx * cosf(a), baseHeight, fRz * sinf(a));
    }
    glEnd();

    /* 2. Rieles metálicos horizontales */
    c3i(90, 90, 95);
    for(int h = 1; h <= 3; h++) {
        float yPos = baseHeight + h * 1.1f;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 360; i += 2) {
            float a = D2R(i);
            if ((i > 80 && i < 100) || (i > 260 && i < 280)) {
                glEnd(); glBegin(GL_QUAD_STRIP); continue;
            }
            glNormal3f(cosf(a), 0.0f, sinf(a));
            glVertex3f(fRx * cosf(a), yPos - 0.05f, fRz * sinf(a));
            glVertex3f(fRx * cosf(a), yPos + 0.05f, fRz * sinf(a));
        }
        glEnd();
    }

    /* 3. Columnas gruesas y Rejas verticales normales */
    for (int i = 0; i < numBars; i++) {
        float angDeg = i * 360.0f / numBars;
        if ((angDeg > 80 && angDeg < 100) || (angDeg > 260 && angDeg < 280)) continue;

        float a = D2R(angDeg);
        float px = fRx * cosf(a);
        float pz = fRz * sinf(a);

        if (i % 20 == 0) {
            glPushMatrix();
            glTranslatef(px, 0.0f, pz);
            glRotated(-angDeg, 0.0, 1.0, 0.0);
            c3i(130, 130, 135);
            box(-0.3f, 0.0f, -0.3f, 0.3f, fenceHeight + 0.2f, 0.3f);
            glPopMatrix();
        } else {
            glPushMatrix();
            glTranslatef(px, baseHeight, pz);
            glRotated(-angDeg, 0.0, 1.0, 0.0);
            c3i(70, 70, 75);
            box(-0.03f, 0.0f, -0.03f, 0.03f, fenceHeight - baseHeight, 0.03f);
            glPopMatrix();
        }
    }

    /* 4. PORTONES DE SALIDA  */
    for (int gap = 0; gap < 2; gap++) {
        int startAng = (gap == 0) ? 80 : 260;
        int endAng = startAng + 20;

        // Marco superior metálico de los portones
        c3i(50, 50, 55);
        glBegin(GL_QUAD_STRIP);
        for (int i = startAng; i <= endAng; i += 2) {
            float a = D2R(i);
            glNormal3f(cosf(a), 0.0f, sinf(a));
            glVertex3f(fRx * cosf(a), fenceHeight, fRz * sinf(a));
            glVertex3f(fRx * cosf(a), fenceHeight + 0.4f, fRz * sinf(a));
        }
        glEnd();

        // Rejas de las puertas
        int gateBars = 80;
        for (int i = 0; i <= gateBars; i++) {
            float angDeg = startAng + (float)i * 20.0f / gateBars;
            float a = D2R(angDeg);
            float px = fRx * cosf(a);
            float pz = fRz * sinf(a);

            // Postes estructurales del portón
            if (i % 20 == 0) {
                glPushMatrix();
                glTranslatef(px, 0.0f, pz);
                glRotated(-angDeg, 0.0, 1.0, 0.0);
                c3i(40, 40, 45);
                box(-0.15f, 0.0f, -0.15f, 0.15f, fenceHeight, 0.15f);
                glPopMatrix();
            } else {
                // Rejas del portón
                glPushMatrix();
                glTranslatef(px, 0.0f, pz);
                glRotated(-angDeg, 0.0, 1.0, 0.0);
                c3i(55, 55, 60);
                box(-0.04f, 0.0f, -0.04f, 0.04f, fenceHeight, 0.04f);
                glPopMatrix();
            }
        }
    }
}

// ==========================================================
//MOBILIARIO DE EXPLANADA
// ==========================================================
static void drawBikeRacks(float cx, float cz, float angle) {
    glPushMatrix();
    glTranslatef(cx, 0.0f, cz);
    glRotated(angle, 0.0, 1.0, 0.0);

    int numRacks = 8;        // Cantidad de barras por grupo
    float spacing = 1.3f;    // Separación entre cada barra

    // Color gris oscuro metálico para los tubos
    c3i(100, 100, 105);

    for(int i = 0; i < numRacks; i++) {
        float zPos = i * spacing;

        // Pata izquierda
        box(-0.8f, 0.0f, zPos - 0.06f, -0.68f, 1.1f, zPos + 0.06f);
        // Pata derecha
        box(0.68f, 0.0f, zPos - 0.06f, 0.8f, 1.1f, zPos + 0.06f);
        // Barra superior
        box(-0.8f, 0.98f, zPos - 0.06f, 0.8f, 1.1f, zPos + 0.06f);
    }
    glPopMatrix();
}

// ==========================================================
//SEÑALIZACIÓN
// ==========================================================

static void drawLetterBlock(char c, float y) {
    glPushMatrix();
    // Posicionamos la letra en la altura Y indicada, sobresaliendo de la cara Z (0.61f)
    glTranslatef(0.0f, y, 0.61f);
    float d = 0.05f; // Grosor de la letra 3D

    switch(c) {
        case 'S':
            box(-0.4f, 0.3f, 0.0f, 0.4f, 0.4f, d);      // Top
            box(-0.4f, -0.05f, 0.0f, 0.4f, 0.05f, d);   // Mid
            box(-0.4f, -0.4f, 0.0f, 0.4f, -0.3f, d);    // Bot
            box(-0.4f, -0.05f, 0.0f, -0.3f, 0.4f, d);   // Top-Left
            box(0.3f, -0.4f, 0.0f, 0.4f, 0.05f, d);     // Bot-Right
            break;
        case 'U':
            box(-0.4f, -0.4f, 0.0f, -0.3f, 0.4f, d);    // Left
            box(0.3f, -0.4f, 0.0f, 0.4f, 0.4f, d);      // Right
            box(-0.4f, -0.4f, 0.0f, 0.4f, -0.3f, d);    // Bot
            break;
        case 'R':
            box(-0.4f, -0.4f, 0.0f, -0.3f, 0.4f, d);    // Left
            box(-0.3f, 0.3f, 0.0f, 0.3f, 0.4f, d);      // Top
            box(0.3f, 0.0f, 0.0f, 0.4f, 0.4f, d);       // Right-Top
            box(-0.3f, -0.05f, 0.0f, 0.3f, 0.05f, d);   // Mid
            glPushMatrix();

            glTranslatef(0.15f, -0.2f, 0.0f);
            glRotated(35.0, 0.0, 0.0, 1.0);
            box(-0.05f, -0.25f, 0.0f, 0.05f, 0.25f, d); // Diagonal
            glPopMatrix();
            break;
        case 'N':
            box(-0.4f, -0.4f, 0.0f, -0.3f, 0.4f, d);    // Left
            box(0.3f, -0.4f, 0.0f, 0.4f, 0.4f, d);      // Right
            glPushMatrix();

            glRotated(40.0, 0.0, 0.0, 1.0);
            box(-0.05f, -0.55f, 0.0f, 0.05f, 0.55f, d);   // Diagonal
            glPopMatrix();
            break;
        case 'O':
            box(-0.4f, -0.4f, 0.0f, -0.3f, 0.4f, d);    // Left
            box(0.3f, -0.4f, 0.0f, 0.4f, 0.4f, d);      // Right
            box(-0.3f, 0.3f, 0.0f, 0.3f, 0.4f, d);      // Top
            box(-0.3f, -0.4f, 0.0f, 0.3f, -0.3f, d);    // Bot
            break;
        case 'T':
            box(-0.4f, 0.3f, 0.0f, 0.4f, 0.4f, d);      // Top
            box(-0.05f, -0.4f, 0.0f, 0.05f, 0.3f, d);   // Mid-Vertical
            break;
        case 'E':
            box(-0.4f, -0.4f, 0.0f, -0.3f, 0.4f, d);    // Left
            box(-0.3f, 0.3f, 0.0f, 0.4f, 0.4f, d);      // Top
            box(-0.3f, -0.05f, 0.0f, 0.3f, 0.05f, d);   // Mid
            box(-0.3f, -0.4f, 0.0f, 0.4f, -0.3f, d);    // Bot
            break;
    }
    glPopMatrix();
}

static void drawSignageTotems() {

    struct { float x, z, angle; const char* text; } totems[4] = {
        { -18.0f, 118.0f, 0.0f, "SUR" },      // Sur: Al costado izquierdo saliendo
        { 18.0f, -118.0f, 180.0f, "NORTE" },  // Norte: Al costado izquierdo saliendo
        { 135.0f, -18.0f, 90.0f, "ESTE" },    // Este: Al costado
        { -135.0f, 18.0f, -90.0f, "OESTE" }   // Oeste: Al costado
    };

    for (int t = 0; t < 4; t++) {
        glPushMatrix();
        glTranslatef(totems[t].x, 0.0f, totems[t].z);
        glRotated(totems[t].angle, 0.0, 1.0, 0.0);

        /* Base del tótem (Gris claro) */
        c3i(235, 235, 240);
        box(-2.0f, 0.0f, -0.6f, 2.0f, 4.5f, 0.6f);

        /* Cabezal del tótem */
        c3i(75, 80, 85);
        box(-2.0f, 4.5f, -0.6f, 2.0f, 10.5f, 0.6f);

        /* Renderizar la palabra verticalmente */
        c3i(230, 130, 40); // Naranja característico

        int len = 0;
        while(totems[t].text[len] != '\0') len++;

        // Calculamos el inicio en Y para que la palabra siempre quede centrada
        float startY = 7.5f + ((len - 1) * 0.5f);

        for(int l = 0; l < len; l++) {
            // Dibujamos cada letra con una separación de 1.0f hacia abajo
            drawLetterBlock(totems[t].text[l], startY - (l * 1.0f));
        }

        glPopMatrix();
    }
}

// ==========================================================
//BARANDA PERIMETRAL
// ==========================================================
static void drawInnerBarrier() {
    int segs = 360; // Mayor resolución para que la curva sea suave
    float radiusX = TRACK_A + 10.5f; // Borde exacto donde empieza la grada
    float radiusZ = TRACK_B + 10.5f;

    float hZocalo = 0.3f; // Murito de concreto base (30 cm)
    float hVidrio = 1.5f; // Altura total de la baranda (1.5 m)

    int numEntradas = 5;
    float entAngulos[] = { 45.0f, 90.0f, 135.0f, 225.0f, 315.0f };

    // Función lambda para saber si hay puerta O escalera
    auto esHuecoEntrada = [&](float angDeg) -> int {
        // 1. Verificar si estamos frente a un túnel / puerta
        for (int e = 0; e < numEntradas; e++) {
            float margen = (entAngulos[e] == 180.0f) ? 4.0f : 2.5f;
            float d = fabs(angDeg - entAngulos[e]);
            if (d > 180.0f) d = 360.0f - d;
            if (d < margen) return 1; // Es un hueco de puerta
        }

        // 2. Verificar si estamos frente a una escalera (módulos de 22.5°)
        float modA = fmodf(angDeg, 22.5f);
        if (modA < 1.2f || modA > 21.3f) return 1; // Es un hueco de escalera

        return 0; // No es ni puerta ni escalera, dibujar baranda
    };

    /* 1. ZÓCALO DE CONCRETO (BASE) */
    c3i(140, 140, 145);
    glBegin(GL_QUAD_STRIP);
    for(int i = 0; i <= segs; i++) {
        float angDeg = i * 360.0f / segs;
        if (esHuecoEntrada(angDeg)) { glEnd(); glBegin(GL_QUAD_STRIP); continue; }

        float a = D2R(angDeg);
        float cosA = cosf(a), sinA = sinf(a);

        glNormal3f(-cosA, 0.0f, -sinA); // Mirando hacia la cancha
        glVertex3f(radiusX * cosA, 0.0f, radiusZ * sinA);
        glVertex3f(radiusX * cosA, hZocalo, radiusZ * sinA);
    }
    glEnd();

    /* 2. PANELES DE ACRÍLICO / VIDRIO */
    // Usamos glColor4f para darle transparencia (Alpha = 0.35f)
    glColor4f(0.85f, 0.90f, 0.95f, 0.35f);

    // Apagamos la máscara de profundidad para que el vidrio no vuelva invisible lo que hay detrás
    glDepthMask(GL_FALSE);

    glBegin(GL_QUAD_STRIP);
    for(int i = 0; i <= segs; i++) {
        float angDeg = i * 360.0f / segs;
        if (esHuecoEntrada(angDeg)) { glEnd(); glBegin(GL_QUAD_STRIP); continue; }

        float a = D2R(angDeg);
        float cosA = cosf(a), sinA = sinf(a);

        glNormal3f(-cosA, 0.0f, -sinA);
        glVertex3f(radiusX * cosA, hZocalo, radiusZ * sinA);
        glVertex3f(radiusX * cosA, hVidrio, radiusZ * sinA);
    }
    glEnd();

    // Volvemos a prender la máscara de profundidad
    glDepthMask(GL_TRUE);

    /* 3. POSTES METÁLICOS Y PASAMANOS SUPERIOR */
    c3i(90, 90, 95); // Gris metálico oscuro

    // Pasamanos (borde superior continuo)
    glBegin(GL_QUAD_STRIP);
    for(int i = 0; i <= segs; i++) {
        float angDeg = i * 360.0f / segs;
        if (esHuecoEntrada(angDeg)) { glEnd(); glBegin(GL_QUAD_STRIP); continue; }

        float a = D2R(angDeg);
        float cosA = cosf(a), sinA = sinf(a);

        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f((radiusX - 0.03f) * cosA, hVidrio, (radiusZ - 0.03f) * sinA);
        glVertex3f((radiusX + 0.03f) * cosA, hVidrio, (radiusZ + 0.03f) * sinA);
    }
    glEnd();

    // Postes verticales (Dibujamos uno cada 2 grados)
    for(int i = 0; i <= segs; i += 2) {
        float angDeg = i * 360.0f / segs;
        if (esHuecoEntrada(angDeg)) continue;

        float a = D2R(angDeg);
        float px = radiusX * cosf(a);
        float pz = radiusZ * sinf(a);

        glPushMatrix();
        glTranslatef(px, hZocalo, pz);
        glRotated(-angDeg, 0, 1, 0); // Rotar para que el poste mire hacia el centro

        // Dibujamos el parante metálico
        box(-0.03f, 0.0f, -0.03f, 0.03f, hVidrio - hZocalo, 0.03f);
        glPopMatrix();
    }
}

// ==========================================================
//SUELO DE ANILLO INTERNO
// ==========================================================
static void drawInternalConcourseFloor() {
    int segs = 180;

    // Desde la pared interna (debajo de la primera grada)
    float inRx = TRACK_A + 10.5f;
    float inRz = TRACK_B + 10.5f;

    // hasta chocar con la pared de la fachada exterior
    float outRx = TRACK_A + FILAS_DEF * ROW_D + 26.0f;
    float outRz = TRACK_B + FILAS_DEF * ROW_D + 26.0f;

    c3i(100, 100, 105); // Concreto pulido oscuro para el pasillo interior

    glBegin(GL_QUAD_STRIP);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for(int i = 0; i <= segs; i++) {
        float a = i * 2.0f * PI / segs;
        float cosA = cosf(a);
        float sinA = sinf(a);

        // Dibujamos el piso a nivel del suelo (Y = 0.005f), conectando los vómitos y las puertas de calle
        glVertex3f(inRx * cosA, 0.005f, inRz * sinA);
        glVertex3f(outRx * cosA, 0.005f, outRz * sinA);
    }
    glEnd();
}

// ==========================================================
//JUGADORES
// ==========================================================
static void drawPlayer(float x, float z, float rot, int team, int role) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotated(rot, 0.0, 1.0, 0.0);

    // Colores según equipo y rol (0=Arquero, 1=Jugador de campo)
    int rT, gT, bT; // Torso
    int rP, gP, bP; // Pantalón

    if (team == 0) { // PERÚ (Local)
        if (role == 0) { rT=230; gT=200; bT=30; rP=30; gP=30; bP=35; } // GK (Gallese de amarillo/negro)
        else { rT=245; gT=245; bT=250; rP=245; gP=245; bP=250; }       // Jugadores (Todo Blanco)
    } else { // NUEVA ZELANDA (Visitante)
        if (role == 0) { rT=50; gT=160; bT=80; rP=30; gP=30; bP=35; }  // GK (Marinovic de verde)
        else { rT=25; gT=25; bT=30; rP=25; gP=25; bP=30; }             // Jugadores (Todo Negro)
    }

    // Zapatos (Chimpunes)
    c3i(30, 30, 35);
    box(-0.15f, 0.0f, -0.15f, -0.01f, 0.06f, 0.1f);
    box(0.01f, 0.0f, -0.15f, 0.15f, 0.06f, 0.1f);

    // Medias (Blancas para Perú, Negras para NZ)
    if(team == 0) c3i(240, 240, 245); else c3i(25, 25, 30);
    box(-0.13f, 0.06f, -0.09f, -0.01f, 0.25f, 0.09f);
    box(0.01f, 0.06f, -0.09f, 0.13f, 0.25f, 0.09f);

    // Piel (Piernas y Brazos)
    c3i(210, 160, 130);
    box(-0.12f, 0.25f, -0.08f, -0.02f, 0.45f, 0.08f); // Pierna Izq
    box(0.02f, 0.25f, -0.08f, 0.12f, 0.45f, 0.08f);   // Pierna Der
    box(-0.33f, 0.8f, -0.06f, -0.22f, 1.3f, 0.06f);   // Brazo Izq
    box(0.22f, 0.8f, -0.06f, 0.33f, 1.3f, 0.06f);     // Brazo Der

    // Pantalón (Short)
    c3i(rP, gP, bP);
    box(-0.16f, 0.45f, -0.11f, 0.16f, 0.9f, 0.11f);

    // Torso (Camiseta)
    c3i(rT, gT, bT);
    box(-0.2f, 0.9f, -0.12f, 0.2f, 1.5f, 0.12f);
    box(-0.35f, 1.3f, -0.08f, -0.2f, 1.5f, 0.08f); // Manga Izq
    box(0.2f, 1.3f, -0.08f, 0.35f, 1.5f, 0.08f);   // Manga Der

    // Franja Roja Diagonal (Solo Perú, Jugadores de campo)
    if (team == 0 && role == 1) {
        c3i(210, 30, 40);
        // Franja Pecho (Hombro izquierdo a cadera derecha)
        glPushMatrix();
        glTranslatef(0.0f, 1.2f, 0.121f);
        glRotated(-40.0, 0.0, 0.0, 1.0);
        box(-0.06f, -0.38f, 0.0f, 0.06f, 0.38f, 0.01f);
        glPopMatrix();
        // Franja Espalda
        glPushMatrix();
        glTranslatef(0.0f, 1.2f, -0.121f);
        glRotated(40.0, 0.0, 0.0, 1.0);
        box(-0.06f, -0.38f, -0.01f, 0.06f, 0.38f, 0.0f);
        glPopMatrix();
    }

    // ==========================================
    // CABEZA Y ROSTRO
    // ==========================================
    c3i(210, 160, 130);
    box(-0.1f, 1.5f, -0.1f, 0.1f, 1.75f, 0.1f); // Cabeza base

    float fZ = 0.101f; // Panel frontal exacto de la cara

    // Ojos (Negros)
    c3i(20, 20, 20);
    box(-0.05f, 1.65f, fZ, -0.02f, 1.68f, fZ + 0.01f); // Ojo Izq
    box(0.02f, 1.65f, fZ, 0.05f, 1.68f, fZ + 0.01f);   // Ojo Der

    // Nariz (Tono de piel más oscuro y con relieve)
    c3i(180, 135, 110);
    box(-0.015f, 1.59f, fZ, 0.015f, 1.63f, fZ + 0.02f);

    // Boca (Rojiza oscura)
    c3i(50, 20, 20);
    box(-0.04f, 1.55f, fZ, 0.04f, 1.565f, fZ + 0.01f);

    // Pelo
    c3i(20, 20, 20);
    box(-0.11f, 1.7f, -0.11f, 0.11f, 1.8f, 0.11f);

    glPopMatrix();
}

// ==========================================================
//CUERPO TÉCNICO Y SUPLENTES
// ==========================================================
static void drawStaff(float x, float y, float z, float rot, int team, int role, int pose) {
    // role: 0 = Director Técnico (Traje), 1 = Asistente/Suplente (Buzo)
    // pose: 0 = Sentado en la banca, 1 = Parado en la zona técnica

    glPushMatrix();
    glTranslatef(x, y, z);
    glRotated(rot, 0.0, 1.0, 0.0);

    // --- COLORES SEGÚN EQUIPO Y ROL ---
    float rT, gT, bT; // Torso (Casaca/Saco)
    float rP = 0.15f, gP = 0.15f, bP = 0.15f; // Pantalón oscuro por defecto

    if (role == 0) {
        // DT: Saco elegante oscuro
        rT = 0.12f; gT = 0.12f; bT = 0.12f;
    } else {
        // Asistentes/Suplentes: Buzo del equipo
        if (team == 0) { rT = 0.85f; gT = 0.1f; bT = 0.1f; } // Buzo Rojo (Perú)
        else { rT = 0.2f; gT = 0.2f; bT = 0.2f; } // Buzo Negro (NZ)
    }

    // Color de Piel
    float rS = 0.82f, gS = 0.62f, bS = 0.5f;

    // --- CONSTRUCCIÓN POR POSTURA ---
    if (pose == 0) {
        // === SENTADO ===
        glTranslatef(0.0f, 0.11f, 0.0f); // Elevación sobre la silla

        // Torso
        glColor3f(rT, gT, bT);
        box(-0.14f, 0.0f, -0.1f, 0.14f, 0.35f, 0.1f);
        if (role == 0) { // Camisa blanca bajo el saco del DT
            c3i(240, 240, 245); box(-0.05f, 0.15f, 0.1f, 0.05f, 0.35f, 0.11f);
        }

        // Piernas dobladas
        glColor3f(rP, gP, bP);
        box(-0.13f, 0.0f, 0.0f, -0.02f, 0.1f, 0.22f); box(0.02f, 0.0f, 0.0f, 0.13f, 0.1f, 0.22f);
        box(-0.13f, -0.11f, 0.12f, -0.02f, 0.1f, 0.22f); box(0.02f, -0.11f, 0.12f, 0.13f, 0.1f, 0.22f);

        // Brazos (Mangas largas)
        glColor3f(rT, gT, bT);
        box(-0.21f, 0.05f, -0.06f, -0.15f, 0.3f, 0.06f); box(0.15f, 0.05f, -0.06f, 0.21f, 0.3f, 0.06f);

        // Cabeza y Pelo
        glColor3f(rS, gS, bS); box(-0.09f, 0.35f, -0.09f, 0.09f, 0.53f, 0.09f);
        c3i(40, 40, 40); box(-0.1f, 0.5f, -0.1f, 0.1f, 0.57f, 0.1f);

    } else {
        // === PARADO (Dando indicaciones) ===
        // Piernas rectas
        glColor3f(rP, gP, bP);
        box(-0.13f, 0.0f, -0.08f, -0.02f, 0.45f, 0.08f); box(0.02f, 0.0f, -0.08f, 0.13f, 0.45f, 0.08f);

        // Torso
        glColor3f(rT, gT, bT);
        box(-0.16f, 0.45f, -0.1f, 0.16f, 0.9f, 0.1f);
        if (role == 0) { // Camisa blanca y corbata
            c3i(240, 240, 245); box(-0.06f, 0.7f, 0.1f, 0.06f, 0.9f, 0.11f);
            if (team == 0) { c3i(200, 30, 30); box(-0.02f, 0.7f, 0.11f, 0.02f, 0.85f, 0.12f); } // Corbata roja
        }

        // Brazos cruzados o en la cintura
        glColor3f(rT, gT, bT);
        box(-0.23f, 0.45f, -0.06f, -0.16f, 0.85f, 0.06f); box(0.16f, 0.45f, -0.06f, 0.23f, 0.85f, 0.06f);

        // Cabeza
        glColor3f(rS, gS, bS); box(-0.1f, 0.9f, -0.1f, 0.1f, 1.15f, 0.1f);

        // Pelo del DT (Si es Gareca en Perú, pelo más rubio/claro)
        if (role == 0 && team == 0) c3i(180, 160, 100); else c3i(40, 40, 40);
        box(-0.11f, 1.1f, -0.11f, 0.11f, 1.2f, 0.11f);
    }
    glPopMatrix();
}

// ==========================================================
//FOTÓGRAFOS, SEGURIDAD Y RECOGEBOLAS
// ==========================================================
static void drawPitchsidePerson(float x, float z, float rot, int role, int id) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotated(rot, 0.0, 1.0, 0.0);

    float rT, gT, bT; // Torso base
    float rV = -1, gV = -1, bV = -1; // Chaleco (Si es -1, no tiene chaleco)
    float rP = 0.12f, gP = 0.12f, bP = 0.15f; // Pantalón largo oscuro

    if (role == 0) {
        // Fotógrafo (Ropa negra oscura)
        rT=0.1f; gT=0.1f; bT=0.1f;
    } else if (role == 1) {
        // Seguridad/Policía (Chaleco Verde Neón)
        rT=0.1f; gT=0.1f; bT=0.1f;
        rV=0.6f; gV=0.9f; bV=0.1f;
    } else {
        // Recogebolas / Logística (Chaleco Naranja)
        rT=0.15f; gT=0.15f; bT=0.2f;
        rV=0.9f; gV=0.4f; bV=0.0f;
    }

    // Color de Piel dinámico
    int skinType = (id * 17) % 3;
    float rS, gS, bS;
    if (skinType == 0) { rS = 0.85f; gS = 0.70f; bS = 0.55f; } // Claro
    else if (skinType == 1) { rS = 0.65f; gS = 0.45f; bS = 0.30f; } // Mestizo
    else { rS = 0.40f; gS = 0.25f; bS = 0.15f; } // Oscuro

    // Zapatos
    c3i(30, 30, 35);
    box(-0.15f, 0.0f, -0.15f, -0.01f, 0.06f, 0.1f);
    box(0.01f, 0.0f, -0.15f, 0.15f, 0.06f, 0.1f);

    // Pantalón y Cadera
    glColor3f(rP, gP, bP);
    box(-0.13f, 0.06f, -0.08f, -0.02f, 0.45f, 0.08f);
    box(0.02f, 0.06f, -0.08f, 0.13f, 0.45f, 0.08f);
    box(-0.16f, 0.45f, -0.11f, 0.16f, 0.9f, 0.11f);

    // Torso Base
    glColor3f(rT, gT, bT);
    box(-0.2f, 0.9f, -0.12f, 0.2f, 1.5f, 0.12f);
    box(-0.35f, 1.3f, -0.08f, -0.2f, 1.5f, 0.08f); // Manga Izq
    box(0.2f, 1.3f, -0.08f, 0.35f, 1.5f, 0.08f);   // Manga Der

    // Chaleco de Trabajo (si aplica)
    if (rV >= 0) {
        glColor3f(rV, gV, bV);
        box(-0.21f, 0.95f, -0.13f, 0.21f, 1.48f, 0.13f);
    }

    // Brazos (Piel) y Equipo
    glColor3f(rS, gS, bS);
    if (role == 0) {
        // Postura fotógrafo: Brazos doblados sosteniendo la cámara
        box(-0.2f, 1.0f, 0.0f, -0.1f, 1.3f, 0.1f);
        box(0.1f, 1.0f, 0.0f, 0.2f, 1.3f, 0.1f);
        // Cámara con Teleobjetivo
        c3i(30, 30, 30);
        box(-0.1f, 1.2f, 0.15f, 0.1f, 1.4f, 0.35f); // Cuerpo cámara
        c3i(15, 15, 15);
        box(-0.06f, 1.23f, 0.35f, 0.06f, 1.37f, 0.55f); // Gran Lente Frontal
    } else {
        // Brazos normales a los lados
        box(-0.33f, 0.8f, -0.06f, -0.22f, 1.3f, 0.06f);
        box(0.22f, 0.8f, -0.06f, 0.33f, 1.3f, 0.06f);
    }

    // CABEZA Y ROSTRO
    glColor3f(rS, gS, bS);
    box(-0.1f, 1.5f, -0.1f, 0.1f, 1.75f, 0.1f); // Cabeza base

    float fZ = 0.101f;
    c3i(20, 20, 20); box(-0.05f, 1.65f, fZ, -0.02f, 1.68f, fZ + 0.01f); box(0.02f, 1.65f, fZ, 0.05f, 1.68f, fZ + 0.01f); // Ojos
    glColor3f(rS * 0.8f, gS * 0.8f, bS * 0.8f); box(-0.015f, 1.59f, fZ, 0.015f, 1.63f, fZ + 0.02f); // Nariz
    c3i(50, 20, 20); box(-0.04f, 1.55f, fZ, 0.04f, 1.565f, fZ + 0.01f); // Boca

    // Cabello o Gorra
    if (role == 0 || role == 2) {
        // Fotógrafos y recogebolas usan gorra negra o gris
        c3i(30, 30, 35);
        box(-0.11f, 1.75f, -0.11f, 0.11f, 1.85f, 0.11f); // Casco gorra
        box(-0.11f, 1.75f, 0.11f, 0.11f, 1.8f, 0.25f); // Visera
    } else {
        // Seguridad usa pelo normal (corte militar)
        c3i(20, 20, 20);
        box(-0.11f, 1.7f, -0.11f, 0.11f, 1.8f, 0.11f);
    }

    glPopMatrix();
}

static void drawPitchsideCrowd() {
    int id = 0;
    // 1. FOTÓGRAFOS (Batallones detrás de los arcos)
    for (float z = -12.0f; z <= 12.0f; z += 2.5f) {
        // Arco Occidente/Sur (Miran hacia +X)
        drawPitchsidePerson(-39.0f, z, 90.0f, 0, id++);
        // Arco Oriente/Norte (Miran hacia -X)
        drawPitchsidePerson(39.0f, z, -90.0f, 0, id++);
    }

    // 2. SEGURIDAD Y RECOGEBOLAS (Distribuidos a los lados largos de la cancha)
    for (float x = -30.0f; x <= 30.0f; x += 6.0f) {
        // Lado Norte de la pista (Miran hacia la cancha 180.0f)
        int roleN = (id % 3 == 0) ? 2 : 1; // Alternar 1 recogebolas cada 3 de seguridad
        drawPitchsidePerson(x, -25.0f, 180.0f, roleN, id++);

        // Lado Sur de la pista (Miran hacia la cancha 0.0f)
        int roleS = (id % 4 == 0) ? 2 : 1;
        drawPitchsidePerson(x, 25.0f, 0.0f, roleS, id++);
    }
}

static void drawMatch() {
    float ballX = 18.0f, ballZ = 6.0f;

    glPushMatrix();
    // La elevamos en Y (0.12f) para que el centro de la esfera no se hunda en el césped
    glTranslatef(ballX, 0.12f, ballZ);

    // 1. Base sólida blanca
    c3i(245, 245, 250);
    glutSolidSphere(0.12, 20, 20); // (radio, cortes paralelos, cortes meridianos)

    // 2. Líneas negras simulando las costuras de los hexágonos/pentágonos
    c3i(20, 20, 25);
    glLineWidth(2.0f);
    glutWireSphere(0.122, 10, 10); // Ligeramente más grande (0.122) para envolver la blanca
    glLineWidth(1.0f);
    glPopMatrix();

    /* ================= EQUIPO 0: PERÚ (Ataca hacia la DERECHA +X) ================= */
    drawPlayer(-32.0f, 0.0f, 90.0f, 0, 0); // GK (Pedro Gallese)

    // Defensas (Advincula, Ramos, Rodríguez, Trauco)
    drawPlayer(-15.0f, -12.0f, 85.0f, 0, 1);
    drawPlayer(-18.0f, -4.0f, 90.0f, 0, 1);
    drawPlayer(-18.0f, 6.0f, 95.0f, 0, 1);
    drawPlayer(-12.0f, 14.0f, 100.0f, 0, 1);

    // Volantes (Tapia, Yotún, Polo, Flores, Cueva)
    drawPlayer(2.0f, -8.0f, 80.0f, 0, 1);
    drawPlayer(-2.0f, 2.0f, 90.0f, 0, 1);
    drawPlayer(10.0f, -14.0f, 70.0f, 0, 1);
    drawPlayer(14.0f, 12.0f, 110.0f, 0, 1);
    drawPlayer(15.0f, 4.0f, 100.0f, 0, 1); // Cueva metiendo el pase

    // Delantero (Farfán a punto de rematar)
    drawPlayer(16.0f, 7.0f, 130.0f, 0, 1);

    /* ================= EQUIPO 1: NUEVA ZELANDA (Defiende hacia la IZQUIERDA -X) ================= */
    drawPlayer(33.0f, 0.0f, -90.0f, 1, 0); // GK
    // Defensas NZ (Línea de 5 muy tirada atrás)
    drawPlayer(28.0f, -12.0f, -85.0f, 1, 1);
    drawPlayer(25.0f, -6.0f, -90.0f, 1, 1);
    drawPlayer(24.0f, 0.0f, -95.0f, 1, 1);
    drawPlayer(22.0f, 6.0f, -110.0f, 1, 1); // Defensa intentando cerrar a Farfán
    drawPlayer(27.0f, 12.0f, -100.0f, 1, 1);

    // Volantes NZ (Conteniendo el ataque)
    drawPlayer(18.0f, -8.0f, -70.0f, 1, 1);
    drawPlayer(16.0f, 0.0f, -80.0f, 1, 1);
    drawPlayer(15.0f, 10.0f, -120.0f, 1, 1); // Marcando a Cueva
    drawPlayer(8.0f, 2.0f, -90.0f, 1, 1);

    // Delantero NZ
    drawPlayer(0.0f, -2.0f, -80.0f, 1, 1);
}

// ==========================================================
//BANCA DE SUPLENTES
// ==========================================================
static void drawTechnicalAreaAndBenches() {
    // Coordenadas X: Local (-14.0f) y Visitante (14.0f)
    float bX[2] = { -14.0f, 14.0f };

    // Coordenada Z: Posicionadas en la pista, frente a Occidente (-29.0f)
    float bZ = -29.0f;

    for(int b = 0; b < 2; b++) {
        glPushMatrix();
        glTranslatef(bX[b], 0.0f, bZ);

        /* 1. ZONA TÉCNICA (Líneas blancas en la pista) */
        c3i(255, 255, 255);
        float lw = 0.08f;  // Grosor de línea
        float ly = 0.005f; // A ras de piso, apenas sobre la pista

        // Marco de la zona técnica (Avanza 6.5 metros hacia el césped)
        floor2d(-7.0f, 1.0f, 7.0f, 1.0f + lw, ly); // Trasera (cerca a la banca)
        floor2d(-7.0f, 6.8f, 7.0f, 6.8f + lw, ly); // Frontal (borde del campo)
        floor2d(-7.0f, 1.0f, -7.0f + lw, 6.8f, ly); // Izquierda
        floor2d(7.0f - lw, 1.0f, 7.0f, 6.8f, ly); // Derecha

/* 2. ESTRUCTURA DE LA BANCA Y CUERPO TÉCNICO */
        // Plataforma base
        c3i(60, 60, 65);
        box(-6.0f, 0.0f, -1.0f, 6.0f, 0.2f, 1.0f);

        // Asientos (14 asientos por banca) y Suplentes
        for(int s = 0; s < 14; s++) {
            float sX = -5.4f + s * (10.8f / 13.0f);

            // Local: Asientos Rojos. Visitante: Asientos Blancos.
            float r  = (b == 0) ? 0.88f : 0.95f;
            float g  = (b == 0) ? 0.04f : 0.95f;
            float bl = (b == 0) ? 0.04f : 0.95f;

            // Dibuja la silla vacía
            drawRealSeat(sX, 0.2f, 0.0f, 0.0f, r, g, bl);

            // Sentamos a un asistente/suplente en (casi) todos los asientos
            if (s != 7) { // Dejamos un asiento vacío por realismo
                drawStaff(sX, 0.2f, 0.0f, 0.0f, b, 1, 0);
            }
        }

        // ===============================================
        // EL DIRECTOR TÉCNICO PARADO EN LA ZONA TÉCNICA
        // ===============================================
        // b=0 es Perú (Gareca parado a la derecha), b=1 es NZ (Hudson)
        float dtX = (b == 0) ? 3.0f : -3.0f;
        float dtZ = 4.5f; // Metido en la zona técnica blanca, mirando la cancha

        // Lo dibujamos parado (pose 1) con traje (role 0)
        drawStaff(dtX, 0.0f, dtZ, 0.0f, b, 0, 1);

        /* 3. TECHO DE ACRÍLICO TRANSLÚCIDO */
        glDepthMask(GL_FALSE); // Apagamos la profundidad para el vidrio
        glColor4f(0.85f, 0.90f, 0.95f, 0.35f);

        // Panel Trasero
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(-6.0f, 0.2f, -1.0f);
        glVertex3f(6.0f, 0.2f, -1.0f);
        glVertex3f(6.0f, 2.2f, -1.0f);
        glVertex3f(-6.0f, 2.2f, -1.0f);
        glEnd();

        // Techo Inclinado
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(-6.0f, 2.2f, -1.0f);
        glVertex3f(6.0f, 2.2f, -1.0f);
        glVertex3f(6.0f, 1.9f, 1.0f);
        glVertex3f(-6.0f, 1.9f, 1.0f);
        glEnd();

        // Laterales
        glBegin(GL_QUADS);
        glNormal3f(-1.0f, 0.0f, 0.0f); // Izquierdo
        glVertex3f(-6.0f, 0.2f, -1.0f); glVertex3f(-6.0f, 0.2f, 1.0f);
        glVertex3f(-6.0f, 1.9f, 1.0f);  glVertex3f(-6.0f, 2.2f, -1.0f);
        glNormal3f(1.0f, 0.0f, 0.0f);  // Derecho
        glVertex3f(6.0f, 0.2f, -1.0f);  glVertex3f(6.0f, 0.2f, 1.0f);
        glVertex3f(6.0f, 1.9f, 1.0f);   glVertex3f(6.0f, 2.2f, -1.0f);
        glEnd();
        glDepthMask(GL_TRUE); // Restauramos la profundidad

        /* 4. MARCO METÁLICO (Soporte del techo) */
        c3i(50, 50, 55);
        // Postes
        box(-6.1f, 0.0f, -1.1f, -5.9f, 2.2f, -0.9f); // Trasero Izq
        box(5.9f, 0.0f, -1.1f, 6.1f, 2.2f, -0.9f);   // Trasero Der
        box(-6.1f, 0.0f, 0.9f, -5.9f, 1.9f, 1.1f);   // Frontal Izq
        box(5.9f, 0.0f, 0.9f, 6.1f, 1.9f, 1.1f);     // Frontal Der
        // Vigas
        box(-6.1f, 2.1f, -1.1f, -5.9f, 2.3f, 1.1f); // Viga Izq
        box(5.9f, 2.1f, -1.1f, 6.1f, 2.3f, 1.1f);   // Viga Der
        box(-6.1f, 2.1f, -1.1f, 6.1f, 2.3f, -0.9f); // Viga Trasera
        box(-6.1f, 1.8f, 0.9f, 6.1f, 2.0f, 1.1f);   // Viga Frontal

        glPopMatrix();
    }

    /* 5. MESA DEL CUARTO ÁRBITRO (En el centro) */
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, bZ + 0.5f); // Un poco adelantada

    // Mesa
    c3i(40, 40, 45); // Patas oscuras
    box(-0.8f, 0.0f, -0.4f, -0.7f, 0.8f, 0.4f);
    box(0.7f, 0.0f, -0.4f, 0.8f, 0.8f, 0.4f);
    c3i(200, 200, 205); // Tablero claro
    box(-0.9f, 0.8f, -0.5f, 0.9f, 0.85f, 0.5f);

    // Tablero electrónico (Letrero de cambios) apoyado
    c3i(20, 20, 25);
    box(-0.3f, 0.85f, -0.1f, 0.3f, 1.2f, 0.0f);
    c3i(255, 30, 30); // Números LED simulados
    box(-0.25f, 0.9f, 0.0f, 0.25f, 1.15f, 0.01f);

    // Silla negra para el árbitro
    drawRealSeat(0.0f, 0.0f, -0.6f, 0.0f, 0.12f, 0.12f, 0.12f);
    glPopMatrix();
}

// ==========================================================
// ASCENSORES VIP
// ==========================================================
static void dibujarTexto3D(const char* texto, float x, float y, float z) {
    glPushMatrix();
        glColor3f(0.1f, 0.1f, 0.1f);
        glTranslatef(x, y, z);
        glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
        glScalef(0.0006f, 0.0006f, 0.0006f);
        glLineWidth(2.0f);
        for (const char* c = texto; *c != '\0'; c++) {
            glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
        }
        glLineWidth(1.0f);
    glPopMatrix();
}

static void dibujarAscensorCompleto() {
    float alturaPozo = 28.5f;
    float mitadPozo = alturaPozo / 2.0f;

    glPushMatrix();
        // Pozo
        glColor3f(0.1f, 0.1f, 0.1f);
        glPushMatrix(); glTranslatef(0.0f, mitadPozo, -1.6f); glScalef(3.2f, alturaPozo, 0.2f); glutSolidCube(1.0); glPopMatrix();
        glPushMatrix(); glTranslatef(-1.6f, mitadPozo, 0.0f); glScalef(0.2f, alturaPozo, 3.4f); glutSolidCube(1.0); glPopMatrix();
        glPushMatrix(); glTranslatef(1.6f, mitadPozo, 0.0f); glScalef(0.2f, alturaPozo, 3.4f); glutSolidCube(1.0); glPopMatrix();

        // Cabina
        glColor3f(0.6f, 0.6f, 0.6f);
        glPushMatrix(); glTranslatef(0.0f, 0.0f, 0.0f); glScalef(3.0f, 0.1f, 3.0f); glutSolidCube(1.0); glPopMatrix(); // Suelo
        glColor3f(0.8f, 0.85f, 0.9f);
        glPushMatrix(); glTranslatef(0.0f, 3.0f, 0.0f); glScalef(3.0f, 0.1f, 3.0f); glutSolidCube(1.0); glPopMatrix(); // Techo

        glColor3f(0.7f, 0.72f, 0.75f);
        glPushMatrix(); glTranslatef(0.0f, 1.5f, -1.45f); glScalef(3.0f, 3.0f, 0.1f); glutSolidCube(1.0); glPopMatrix();
        glPushMatrix(); glTranslatef(-1.45f, 1.5f, 0.0f); glScalef(0.1f, 3.0f, 3.0f); glutSolidCube(1.0); glPopMatrix();
        glPushMatrix(); glTranslatef(1.45f, 1.5f, 0.0f); glScalef(0.1f, 3.0f, 3.0f); glutSolidCube(1.0); glPopMatrix();

        // Panel
        glColor3f(0.85f, 0.85f, 0.85f);
        glPushMatrix(); glTranslatef(1.38f, 1.5f, 0.8f); glScalef(0.05f, 1.2f, 0.4f); glutSolidCube(1.0); glPopMatrix();

        float alturaBoton = 1.6f;
        for(int i = 0; i < 4; i++) {
            glColor3f(0.5f, 0.5f, 0.5f);
            glPushMatrix(); glTranslatef(1.35f, alturaBoton, 0.8f); glScalef(0.02f, 0.1f, 0.1f); glutSolidCube(1.0); glPopMatrix();
            glColor3f(0.9f, 0.8f, 0.5f);
            glPushMatrix(); glTranslatef(1.34f, alturaBoton, 0.8f); glScalef(0.01f, 0.06f, 0.06f); glutSolidCube(1.0); glPopMatrix();
            char numStr[2]; sprintf(numStr, "%d", 4 - i);
            dibujarTexto3D(numStr, 1.33f, alturaBoton - 0.03f, 0.77f);
            alturaBoton -= 0.18f;
        }
    glPopMatrix();
}

// LOBBY BASE DEL ASCENSOR
static void dibujarLobbyAscensor() {
    // 1. PAREDES MASIVAS DEL TÚNEL (Mismo plomo del zócalo exterior)
    // Estas cajas penetran 12 metros hacia adentro (Z = -12.0f) para comerse todo el hueco visual
    c3i(100, 100, 105);

    // Pared Izquierda (Desde la cabina hasta el fondo de la grada)
    box(-5.0f, 0.0f, -12.0f, -1.5f, 4.0f, 1.6f);
    // Pared Derecha (Desde la cabina hasta el fondo de la grada)
    box(1.5f, 0.0f, -12.0f, 5.0f, 4.0f, 1.6f);

    // Techo del túnel (Sella la vista hacia el cielo y las gradas superiores)
    box(-5.0f, 3.2f, -12.0f, 5.0f, 4.0f, 1.6f);

    // Muro trasero (Para que no se vean las gradas por el vidrio trasero del ascensor)
    box(-5.0f, 0.0f, -12.0f, 5.0f, 4.0f, -1.5f);

    // 2. MARCO DE ACERO DE LA ENTRADA (Pasillo libre)
    c3i(160, 160, 165);
    box(-1.7f, 0.0f, 1.5f, -1.5f, 3.2f, 1.7f); // Columna Izq
    box(1.5f, 0.0f, 1.5f, 1.7f, 3.2f, 1.7f);   // Columna Der
    box(-1.7f, 3.0f, 1.5f, 1.7f, 3.2f, 1.7f);  // Dintel superior

    // 3. LETRERO LED DE PISO ENCENDIDO
    c3i(20, 20, 20);
    box(-0.4f, 3.4f, 1.6f, 0.4f, 3.8f, 1.65f);
    c3i(255, 50, 50); // Rojo LED
    box(-0.05f, 3.45f, 1.65f, 0.05f, 3.75f, 1.66f); // Línea vertical simulando un "1"
}

// SISTEMA PRINCIPAL DE ASCENSORES
static void drawElevatorSystem() {
    glEnable(GL_NORMALIZE);

    // ASCENSOR ORIENTE
    glPushMatrix();
    glTranslatef(12.0f, 0.0f, 89.0f);
    c3i(130, 130, 130);
    box(-1.5f, 18.4f, -4.0f, 1.5f, 18.5f, -1.6f);
    box(-1.5f, 21.4f, -4.0f, 1.5f, 21.5f, -1.6f);
    box(-1.5f, 24.4f, -4.0f, 1.5f, 24.5f, -1.6f);
    dibujarAscensorCompleto();
    dibujarLobbyAscensor();
    glPopMatrix();

    // ASCENSOR OCCIDENTE
    glPushMatrix();
    glTranslatef(12.0f, 0.0f, -89.0f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    c3i(130, 130, 130);
    box(-1.5f, 18.4f, -4.0f, 1.5f, 18.5f, -1.6f);
    box(-1.5f, 21.4f, -4.0f, 1.5f, 21.5f, -1.6f);
    box(-1.5f, 24.4f, -4.0f, 1.5f, 24.5f, -1.6f);
    dibujarAscensorCompleto();
    dibujarLobbyAscensor();
    glPopMatrix();

    glDisable(GL_NORMALIZE);
}

void mostrarMenu() {
    printf("\n");
    printf("===================================================\n");
    printf("      SIMULADOR 3D: ESTADIO NACIONAL DEL PERU      \n");
    printf("===================================================\n");
    printf(" MOVIMIENTO:\n");
    printf("  [W] [S] : Moverse hacia adelante / atras\n");
    printf("  [A] [D] : Moverse hacia la izquierda / derecha\n");
    printf("  [Q] [E] : Subir / Bajar altura (Elevarse o descender)\n");
    printf("\n SISTEMA DE CAMARAS Y ASCENSORES:\n");
    printf("  [1] [2] [3] [4] : Vistas de camaras rapidas\n");
    printf("    * Si entras a un ascensor (Oriente/Occidente), estas\n");
    printf("      teclas sirven para ir a los palcos:\n");
    printf("      1: Calle | 2: Nivel 1 | 3: Nivel 2 | 4: Nivel 3\n");
    printf("\n CONTROL DE VISTA:\n");
    printf("  [Flechas]    : Mirar arriba/abajo/izq/der\n");
    printf("  [Click Izq.] : Capturar cursor del mouse (Vista libre)\n");
    printf("\n OPCIONES DEL SISTEMA:\n");
    printf("  [F]          : Alternar Pantalla Completa\n");
    printf("  [P]          : Activar / Desactivar Espectadores\n"); // Nueva opción añadida
    printf("  [ESC]        : Liberar cursor del mouse / Salir del programa\n");
    printf("===================================================\n\n");
}

static void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glLoadIdentity();

    float yr = D2R(camYaw), pr = D2R(camPitch);
    float dx = cosf(pr) * sinf(yr); float dy = sinf(pr); float dz = cosf(pr) * (-cosf(yr));
    gluLookAt(camX, camY, camZ, camX + dx, camY + dy, camZ + dz, 0.0f, 1.0f, 0.0f);

    float lp[] = {0.0f, 85.0f, 0.0f, 1.0f}; glLightfv(GL_LIGHT0, GL_POSITION, lp);

    /* Asfalto base del mundo */
    c3i(50, 50, 52); floor2d(-500.0f, -500.0f, 500.0f, 500.0f, -0.01f);

    // 1. Terreno de juego y atletismo
    drawField();
    drawTrack();
    drawMatch();
    drawTechnicalAreaAndBenches();
    drawPitchsideCrowd();

    // 2. Tribunas de cemento, vomitorios y butacas
    drawGrandstandsAndExits();
    drawGrandstandsAndBoxes();

    drawElevatorSystem();

    // BARANDA SEPARADORA
    drawInnerBarrier();


    drawInternalConcourseFloor();

    // 3. Fachada Exterior y Techo
    drawFacadeAndRoof();

    // 5. Detalles de iluminación y entorno urbano
    drawNorthTower();
    drawSouthTower();
    drawScreen();
    drawInteriorReflectorRing();
    drawExteriorLightTowers();
    drawPlazaExterior();
    drawPerimeterFence();
    drawSignageTotems();

    // Bicicleteros
    drawBikeRacks(15.0f, 105.0f, 90.0f);
    drawBikeRacks(-25.0f, 105.0f, 90.0f);
    drawBikeRacks(15.0f, -105.0f, 90.0f);
    drawBikeRacks(-25.0f, -105.0f, 90.0f);

    drawRoofStructures();

    glutSwapBuffers();
}

int main(int argc, char** argv) {
    mostrarMenu();
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(winW, winH); glutInitWindowPosition(50, 40);
    glutCreateWindow("Estadio Nacional del Peru");

    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE); glShadeModel(GL_SMOOTH);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float amb[]  = {0.70f, 0.70f, 0.70f, 1.0f}; float diff[] = {0.92f, 0.92f, 0.92f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diff);

    glClearColor(0.45f, 0.68f, 0.92f, 1.0f); /* Azul Cielo Claro */

    glutDisplayFunc(display); glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard); glutSpecialFunc(specialKey);
    glutPassiveMotionFunc(passiveMotion); glutMotionFunc(passiveMotion); glutMouseFunc(mouseClick);

    glutMainLoop();
    return 0;
}
