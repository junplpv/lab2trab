#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <time.h>
#include <string.h>

// Declarando as teclas
enum teclas {
    esc = 27, //desistir
    tab = 9,
    enter = 13,
    espaco = 32,
    r = 114,
    t0 = 48,
    t1 = 49,
    t2 = 50,
    t3 = 51,
    t4 = 52,
    t5 = 53,
    t6 = 54,
    t7 = 55,
    t8 = 56,
    t9 = 57,
    t10 = 58, // tecla 10 imaginaria, corresponde na verdade ao :
    n = 110,
    n_maiu = 78
};

// Estado do jogo atual
typedef struct {
    bool fechou_jogo;
    bool terminou_partida;
    bool terminou_onda;
    bool jogo_noturno;
    int numero_da_onda;
    int pontos;
    int ataques_longes;
    int posicoes_deslocadas;
    int bonus_N;
    int inimigos_inativos;
    int tiros_restantes;
    char arma_selecionada;
    int arma_sel_ind;
    int escudos_restantes;

    char ataques_inimigos[11];
    int distancia_inimigo;

    char lista_ataques_di[12];
    char lista_ataques_no[7];

    double tempo_entre_ini_mov;
    double tempo_entre_atual;
    int diurna_ou_noturna;
} estado_t;

// Ler o caractere escrito
char lechar() {
    fflush(stdout);
    char c;
    if (fread(&c, 1, 1, stdin) == 1) return c;
    return 0;
}

// implementação de um cronômetro
typedef struct timespec crono;
crono c1;
double tempo = 0;

// inicializa um cronômetro com a hora atual
void crono_inicia(crono *c) {
    clock_gettime(CLOCK_MONOTONIC, c);
}

// retorna o tempo passado desde que o cronômetro *c foi iniciado, em segundos
double crono_parcial(crono *c) {
    crono agora;
    clock_gettime(CLOCK_MONOTONIC, &agora);

    double segundos = agora.tv_sec - c->tv_sec;
    double nanosegundos = agora.tv_nsec - c->tv_nsec;
    return segundos + 1e-9 * nanosegundos;
}

// Preparar o estado inicial
void inicializar_estado(estado_t *est) {
    system("clear");
    est->fechou_jogo = false;
    est->terminou_partida = false;
    est->terminou_onda = false;
    est->jogo_noturno = false;
    est->numero_da_onda = 1;
    est->pontos = 0;
    est->ataques_longes = 0;
    est->posicoes_deslocadas = 0;
    est->bonus_N = 0;
    est->inimigos_inativos = 20;
    est->tiros_restantes = 30;
    est->arma_selecionada = '0';
    est->arma_sel_ind = 0;
    est->escudos_restantes = 3;
    est->distancia_inimigo = 13;

    est->diurna_ou_noturna = 5; //5/5 chance de ser diurna no comeco

    //Lista de ataques
    strcpy(est->lista_ataques_di, "0123456789N");
    strcpy(est->lista_ataques_no, "02468N");

    est->tempo_entre_ini_mov = 2;
    est->tempo_entre_atual = est->tempo_entre_ini_mov;
    for (int i = 0; i < 10; i++) {
        est->ataques_inimigos[i] = ' ';
    }
    est->ataques_inimigos[10] = '\0';
    crono_inicia(&c1);
}

// Comandos para preparar o jogo
void inicializar_programa() {
    system("stty raw -echo min 0 time 1 opost");
    setvbuf(stdin, NULL, _IONBF, 0);
    srand(time(NULL));
    system("clear");
}

void tocar_som(char som, bool paralelo) {
    char s[64] = "aplay -q ";
    if (som == ' ') { //igual o som do tiro errado
        strcat(s, "x.2.wav");
    }
    if (som >= '0' && som <= '9') {
        char t[64];
        sprintf(t, "%c.3.wav", som);
        strcat(s, t);
    }
    if (som == 'n') {
        strcat(s, "11.3.wav");
    }
    if (som == 'N') {
        strcat(s, "11.4.wav");
    }
    if (som == ')') {
        strcat(s, "12.3.wav");
    }
    if (som == 'o') { //fim de onda
        strcat(s, "12.4.wav 11.4.wav 10.4.wav");
    }
    if (paralelo) {
        strcat(s, " &");
    }
    system(s);
}

