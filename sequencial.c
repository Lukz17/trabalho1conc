#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char **argv)
{
    
    if (argc != 3) {
        fprintf(stderr, "Digite: %s <tamanhodo vetor> <nome do arquvo>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int n = atoi(argv[1]);
    if (n <= 0) {
        fprintf(stderr, "Erro: tamanho do vetor deve ser > 0\n");
        return EXIT_FAILURE; 
    }

    float *v1 = (float *)malloc(sizeof(float) * n);
    float *v2 = (float *)malloc(sizeof(float) * n);
    if (!v1 || !v2) {
        fprintf(stderr, "Erro: falha em malloc\n");
        free(v1); free(v2);
        return EXIT_FAILURE;
    }

    srand((unsigned)time(NULL));
    for (int i = 0; i < n; i++) {
        float r = 1.0f + (float)rand() / RAND_MAX * 9.0f; /* [1,10] */
        v1[i] = r;
    }
    for (int i = 0; i < n; i++) {
        float r = 1.0f + (float)rand() / RAND_MAX * 9.0f;
        v2[i] = r;
    }

    FILE *arq = fopen(argv[2], "wb");
    if (!arq) {
        perror("fopen");
        free(v1); free(v2);
        return EXIT_FAILURE;
    }

    if (fwrite(&n, sizeof(int), 1, arq) != 1 ||
        fwrite(v1, sizeof(float), n, arq) != (size_t)n ||
        fwrite(v2, sizeof(float), n, arq) != (size_t)n) {
        fprintf(stderr, "Erro na escrita do arquivo\n");
        fclose(arq); free(v1); free(v2);
        return EXIT_FAILURE;
    }
    fclose(arq);

    double prod = 0.0;
    for (int i = 0; i < n; i++)
        prod += (double)v1[i] * v2[i];

    arq = fopen(argv[2], "ab");
    if (!arq) {
        perror("fopen (append)");
        free(v1); free(v2);
        return EXIT_FAILURE;
    }
    if (fwrite(&prod, sizeof(double), 1, arq) != 1) {
        fprintf(stderr, "Erro ao gravar o produto\n");
        fclose(arq); free(v1); free(v2);
        return EXIT_FAILURE;
    }
    fclose(arq);

    free(v1);
    free(v2);
    return EXIT_SUCCESS;
}
