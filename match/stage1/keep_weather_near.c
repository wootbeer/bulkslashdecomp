/* by itself: its declarations differ from the others' */
#include "stage.h"
extern WeatherAxes weather[];
void keep_weather_near(s32 a0, FIXED *a1)
{
    s32 i, v;

    for (i = 0; i <= 2; i++) {
        v = weather[a0].position[i] - a1[i] + 0x1000000;
        v &= 0x1FFFFFF;
        weather[a0].position[i] = v + a1[i] - 0x1000000;
    }
}