int pontuar(estado_t *est) {
    int pontos_add = 0;
    // destruir ataque vale 1 se o inimigo estiver na pos. mais a direita
    // 1 ponto a mais para cada posicao que o ataque deslocou
    // n vale x2 (pode evaluar por cada dano?)
    pontos_add += est->ataques_longes;
    pontos_add += est->posicoes_deslocadas;
    pontos_add += est->bonus_N;
    // cada tiro nao disparado vale 2 pontos
    pontos_add += est->tiros_restantes*2;
    // cada escudo nao destruido vale 10
    pontos_add += est->escudos_restantes*10;
    if (est->jogo_noturno) { //x2 pontos adicionados
        return pontos_add * 2;
    }
    return pontos_add;
}

int encontrar_prox_inim(char lista[], int tam) {
    for (int i = tam - 1; i >= 0; i--) {
        if (lista[i] != ' ') {
            if (i == tam - 1) return -1;
            return i + 1;
        } 
        if (i == 0) {
            return i;
        }
    }
    return -1;
}

void adc_inimigos(estado_t *est) {
    //faz som?
    system("clear");
    int ind = encontrar_prox_inim(est->ataques_inimigos, 10);
    if (est->inimigos_inativos > 0) {
        if (ind != -1) {
            char ataques[16];
            char novo_ini;
            int num_ale;
            if (est->jogo_noturno) {
                strcpy(ataques, est->lista_ataques_no);
                num_ale = rand() % 6;
            } else {
                strcpy(ataques, est->lista_ataques_di);
                num_ale = rand() % 11; 
            }
            novo_ini = ataques[num_ale];
            est->ataques_inimigos[ind] = novo_ini;
            est->inimigos_inativos--;
        }
    }
}

int mova_esquerda(char *lista) {
    bool lista_vazia = true;
    for (int i = 0; ; i++) {
        if (lista[i] != ' ') lista_vazia = false;
        if (lista[i + 1] == '\0') { 
            lista[i] = ' ';
            if (lista_vazia) return 1; //parar
            return 0; //fim da lista
        }
        lista[i] = lista[i + 1];
    }
}

int encontrar_prim_inim_do_tipo(estado_t *est, int tam, char tipo) {
    for (int i = 0; i < tam; i++) {
        if (est->ataques_inimigos[i] == tipo) {
            return i;
        }
        bool ataqueN = est->ataques_inimigos[i] == 'N' || est->ataques_inimigos[i] == 'n';
        if (ataqueN && tipo == 'N') {
            return i;
        }
    }
    return -1; //nenhum inimigo
}

int encontrar_ult_inim(estado_t *est, int tam) {
    for (int i = tam - 1; i >= 0; i--) {
        if (est->ataques_inimigos[i] != ' ') {
            return i;
        }
    }
    return -1;
}

void destrua_inimigo(estado_t *est, int inim_destr) {
    if (est->ataques_inimigos[inim_destr] == 'N') {
        est->ataques_inimigos[inim_destr] = 'n';
        est->bonus_N++;
    } else {
        est->ataques_inimigos[inim_destr] = ' ';
    }
    est->posicoes_deslocadas += est->distancia_inimigo + inim_destr;
    int ult_inim = encontrar_ult_inim(est, strlen(est->ataques_inimigos));
    if (ult_inim != -1) {
        if (inim_destr == ult_inim) {
            est->ataques_longes++;
        }
    }
    while (est->ataques_inimigos[0] == ' ') {
        if (mova_esquerda(est->ataques_inimigos)) break;
        est->distancia_inimigo++;
    }
}

