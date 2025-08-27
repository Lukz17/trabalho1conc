#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <math.h>
#include <time.h>                   
              

typedef struct {
    float *v1, *v2;
    int    comeco;
    int    num_op;
} t_Args;

typedef struct {
    float resultado;
} t_Ret;


void *multiplica(void *arg) {
    t_Args *args = (t_Args *)arg;

    double parcial = 0.0;
    for (int i = 0; i < args->num_op; i++)
        parcial += (double)args->v1[args->comeco + i] *
                   args->v2[args->comeco + i];

    t_Ret *ret = (t_Ret *)malloc(sizeof(t_Ret));
    if (!ret) { fprintf(stderr, "Erro no malloc da thread\n"); pthread_exit(NULL); }
    ret->resultado = (float)parcial;

    free(arg);
    pthread_exit((void *)ret);
}


int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <n_threads> <arquivo.bin>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int nthreads = atoi(argv[1]);
    if (nthreads <= 0) {
        fprintf(stderr, "Erro: n_threads deve ser > 0\n");
        return EXIT_FAILURE;
    }


    FILE *arq = fopen(argv[2], "rb");
    if (!arq) { perror("fopen"); return EXIT_FAILURE; }

    int n = 0;
    if (fread(&n, sizeof(int), 1, arq) != 1 || n <= 0) {
        fprintf(stderr, "Erro lendo tamanho do vetor\n");
        fclose(arq); return EXIT_FAILURE;
    }

    if (nthreads > n) nthreads = n;

    float *v1 = (float *)malloc(sizeof(float) * n);
    float *v2 = (float *)malloc(sizeof(float) * n);
    if (!v1 || !v2) {
        fprintf(stderr, "Erro no malloc de vetores\n");
        free(v1); free(v2); fclose(arq); return EXIT_FAILURE;
    }

    if (fread(v1, sizeof(float), n, arq) != (size_t)n ||
        fread(v2, sizeof(float), n, arq) != (size_t)n) {
        fprintf(stderr, "Erro lendo vetores\n");
        free(v1); free(v2); fclose(arq); return EXIT_FAILURE;
    }

    double prod_seq;
    if (fread(&prod_seq, sizeof(double), 1, arq) != 1) {
        fprintf(stderr, "Erro lendo produto sequencial\n");
        free(v1); free(v2); fclose(arq); return EXIT_FAILURE;
    }
    fclose(arq);


    int *v_ops = (int *)calloc(nthreads, sizeof(int));
    if (!v_ops) { fprintf(stderr, "Erro no malloc de v_ops\n"); goto erro_mem; }

    int base = n / nthreads, sobra = n % nthreads;
    for (int i = 0; i < nthreads; i++)
        v_ops[i] = base + (i < sobra);

    pthread_t *tid = (pthread_t *)malloc(sizeof(pthread_t) * nthreads);
    if (!tid) { fprintf(stderr, "Erro no malloc de tid\n"); goto erro_mem; }

    double tempo_total = 0.0;         
    double prod_par_ultimo = 0.0;     


    for (int repeticao = 0; repeticao < 5; repeticao++) {
        clock_t inicio = clock();    

        
        int ini = 0;
        for (int i = 0; i < nthreads; i++) {
            t_Args *a = (t_Args *)malloc(sizeof(t_Args));
            if (!a) { fprintf(stderr, "Erro no malloc de args\n"); goto erro_thr; }

            a->v1 = v1; a->v2 = v2;
            a->comeco = ini;
            a->num_op = v_ops[i];
            ini += v_ops[i];

            if (pthread_create(&tid[i], NULL, multiplica, (void *)a)) {
                fprintf(stderr, "Erro na criacao da thread\n");
                free(a); goto erro_thr;
            }
        }

        
        double prod_par = 0.0;
        for (int i = 0; i < nthreads; i++) {
            t_Ret *ret;
            if (pthread_join(tid[i], (void **)&ret)) {
                fprintf(stderr, "Erro no join\n"); goto erro_thr;
            }
            if (ret) { prod_par += ret->resultado; free(ret); }
        }

        clock_t fim = clock();        

        double duracao = (double)(fim - inicio) / CLOCKS_PER_SEC;
        tempo_total += duracao;

        prod_par_ultimo = prod_par;   
    }
 
    double var_rel = 0.0;
    if (prod_seq != 0.0)
        var_rel = fabs((prod_seq - prod_par_ultimo) / prod_seq);

    printf("Produto sequencial : %.15f\n", prod_seq);
    printf("Produto concorrente: %.15f\n", prod_par_ultimo);
    printf("Variacao relativa  : %.15f\n", var_rel);
    printf("Tempo medio (%d exec): %.15f s\n",
           5, tempo_total / 5);

    free(tid); free(v_ops); free(v1); free(v2);
    return EXIT_SUCCESS;

erro_thr:
    free(tid);
erro_mem:
    free(v_ops); free(v1); free(v2);
    return EXIT_FAILURE;
}
