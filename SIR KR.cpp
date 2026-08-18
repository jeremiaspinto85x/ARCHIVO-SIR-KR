#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <time.h>
#include <windows.h>

#define FILAS 12
#define COLS 20

#define LIBRE ' '
#define PISO '.'
#define MURO '#'
#define SIR_KR 'P'
#define ROCA 'M'
#define MONSTRUO 'E'
#define BALA 'o'
#define CEREZA 'C'
#define POSTRE 'X'
#define DIAMANTE 'D'

#define LIM_ROCAS 10
#define LIM_RIVALES 3

typedef struct {
    int x;
    int y;
} Coordenada;

typedef struct {
    Coordenada pos;
    int enCaida;
    int delay;
} Roca;

typedef struct {
    Coordenada pos;
    Coordenada dir;
    int activo;
    int dist;
} Proyectil;

typedef struct {
    Coordenada pos;
    Coordenada u_dir;
    int vidas;
    int puntos;
    int t_super;
    int cd_disparo;
    Proyectil disparo;
} Personaje;

typedef struct {
    Coordenada pos;
    int vivo;
} Rival;

typedef struct {
    char **mapa;
    Personaje sirKR;
    Roca *rocas;
    int n_rocas;
    Rival *rivales;
    int n_rivales;
    int n_cerezas;
    int en_curso;
    int nivel;
    int ticks;
    int turno_inicial;
} Partida;

void ajustarTamanoFuente(int alturaPx);
void inicializarMemoria(Partida *p);
void destruirPartida(Partida *p);
void generarNivelAleatorio(Partida *p, int nivel);
void manejarMuerte(Partida *p);
void mostrarPantallaCargaMuerte(void);
void esperarTeclaInicio(const Partida *p);
void imprimirTablero(const Partida *p);
void moverSirKR(Partida *p, int dx, int dy);
void actualizarRocas(Partida *p);
void lanzarProyectil(Partida *p, int dx, int dy);
void moverProyectil(Partida *p);
void moverMonstruos(Partida *p);
void reiniciarCursor(void);
void ocultarCursor(void);
void mostrarPantallaInicio(void);

int main(void) {
    SetConsoleOutputCP(65001);
    ajustarTamanoFuente(32);
    ocultarCursor();
    srand((unsigned int)time(NULL));

    mostrarPantallaInicio();

    Partida p;
    char in;

    inicializarMemoria(&p);

    p.sirKR.vidas = 3;
    p.sirKR.puntos = 0;
    p.sirKR.t_super = 0;
    p.sirKR.cd_disparo = 0;
    p.sirKR.u_dir.x = 1;
    p.sirKR.u_dir.y = 0;
    p.nivel = 1;

    generarNivelAleatorio(&p, p.nivel);
    p.en_curso = 1;

    esperarTeclaInicio(&p);

    while (p.en_curso == 1 && p.sirKR.vidas > 0) {
        p.ticks++;

        if (p.sirKR.cd_disparo > 0) {
            p.sirKR.cd_disparo--;
        }

        imprimirTablero(&p);

        printf("\nMundo: %d | Vidas: %d | Puntos: %d | Cerezas: %d            \n", 
               p.nivel, p.sirKR.vidas, p.sirKR.puntos, p.n_cerezas);

        if (p.sirKR.t_super > 0) {
            printf("¡MODO SUPER ACTIVO! Enemigos bloqueados (%d turnos)     \n", p.sirKR.t_super);
        } else if (p.sirKR.cd_disparo > 0) {
            printf("Estado: Recargando pelota...                            \n");
        } else {
            printf("Estado: ¡PERSECUCIÓN ACTIVA!                             \n");
        }

        printf("Controles: [W/A/S/D] Mover | [F] Disparar | [Q] Salir\n");

        if (kbhit()) {
            in = getch();

            if (in == 'w' || in == 'W') moverSirKR(&p, 0, -1);
            else if (in == 's' || in == 'S') moverSirKR(&p, 0, 1);
            else if (in == 'a' || in == 'A') moverSirKR(&p, -1, 0);
            else if (in == 'd' || in == 'D') moverSirKR(&p, 1, 0);
            else if (in == 'f' || in == 'F') {
                lanzarProyectil(&p, p.sirKR.u_dir.x, p.sirKR.u_dir.y);
            } 
            else if (in == 'q' || in == 'Q') {
                printf("\nHas salido del juego.\n");
                destruirPartida(&p);
                return 0;
            }
        }

        moverProyectil(&p);
        actualizarRocas(&p);

        if (p.ticks % 2 == 0) {
            if (p.turno_inicial == 1) {
                p.turno_inicial = 0;
            } else {
                moverMonstruos(&p);
            }
        }

        if (p.sirKR.t_super > 0) {
            p.sirKR.t_super--;
        }

        int vivos = 0;
        for (int k = 0; k < p.n_rivales; k++) {
            if (p.rivales[k].vivo == 1) {
                vivos++;
            }
        }

        if (vivos == 0 || p.n_cerezas == 0) {
            Beep(523, 100); Beep(659, 100); Beep(784, 100); Beep(1046, 200);

            if (p.nivel < 3) {
                p.nivel++;
                generarNivelAleatorio(&p, p.nivel);
                esperarTeclaInicio(&p);
            } else {
                imprimirTablero(&p);
                printf("\n==================================================\n");
                printf("            ¡FELICIDADES! HAS GANADO!\n");
                printf("==================================================\n");
                printf("Presiona cualquier tecla para salir...");
                getch(); 
                break;
            }
        }

        Sleep(140);
    }

    if (p.sirKR.vidas <= 0) {
        imprimirTablero(&p);
        printf("\n¡GAME OVER! Se le acabaron las vidas a Sir KR.\n");
    }

    destruirPartida(&p);
    return 0;
}

