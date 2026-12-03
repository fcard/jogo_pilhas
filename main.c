#include "tabuleiro.h"
#include "erro.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>

#ifndef DIRECAO_NUMPAD
#define DIRECAO_NUMPAD 1
#endif


#ifndef CPU_ESPERA
#define CPU_ESPERA 1000
#endif

#if defined(_WIN32) || defined(_WIN64) || defined(__CYGWIN__)
#  include <windows.h>
#  define sleep(x) Sleep(x)
#else
#  include <unistd.h>
#  define CAT(a,b) a ## b
#  define psleep(n,x) struct timespec CAT(__ts, n) = { .tv_sec = x / 1000, .tv_nsec = 1'000'000*(x % 1000) }; nanosleep(&CAT(__ts, n), NULL)
#  define sleep(x) psleep(__COUNTER__, x)
#endif

static void flush_stdin_uncond() {
  int c;
  while ((c = getchar()) != '\n' && c != EOF) { }
}

#if DIRECAO_NUMPAD == 0
static void flush_stdin(bool* p) {
  if (*p) {
    flush_stdin_uncond();
    *p = false;
  }
}
#endif

static size_t ler_inteiro(const char* desc, size_t min, size_t max) {
  size_t r;
  printf("%s; Digite um numero :> ", desc);

  int n = scanf(" %zu", &r);
  if (n == 1 && (r >= min && r <= max)) {
    flush_stdin_uncond();
    return r;
  } else {
    flush_stdin_uncond();
    printf("Valor invalido!\n\n");
    return ler_inteiro(desc, min, max);
  }
}

static Coordenadas ler_coordenadas(const char* desc, size_t min, size_t max, size_t* linhasPuladas) {
  char cy;
  size_t rx, ry;
  printf("%s; Digite coordenadas :> ", desc);
  int n = scanf(" %c %zu", &cy, &rx);
  cy = toupper(cy);
  if (cy >= 'A') {
    ry = cy - 'A';
  }
  if (n == 2 && (rx >= min && rx <= max) && (ry >= min && ry <= max)) {
    return COORD(rx,ry);
  } else {
    flush_stdin_uncond();
    *linhasPuladas += 2;
    printf("Valores invalidos!\n\n");
    return ler_coordenadas(desc, min, max, linhasPuladas);
  }
}

#if DIRECAO_NUMPAD == 0
static bool endOfStr(char p) {
  return p == '\0' || p == '\n';
}
#endif

static Dir ler_direcao(const char* desc, size_t* linhasPuladas, bool* p) {
#if DIRECAO_NUMPAD == 0
  char d[4];
  printf("%s; Digite uma direcao :> ", desc);

  flush_stdin(p);
  fgets(d, 3, stdin);
  *p = d[0] != '\n' && d[1] != '\n' && d[2] != '\n' && d[3] != '\n';

  d[0] = toupper(d[0]);
  d[1] = toupper(d[1]);

  #define FLUSH_AND_RETURN(X) flush_stdin(p); return X

  if (d[0] == 'N') {
    if (endOfStr(d[1])) {
      FLUSH_AND_RETURN(Dir_Norte);
    } else if (d[1] == 'E' && endOfStr(d[2])) {
      FLUSH_AND_RETURN(Dir_Nordeste);
    } else if ((d[1] == 'O' || d[1] == 'W') && endOfStr(d[2])) {
      FLUSH_AND_RETURN(Dir_Noroeste);
    }
  } else if (d[0] == 'S') {
    if (endOfStr(d[1])) {
      FLUSH_AND_RETURN(Dir_Sul);
    } else if (d[1] == 'E' && endOfStr(d[2])) {
      FLUSH_AND_RETURN(Dir_Sudeste);
    } else if ((d[1] == 'O' || d[1] == 'W') && endOfStr(d[2])) {
      FLUSH_AND_RETURN(Dir_Sudoeste);
    }
  } else if ((d[0] == 'E' || d[0] == 'L') && endOfStr(d[1])) {
    FLUSH_AND_RETURN(Dir_Leste);
  } else if ((d[0] == 'W' || d[0] == 'O') && endOfStr(d[1])) {
    FLUSH_AND_RETURN(Dir_Oeste);
  }
#else
  size_t r = ler_inteiro(desc, 1, 9);
  switch (r) {
    case 1: return Dir_Sudoeste;
    case 2: return Dir_Sul;
    case 3: return Dir_Sudeste;
    case 4: return Dir_Oeste;
    case 6: return Dir_Leste;
    case 7: return Dir_Noroeste;
    case 8: return Dir_Norte;
    case 9: return Dir_Nordeste;
  }
#endif

#if DIRECAO_NUMPAD != 0
  flush_stdin_uncond();
#endif
  *linhasPuladas += 2;
  printf("Valor invalido!\n\n");
  return ler_direcao(desc, linhasPuladas, p);
}

static const char CPU_PL_STR[4][50] = {
  "Quantidade de Jogadores CPU (0=>2)",
  "Quantidade de Jogadores CPU (0=>3)",
  "Quantidade de Jogadores CPU (0=>4)",
  "Quantidade de Jogadores CPU (0=>5)",
};

