/* by itself: its declarations differ from the others' */
#include "stage.h"
extern WeatherAxes weather[];
void keep_weather_near(s32 drop, FIXED *middle)
{
    s32 i, near;

    for (i = 0; i <= 2; i++) {
        near = weather[drop].position[i] - middle[i] + 0x1000000;
        near &= 0x1FFFFFF;
        weather[drop].position[i] = near + middle[i] - 0x1000000;
    }
}