void ajustarTamanoFuente(int alturaPx) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_FONT_INFOEX cfi;
    cfi.cbSize = sizeof(CONSOLE_FONT_INFOEX);

    if (GetCurrentConsoleFontEx(hOut, FALSE, &cfi)) {
        cfi.dwFontSize.Y = alturaPx;
        cfi.dwFontSize.X = 0;
        SetCurrentConsoleFontEx(hOut, FALSE, &cfi);
    }
}

void mostrarPantallaCargaMuerte(void) {
    system("cls");
    printf("\n\n");
    printf("  ==========================================\n");
    printf("         ¡SIR KR HA SIDO DERROTADO!         \n");
    printf("            Reiniciando nivel...          \n");
    printf("  ==========================================\n");
    Sleep(500);
    system("cls");
}

void manejarMuerte(Partida *p) {
    if (p->sirKR.t_super > 0) {
        return;
    }

    Beep(350, 150); Beep(250, 250);

    p->sirKR.vidas--;

    mostrarPantallaCargaMuerte();

    if (p->sirKR.vidas > 0) {
        int v = p->sirKR.vidas;
        int pts = p->sirKR.puntos;

        generarNivelAleatorio(p, p->nivel);

        p->sirKR.vidas = v;
        p->sirKR.puntos = pts;
        p->sirKR.t_super = 0;
        p->sirKR.cd_disparo = 0;
        p->sirKR.u_dir.x = 1;
        p->sirKR.u_dir.y = 0;

        esperarTeclaInicio(p);
    }
}

void mostrarPantallaInicio(void) {
    system("cls");
    printf("\n\n");
    printf("  ╔══════════════════════════════════════════╗\n");
    printf("  ║                  ★ SIR KR ★              ║\n");
    printf("  ║                ARCADE EDITION            ║\n");
    printf("  ╚══════════════════════════════════════════╝\n");
    printf("\n");
    printf("               ☺    🍒    🍎    👾    💎            \n");
    printf("\n");
    printf("  ┌──────────────────────────────────────────┐\n");
    printf("  │         PRESS [ENTER] TO START GAME      │\n");
    printf("  └──────────────────────────────────────────┘\n");
    printf("\n");
    printf("      Controles:\n");
    printf("      • [W / A / S / D] : Mover a Sir KR\n");
    printf("      • [F]             : Disparar proyectil\n");
    printf("      • [Q]             : Salir\n\n");

    while (1) {
        if (kbhit()) {
            char t = getch();
            if (t == 13) {
                Beep(600, 80); Beep(800, 80); Beep(1200, 120);
                break;
            }
        }
        Sleep(50);
    }
    system("cls");
}

