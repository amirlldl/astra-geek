#include <stdio.h>
int main(void) {
    int a[] = {2,3,5,7};
    int sum = 0;
    for (int i=0; i<4; ++i) sum += a[i];
    printf("TinyCC on Astra: %d\n",sum);
    return 0;
}


