#include <stdio.h>

int writeln(int x) {
    printf("%d\n", x);
    return 0;
}
int write(int x) {
    printf("%d", x);
    return 0;
}
int readln(int *x) {
    scanf("%d", x);
    return 0;
}

int writeln_real(double x) {
    printf("%lf\n", x);
    return 0;
}

int readln_real(double *x) {
    scanf("%lf", x);
    return 0;
}