void reiniciarCursor(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD pos = {0, 0};
    SetConsoleCursorPosition(hOut, pos);
}

void ocultarCursor(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hOut, &cursorInfo);
    cursorInfo.bVisible = FALSE;
    SetConsoleCursorInfo(hOut, &cursorInfo);
}

void inicializarMemoria(Partida *p) {
    p->mapa = (char **)malloc(FILAS * sizeof(char *));
    for (int i = 0; i < FILAS; i++) {
        p->mapa[i] = (char *)malloc(COLS * sizeof(char));
    }
    p->rocas = (Roca *)malloc(LIM_ROCAS * sizeof(Roca));
    p->rivales = (Rival *)malloc(LIM_RIVALES * sizeof(Rival));
}

void destruirPartida(Partida *p) {
    if (p->mapa != NULL) {
        for (int i = 0; i < FILAS; i++) {
            free(p->mapa[i]);
        }
        free(p->mapa);
    }
    if (p->rocas != NULL) free(p->rocas);
    if (p->rivales != NULL) free(p->rivales);
}

void generarNivelAleatorio(Partida *p, int nivel) {
    p->n_rocas = 0;
    p->n_rivales = 0;
    p->n_cerezas = 0;
    p->sirKR.disparo.activo = 0;
    p->sirKR.disparo.dist = 0;
    p->sirKR.cd_disparo = 0;
    p->ticks = 0;
    p->turno_inicial = 1;

    for (int r = 0; r < FILAS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (r == 0 || r == FILAS - 1 || c == 0 || c == COLS - 1) {
                p->mapa[r][c] = MURO;
            } else {
                p->mapa[r][c] = PISO;
            }
        }
    }

    if (nivel == 2) {
        for (int r = 3; r < FILAS - 3; r += 3) {
            for (int c = 4; c < COLS - 4; c += 5) {
                p->mapa[r][c] = MURO;
                p->mapa[r][c + 1] = MURO;
            }
        }
    } else if (nivel == 3) {
        for (int r = 2; r < FILAS - 2; r += 2) {
            p->mapa[r][4] = MURO;
            p->mapa[r][COLS - 5] = MURO;
        }
        p->mapa[FILAS / 2][COLS / 2] = MURO;
    }

    int cx = COLS / 2;
    int cy = FILAS / 2;

    int num_tuneles = 4 + rand() % 3;
    for (int t = 0; t < num_tuneles; t++) {
        int tx = cx;
        int ty = cy;
        int largo = 8 + rand() % 10;
        int dir = rand() % 4;

        for (int paso = 0; paso < largo; paso++) {
            if (rand() % 100 < 30) {
                dir = rand() % 4;
            }

            if (dir == 0 && ty > 1) ty--;
            else if (dir == 1 && ty < FILAS - 2) ty++;
            else if (dir == 2 && tx > 1) tx--;
            else if (dir == 3 && tx < COLS - 2) tx++;

            if (p->mapa[ty][tx] != MURO) {
                p->mapa[ty][tx] = LIBRE;
            }
        }
    }

    p->sirKR.pos.x = 1;
    p->sirKR.pos.y = 1;
    p->mapa[1][1] = SIR_KR;
    p->mapa[1][2] = LIBRE;

    for (int i = 0; i < LIM_RIVALES; i++) {
        int mx = cx - 1 + i;
        p->mapa[cy][mx] = MONSTRUO;
        p->rivales[i].pos.x = mx;
        p->rivales[i].pos.y = cy;
        p->rivales[i].vivo = 1;
        p->n_rivales++;
    }

    int postreColocado = 0;
    while (!postreColocado) {
        int rx = 1 + rand() % (COLS - 2);
        int ry = 1 + rand() % (FILAS - 2);

        if (p->mapa[ry][rx] == PISO) {
            p->mapa[ry][rx] = POSTRE;
            postreColocado = 1;
        }
    }

    int cant_c = 10 + (nivel * 3);
    while (p->n_cerezas < cant_c) {
        int rx = 1 + rand() % (COLS - 2);
        int ry = 1 + rand() % (FILAS - 2);

        if (p->mapa[ry][rx] == PISO) {
            p->mapa[ry][rx] = CEREZA;
            p->n_cerezas++;
        }
    }

    int max_r = 3 + nivel;
    if (max_r > LIM_ROCAS) max_r = LIM_ROCAS;

    while (p->n_rocas < max_r) {
        int rx = 1 + rand() % (COLS - 2);
        int ry = 2 + rand() % (FILAS - 4);

        if (p->mapa[ry][rx] == PISO) {
            p->mapa[ry][rx] = ROCA;
            p->rocas[p->n_rocas].pos.x = rx;
            p->rocas[p->n_rocas].pos.y = ry;
            p->rocas[p->n_rocas].enCaida = 0;
            p->rocas[p->n_rocas].delay = 0;
            p->n_rocas++;
        }
    }
}