int main() {
  srand(time(nullptr));
  Erro err = Successo;

  size_t linhasPuladas = 0;

  size_t numJogadores = ler_inteiro("Quantidade de Jogadores (2=>5)", 2, 5);
  size_t numCPU = ler_inteiro(CPU_PL_STR[numJogadores-2], 0, numJogadores);
  size_t tamanhoTabuleiro = ler_inteiro("Tamanho do Tabuleiro (5=>10)", 5, 10);

  bool jogadoresCPU[5] = {
    numCPU == numJogadores,
    numCPU >= numJogadores-1,
    numJogadores >= 3 && numCPU >= numJogadores-2,
    numJogadores >= 4 && numCPU >= numJogadores-3,
    numJogadores >= 5 && numCPU >= numJogadores-4,
  };

  VALIDAR(err, auto tab = tabuleiro_criar(tamanhoTabuleiro, numJogadores, &err));

  bool fimDeJogo = false;
  while (!fimDeJogo) {
    for (size_t jg = 0; jg < numJogadores; jg++) {
      if (tabuleiro_pode_jogar(tab, jg)) {
        printf("\n");
	Cor corDoJogador = Cor_Vermelho << jg;
        VALIDAR(err, tabuleiro_mostrar(tab, &err));
	printf("Turno do jogador [");
	imprimir_com_cor_de_fundo("  ", corDoJogador);
	printf("]\n");
	if (jogadoresCPU[jg]) {
          VALIDAR(err, Jogada jogadaCPU = tabuleiro_jogar_cpu(tab, jg, &err));
	  printf("Jogada: %c%zu; ", (char)jogadaCPU.coord.y + 'A', jogadaCPU.coord.x);
	  switch (jogadaCPU.dir) {
	    case Dir_Sul:   printf("S(2)\n"); break;
	    case Dir_Norte: printf("N(8)\n"); break;
	    case Dir_Leste: printf("E(6)\n"); break;
	    case Dir_Oeste: printf("W(4)\n"); break;
	    case Dir_Nordeste: printf("NE(9)\n"); break;
	    case Dir_Noroeste: printf("NW(7)\n"); break;
	    case Dir_Sudeste:  printf("SE(3)\n"); break;
	    case Dir_Sudoeste: printf("SW(1)\n"); break;
	  }
	  VALIDAR(err, tabuleiro_mover(tab, jogadaCPU.coord, jogadaCPU.dir, &err));
	  sleep(CPU_ESPERA);
	  
	} else {
  	  bool fimDaJogada;
	  do {
            Coordenadas de = ler_coordenadas("Posicao da jogada", 0, tamanhoTabuleiro, &linhasPuladas); 
	    if (tabuleiro_espaco_pertence_a(tab, de, jg, &err)) {
	      bool px = true;
	      Dir para = ler_direcao("Direcao da jogada", &linhasPuladas, &px);
	      VALIDAR(err, fimDaJogada = tabuleiro_mover(tab, de, para, &err));
	      if (!fimDaJogada) {
	        printf("Jogada invalida!\n\n");
	        if (linhasPuladas > 32) {
	          linhasPuladas = 0;
                  VALIDAR(err, tabuleiro_mostrar(tab, &err));
	          printf("Turno do jogador [");
	          imprimir_com_cor_de_fundo("  ", corDoJogador);
	          printf("]\n");
	        }
	      }
	    } else {
	      linhasPuladas += 2;
	      printf("Espaco nao pertence ao jogador!\n\n");
	      fimDaJogada = false;
	    }
  	  } while (!fimDaJogada);
	}
        fimDeJogo = true;
        for (size_t jgp = 0; jgp < numJogadores; jgp++) {
          if (tabuleiro_pode_jogar(tab, jgp)) {
            fimDeJogo = false;
	    break;
	  }
        }
      }
    }
  }

  printf("\n\n");
  VALIDAR(err, tabuleiro_mostrar(tab, &err));
  printf("\n\n");

  VALIDAR(err, Pilha* vencedores = pilha_criar(&err));
  size_t tamanhos[5] = {0,0,0,0,0};
  size_t tamanho_max = 0;

  VALIDAR(err, Pilha** resultado = tabuleiro_finalizar_resultado(tab, &err));
  for (size_t jg = 0; jg < numJogadores; jg++) {
    VALIDAR(err, tamanhos[jg] = pilha_tamanho(resultado[jg], &err));
    if (tamanhos[jg] > tamanho_max) {
      tamanho_max = tamanhos[jg];
      VALIDAR(err, pilha_limpar(vencedores, &err));
      VALIDAR(err, pilha_inserir(vencedores, pilha_topo(resultado[jg], &err), &err));
    } else if (tamanhos[jg] == tamanho_max) {
      VALIDAR(err, pilha_inserir(vencedores, pilha_topo(resultado[jg], &err), &err));
    }
  }

  for (size_t i = tamanho_max; i > 0; i--) {
    for (size_t jg = 0; jg < numJogadores; jg++) {
      printf("  ");
      if (tamanhos[jg] >= i) {
        auto cor = VALIDAR(err, pilha_topo(resultado[jg], &err));
        VALIDAR(err, pilha_desempilhar(resultado[jg], &err));
        imprimir_com_cor_de_fundo("  ", cor.cor);
      } else {
	printf("  ");
      }
    }
    printf("\n");
  }
  for (size_t jg = 0; jg < numJogadores; jg++) {
    printf("  ");
    printf("%2zu", tamanhos[jg]);
  }
  printf("\n\n");

  if (pilha_tamanho(vencedores, &err) == 1) {
    printf("Vencedor: [");
  } else {
    printf("Empate: [");
  }
  VALIDAR(err, pilha_imprimir(vencedores, "  ", &err));
  printf("]\n");
  return 0;
}



