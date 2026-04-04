#include <stdio.h>
#include "uthread.h"

int main(void) {
    void *ret = NULL;
    int r1 = uthread_join(999, &ret);
    int r2 = uthread_join(0, &ret);
    printf("%d %d\n", r1, r2);
    return 0;
}