void esperarTeclaInicio(const Partida *p) {
    imprimirTablero(p);
    if (p->nivel == 1) printf("\n--- MUNDO 1: PRADERA ---\n");
    else if (p->nivel == 2) printf("\n--- MUNDO 2: DESIERTO ---\n");
    else printf("\n--- MUNDO 3: HIELO ---\n");

    printf("Vidas: %d | Puntos: %d | Cerezas restantes: %d\n", 
           p->sirKR.vidas, p->sirKR.puntos, p->n_cerezas);
    printf("==========================================\n");
    printf("   ¡PRESIONA CUALQUIER TECLA PARA EMPEZAR! \n");
    printf("==========================================\n");
    getch();
}

void imprimirTablero(const Partida *p) {
    reiniciarCursor();

    if (p->nivel == 1) {
        printf("╔══════════════════════════════════════════╗\n");
        printf("║        SIR KR - MUNDO 1: PRADERA         ║\n");
        printf("╚══════════════════════════════════════════╝\n\n");
    } else if (p->nivel == 2) {
        printf("╔══════════════════════════════════════════╗\n");
        printf("║        SIR KR - MUNDO 2: DESIERTO        ║\n");
        printf("╚══════════════════════════════════════════╝\n\n");
    } else {
        printf("╔══════════════════════════════════════════╗\n");
        printf("║         SIR KR - MUNDO 3: HIELO          ║\n");
        printf("╚══════════════════════════════════════════╝\n\n");
    }

    for (int i = 0; i < FILAS; i++) {
        for (int j = 0; j < COLS; j++) {
            char c = p->mapa[i][j];

            switch (c) {
                case MURO:
                    if (p->nivel == 1) printf("██");
                    else if (p->nivel == 2) printf("▓▓");
                    else printf("🧊");
                    break;
                case PISO:
                    if (p->nivel == 1) printf("░░");
                    else if (p->nivel == 2) printf("▒▒");
                    else printf("::");
                    break;
                case LIBRE:    printf("  "); break;
                case SIR_KR:   printf(p->sirKR.t_super > 0 ? "★K" : "☺ "); break;
                case ROCA:
                    if (p->nivel == 1) printf("🍎");
                    else if (p->nivel == 2) printf("🪨");
                    else printf("🏔️");
                    break;
                case MONSTRUO: printf("👾"); break;
                case CEREZA:   printf("🍒"); break;
                case POSTRE:   printf("🍰"); break;
                case BALA:     printf("⚽"); break;
                case DIAMANTE: printf("💎"); break;
                case '*':      printf("💥"); break;
                default:       printf("  "); break;
            }
        }
        printf("\n");
    }
}