void nova_onda_estado(estado_t *est) {
    system("clear");
    est->numero_da_onda++;
    //intervalo temporal
    //cheque a diferenca de valores
    est->arma_selecionada = '0';
    est->arma_sel_ind = 0;
    est->tempo_entre_ini_mov *= 0.9; // tempo diminui 10% cada onda

    //aleatoriamente noturno
    int ale = (rand() % 5) + 1;
    if (est->diurna_ou_noturna >= ale) {
        est->jogo_noturno = false;
    } else {
        est->jogo_noturno = true;
    }
    //chance de ser noturna aumenta
    if (est->diurna_ou_noturna > 1) {
        est->diurna_ou_noturna -= 1;
    }

    if (est->jogo_noturno) {
        est->tiros_restantes = 30;
        est->inimigos_inativos = 15;
        est->distancia_inimigo = 8;
        est->tempo_entre_atual = est->tempo_entre_ini_mov * 3;
        //6 ataques
    } else {
        est->tiros_restantes = 30;
        est->inimigos_inativos = 20;
        est->distancia_inimigo = 13;
        est->tempo_entre_atual = est->tempo_entre_ini_mov;
        //11 ataques
    }
    for (int i = 0; i < 10; i++) {
        est->ataques_inimigos[i] = ' ';
    }
    est->ataques_inimigos[10] = '\0';

    est->terminou_onda = false;
    crono_inicia(&c1);
}

void atire_arma(estado_t *est) {
    if (est->tiros_restantes > 0) {
        int inimigo_sel = encontrar_prim_inim_do_tipo(est, strlen(est->ataques_inimigos), est->arma_selecionada);
        if (inimigo_sel != -1) {
            tocar_som(est->arma_selecionada, true);
            destrua_inimigo(est, inimigo_sel);
        } else {
            tocar_som(' ', true); //errou
        }
        est->tiros_restantes--;
    }
}

void ative_sonar(estado_t *est) {
    for (int i = 0; i < est->escudos_restantes; i++) {
        tocar_som(')', false);
    }
    for (int i = 0; i < est->distancia_inimigo; i++) {
        tocar_som(' ', false);
    }
    for (int i = 0; i < 10; i++) {
        tocar_som(est->ataques_inimigos[i], false);
    }
}

void trocar_arma(estado_t *est) {
    est->arma_sel_ind++;
    if (est->jogo_noturno) {
        est->arma_sel_ind %= 6;
        est->arma_selecionada = est->lista_ataques_no[est->arma_sel_ind];
    } else {
        est->arma_sel_ind %= 11;
        est->arma_selecionada = est->lista_ataques_di[est->arma_sel_ind];
    }
    tocar_som(est->arma_selecionada, true);
}

int processa_teclado(estado_t *est) {
    char tecla = lechar();

    if (tecla != 0) {
        // processa tecla
        if (tecla == esc) {
            est->terminou_onda = true;
            est->terminou_partida = true;
            est->fechou_jogo = true;
            return tecla;
        }
        if (tecla == tab) {
            trocar_arma(est);
            return tecla;
        }
        if (tecla == enter) {
            atire_arma(est);
            return tecla;
        }
        if (tecla == espaco) {
            ative_sonar(est);
            return tecla;
        }
        return tecla;
    }
    return tecla;
}

void temporizar(estado_t *est) {
    if (tempo >= est->tempo_entre_atual) {
        crono_inicia(&c1);
        tempo = 0;

        //mover
        adc_inimigos(est);
        if (est->distancia_inimigo > 0) {
            est->distancia_inimigo--;
        } else {
            if (est->escudos_restantes > 0) {
                est->escudos_restantes--;
                //delete o primeiro ataque, qualquer seja
                destrua_inimigo(est, 0);
                est->distancia_inimigo++;
            } else {
                //fim do jogo
                est->terminou_onda = true;
                est->terminou_partida = true;
                system("clear");
            }
        }
    }
    tempo = crono_parcial(&c1);
}

