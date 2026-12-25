/* Weather */
#include "stage.h"

extern Player player;
extern WeatherPart weather[146];
extern u8 snow_kinds[], weather_kinds_4[], weather_kinds_6[];
extern s32 camera_offset[];
extern s16 stage;
extern s32 random();
extern void keep_weather_near();

void new_weather(s32 number, s16 *picture2)
{
    s32 drop;

    drop = number;
    weather[drop].flags |= *picture2;
    weather[drop].picture = picture2[1];
    weather[drop].color = picture2[2];
    weather[drop].position.x = player.position.x + (random() - 0x8000) * 512;
    weather[drop].position.y = (random() - 0x8000) * 512 + player.position.y;
    weather[drop].position.z = (random() - 0x8000) * 512 + player.position.z;
}

void weather_stage_2(s32 drop)
{
    s32 camera_offset2;
    Vector place;

    if (weather[drop].flags > 0) {
        new_weather(drop, snow_kinds);
        weather[drop].speed = (random() + 0x10000) * 2;
    }
    weather[drop].position.y += weather[drop].speed * 8;
    place.x = camera_offset[0];
    camera_offset2 = camera_offset[1];
    place.y = camera_offset2;
    place.z = camera_offset[2];
    if (camera_offset2 > -0x1000000)
        place.y = -0x1000000;
    keep_weather_near(drop, &place);
}

void weather_stage_4(s32 drop)
{
    s32 random_value, picture2;

    if (weather[drop].flags > 0) {
        new_weather(drop, weather_kinds_4);
        random_value = random();
        random_value = random_value * 3 >> 16;
        if (random_value > 2)
            random_value = 0;
        picture2 = random_value + (s16)weather[drop].picture;
        weather[drop].picture = picture2;
    }
    keep_weather_near(drop, camera_offset);
}

void weather_stage_6(s32 drop)
{
    s32 random_value, picture2, random_value2, camera_offset2;
    Vector place;

    if (weather[drop].flags > 0) {
        new_weather(drop, weather_kinds_6);
        random_value = random();
        random_value = random_value * 3 >> 16;
        if (random_value > 2)
            random_value = 0;
        picture2 = random_value + (s16)weather[drop].picture;
        weather[drop].picture = picture2;
        random_value2 = random();
        weather[drop].speed = random_value2 + 0x20000;
    }
    weather[drop].position.x += 0x20000;
    weather[drop].position.y += weather[drop].speed;
    weather[drop].position.z += 0x10000;
    place.x = camera_offset[0];
    camera_offset2 = camera_offset[1];
    place.y = camera_offset2;
    place.z = camera_offset[2];
    if (camera_offset2 > -0x1000000)
        place.y = -0x1000000;
    keep_weather_near(drop, &place);
}

void weather_task(void)
{
    s16 i;

    for (i = 0; i < 146; i++) {
        if (weather[i].flags) {
            switch (stage + 1) {
            case 2:
                weather_stage_2(i);
                break;
            case 4:
                weather_stage_4(i);
                break;
            case 6:
                weather_stage_6(i);
                break;
            }
            weather[i].age++;
        }
    }
}

void init_weather(void)
{
    s32 values[7];
    s32 i;

    values[0] = 0;
    values[1] = 1;
    values[2] = 0;
    values[3] = 1;
    values[4] = 0;
    values[5] = 1;
    values[6] = 0;
    for (i = 0; i <= 145; i++) {
        weather[i].flags = 0;
        weather[i].age = 0;
        weather[i].position.z = 0;
        weather[i].position.y = 0;
        weather[i].position.x = 0;
        weather[i].speed = 0x10000;
        weather[i].angle = 0;
        weather[i].color = 0;
        weather[i].picture = 0;
        weather[i].unknown_1A = 0;
    }
    if (*((s32 *)((u8 *)values + stage * 4)))
        for (i = 0; i <= 145; i++)
            weather[i].flags = 1;
}