void moverSirKR(Partida *p, int dx, int dy) {
    int nx = p->sirKR.pos.x + dx;
    int ny = p->sirKR.pos.y + dy;

    p->sirKR.u_dir.x = dx;
    p->sirKR.u_dir.y = dy;

    char c = p->mapa[ny][nx];

    if (c == ROCA) {
        int ex = nx + dx;
        int ey = ny + dy;

        if (p->mapa[ey][ex] == LIBRE) {
            for (int k = 0; k < p->n_rocas; k++) {
                if (p->rocas[k].pos.x == nx && p->rocas[k].pos.y == ny) {
                    p->rocas[k].pos.x = ex;
                    p->rocas[k].pos.y = ey;
                    p->mapa[ey][ex] = ROCA;
                    c = LIBRE;
                    Beep(200, 30);
                    break;
                }
            }
        }
    }

    if (c == MONSTRUO) {
        if (p->sirKR.t_super > 0) {
            return;
        } else {
            manejarMuerte(p);
            return;
        }
    }

    if (c != MURO && c != ROCA) {
        if (c == CEREZA) {
            p->sirKR.puntos += 100;
            p->n_cerezas--;
            Beep(1200, 25);
        } 
        else if (c == POSTRE) {
            p->sirKR.puntos += 300;
            p->sirKR.t_super = 40; 
            Beep(1600, 80);
        } 
        else if (c == BALA) {
            p->sirKR.disparo.activo = 0;
            p->sirKR.disparo.dist = 0;
            p->sirKR.cd_disparo = 0;
            Beep(900, 20);
        }
        else if (c == DIAMANTE) {
            p->sirKR.puntos += 5000;
            p->sirKR.vidas++; // Otorga 1 vida extra
            p->n_cerezas = 0;
            Beep(1500, 50); Beep(2000, 50); Beep(2500, 80);
        }

        p->mapa[p->sirKR.pos.y][p->sirKR.pos.x] = LIBRE;
        p->sirKR.pos.x = nx;
        p->sirKR.pos.y = ny;
        p->mapa[ny][nx] = SIR_KR;
    }
}

void actualizarRocas(Partida *p) {
    for (int k = 0; k < p->n_rocas; k++) {
        int x = p->rocas[k].pos.x;
        int y = p->rocas[k].pos.y;
        char ca = p->mapa[y + 1][x];

        if (ca == LIBRE || ca == SIR_KR || ca == MONSTRUO) {
            if (p->rocas[k].delay < 1) {
                p->rocas[k].delay++;
            } else {
                p->rocas[k].enCaida = 1;

                if (ca == SIR_KR) {
                    manejarMuerte(p);
                    return;
                }

                if (ca == MONSTRUO) {
                    for (int e = 0; e < p->n_rivales; e++) {
                        if (p->rivales[e].pos.x == x && p->rivales[e].pos.y == y + 1) {
                            p->rivales[e].vivo = 0;
                            p->sirKR.puntos += 1000;
                            Beep(500, 60);
                        }
                    }
                }

                p->mapa[y][x] = LIBRE;
                p->rocas[k].pos.y = y + 1;
                p->mapa[y + 1][x] = ROCA;
            }
        } else if (ca == MURO || ca == PISO || ca == ROCA) {
            if (p->rocas[k].enCaida == 1) {
                p->mapa[y][x] = '*';
                imprimirTablero(p);
                Beep(150, 60);
                Sleep(120);

                if ((rand() % 100) < 7) {
                    p->mapa[y][x] = DIAMANTE;
                } else {
                    p->mapa[y][x] = LIBRE;
                }

                for (int r = k; r < p->n_rocas - 1; r++) {
                    p->rocas[r] = p->rocas[r + 1];
                }
                p->n_rocas--;
                k--;
                continue;
            }

            p->rocas[k].enCaida = 0;
            p->rocas[k].delay = 0;
        }
    }
}

void lanzarProyectil(Partida *p, int dx, int dy) {
    if (p->sirKR.disparo.activo == 0 && p->sirKR.cd_disparo == 0) {
        int bx = p->sirKR.pos.x + dx;
        int by = p->sirKR.pos.y + dy;

        char c = p->mapa[by][bx];

        if (c == MONSTRUO) {
            for (int e = 0; e < p->n_rivales; e++) {
                if (p->rivales[e].pos.x == bx && p->rivales[e].pos.y == by) {
                    p->rivales[e].vivo = 0;
                    break;
                }
            }
            p->mapa[by][bx] = LIBRE;
            p->sirKR.puntos += 500;
            p->sirKR.cd_disparo = 10;
            Beep(700, 50);
            return;
        }

        if (c == LIBRE) {
            p->sirKR.disparo.activo = 1;
            p->sirKR.disparo.dist = 0;
            p->sirKR.disparo.pos.x = bx;
            p->sirKR.disparo.pos.y = by;
            p->sirKR.disparo.dir.x = dx;
            p->sirKR.disparo.dir.y = dy;

            p->mapa[by][bx] = BALA;
            Beep(850, 20);
        }
    }
}