void mostra_tela(estado_t *est) {
    //Começo da tela
    if (est->jogo_noturno) {
        printf("%d", est->pontos);
        return;
    } else {
        printf("%d %d %c", est->pontos, est->tiros_restantes, est->arma_selecionada);
    }
    for (int i = 0; i < est->escudos_restantes; i++) { //Escudos
        printf(")");
    }
    for (int i = 0; i < est->distancia_inimigo; i++) { //Distancia para primeiro inimigo
        printf(" ");
    }
    printf("%s", est->ataques_inimigos); //inimigos
    printf("\r"); //Volte ao inicio
}

// Loop da onda atual
void joga_onda(estado_t *est) {
    while (!est->terminou_onda) {
        //pontuar
        //processar teclado
        processa_teclado(est);
        temporizar(est);
        mostra_tela(est);
        // matou todos inimigos
        if (est->inimigos_inativos == 0) {
            bool todos_espaco = true;
            for (int i = 0; i < 10; i++) {
                if (est->ataques_inimigos[i] != ' ') {
                    todos_espaco = false;
                }
            }
            if (todos_espaco) {
                est->terminou_onda = true;
            }
        }
    }
}

// Loop da partida atual
void joga_partida(estado_t *est) {
    while (!est->terminou_partida) {
        joga_onda(est);
        est->pontos += pontuar(est);
        tocar_som('o', true); //som fim de onda/partida
        if (!est->terminou_partida) {
            nova_onda_estado(est);
        }
    }
}

void salvar_pontos(estado_t *est) {
    FILE *arq = fopen("pontos", "r");
    int pontos[3];

    if (arq == NULL) {
        arq = fopen("pontos", "w"); //crie se nao existe
        fprintf(arq, "0 0 0");

        pontos[0] = 0;
        pontos[1] = 0;
        pontos[2] = 0;
    } else {
        fscanf(arq, "%d %d %d ", &pontos[0], &pontos[1], &pontos[2]);
    }

    //novos melhores pontos
    for (int i = 0; i < 3; i++) {
        if (est->pontos > pontos[i]) {
            for (int j = 2; j > i; j--) {
                pontos[j] = pontos[j - 1];
            }
            pontos[i] = est->pontos;
            break;
        }
    }
    arq = fopen("pontos", "w");
    fprintf(arq, "%d %d %d", pontos[0], pontos[1], pontos[2]);
    fclose(arq);
}

void mostrar_pontos(estado_t *est) {
    system("clear");
    FILE *arq = fopen("pontos", "r");
    int pontos[3];

    if (arq == NULL) {
        return;
    }

    fscanf(arq, "%d %d %d ", &pontos[0], &pontos[1], &pontos[2]);

    printf("\nPontos:\nEsse jogo: %d\n#1: %d\n#2: %d\n#3: %d\n", est->pontos, pontos[0], pontos[1], pontos[2]);
    fclose(arq);
}

//salve e mostre os 3 maiores pontos de um arquivo
void pontuacao(estado_t *est) {
    salvar_pontos(est);
    if (!est->fechou_jogo) mostrar_pontos(est);
}

void terminar_ou_continuar(estado_t *est) {
    //muda a variavel fechou do estado, continua se o jogador digite r
    printf("Digite R para continuar, digite ESC para fechar o jogo.");
    for (;;) {
        char tecla = lechar();

        if (tecla != 0) {
            if (tecla == r) {
                printf("\r");
                inicializar_estado(est);
                return;
            }
            if (tecla == esc) {
                est->fechou_jogo = true;
                return;
            }
        }
    }
}

// Comandos para fechar o programa
void terminar_programa() {
    system("stty sane");
}

int main() {
    inicializar_programa();

    estado_t estado;
    inicializar_estado(&estado);

    while (!estado.fechou_jogo) {
        joga_partida(&estado);
        pontuacao(&estado);
        if (!estado.fechou_jogo) terminar_ou_continuar(&estado);
    }

    terminar_programa();
}