/* Sparks more */
#include "stage.h"

extern Spark sparks[124];
extern void free_spark();

void cut_spark_parts(s8 number, s8 value)
{
    s8 i;
    s32 spark;

    if (sparks[number].next >= 0) {
        if (value == 1)
            sparks[number].flags &= -5;
        for (i = 0; i < value; i++) {
            spark = number;
            number = sparks[number].next;
        }
        sparks[spark].next = -1;
        free_spark(number);
    }
}