void moverProyectil(Partida *p) {
    if (p->sirKR.disparo.activo != 1) {
        return;
    }

    int bx = p->sirKR.disparo.pos.x;
    int by = p->sirKR.disparo.pos.y;
    int nx = bx + p->sirKR.disparo.dir.x;
    int ny = by + p->sirKR.disparo.dir.y;
    char c = p->mapa[ny][nx];

    if (c == MURO || c == PISO || c == ROCA) {
        p->mapa[by][bx] = LIBRE;
        p->sirKR.disparo.activo = 0;
        p->sirKR.disparo.dist = 0;
        p->sirKR.cd_disparo = 14;
        Beep(300, 20);
        return;
    }

    if (c == MONSTRUO) {
        for (int e = 0; e < p->n_rivales; e++) {
            if (p->rivales[e].pos.x == nx && p->rivales[e].pos.y == ny) {
                p->rivales[e].vivo = 0;
                break;
            }
        }
        p->mapa[ny][nx] = LIBRE;
        p->sirKR.puntos += 500;

        p->mapa[by][bx] = LIBRE;
        p->sirKR.disparo.activo = 0;
        p->sirKR.disparo.dist = 0;
        p->sirKR.cd_disparo = 10;
        Beep(700, 50);
        return;
    }

    p->mapa[by][bx] = LIBRE;
    p->sirKR.disparo.pos.x = nx;
    p->sirKR.disparo.pos.y = ny;
    p->mapa[ny][nx] = BALA;
    p->sirKR.disparo.dist++;

    if (p->sirKR.disparo.dist >= 5) {
        p->mapa[ny][nx] = LIBRE;
        p->sirKR.disparo.activo = 0;
        p->sirKR.disparo.dist = 0;
        p->sirKR.cd_disparo = 14;
    }
}

void moverMonstruos(Partida *p) {
    if (p->sirKR.t_super > 0) {
        return;
    }

    for (int i = 0; i < p->n_rivales; i++) {
        if (p->rivales[i].vivo == 0) {
            continue;
        }

        int rx = p->rivales[i].pos.x;
        int ry = p->rivales[i].pos.y;
        int jx = p->sirKR.pos.x;
        int jy = p->sirKR.pos.y;

        int dx = (jx > rx) ? 1 : ((jx < rx) ? -1 : 0);
        int dy = (jy > ry) ? 1 : ((jy < ry) ? -1 : 0);

        int dist_x = abs(jx - rx);
        int dist_y = abs(jy - ry);

        int intentos[2][2];
        if (dist_x >= dist_y) {
            intentos[0][0] = dx; intentos[0][1] = 0;
            intentos[1][0] = 0;  intentos[1][1] = dy;
        } else {
            intentos[0][0] = 0;  intentos[0][1] = dy;
            intentos[1][0] = dx; intentos[1][1] = 0;
        }

        for (int k = 0; k < 2; k++) {
            int m_dx = intentos[k][0];
            int m_dy = intentos[k][1];

            if (m_dx == 0 && m_dy == 0) continue;

            int ox = rx + m_dx;
            int oy = ry + m_dy;

            if (ox < 1 || ox >= COLS - 1 || oy < 1 || oy >= FILAS - 1) continue;

            char c = p->mapa[oy][ox];

            if (c == LIBRE || c == PISO || c == SIR_KR) {
                if (c == SIR_KR) {
                    manejarMuerte(p);
                    return;
                }

                p->mapa[ry][rx] = LIBRE;
                p->rivales[i].pos.x = ox;
                p->rivales[i].pos.y = oy;
                p->mapa[oy][ox] = MONSTRUO;
                break;
            }
        }
    }
}