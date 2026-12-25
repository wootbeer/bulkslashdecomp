/* by itself: its declarations differ from the others' */
#include "stage.h"
extern FlyingCharacter flying_characters[];
extern s16 flying_character_count;
extern s32 slDivFX();
extern u32 slSquart();
s32 fly_in_text(Box box, s32 from, s32 to, s32 color)
{
    s16 x, y;
    u16 *text, character;
    s32 distance;
    struct { s32 x, y; } way;

    color <<= 12;
    text = box.text;
    x = 0;
    y = 0;
    while (y < box.height) {
        character = *text++;
        if (character) {
            flying_characters[flying_character_count].character = character | color;
            switch (from) {
            case 0:
                flying_characters[flying_character_count].from_x = box.x + x;
                flying_characters[flying_character_count].from_y = -1;
                break;
            case 1:
                flying_characters[flying_character_count].from_x = box.x + x;
                flying_characters[flying_character_count].from_y = 29;
                break;
            case 2:
                flying_characters[flying_character_count].from_x = -1;
                flying_characters[flying_character_count].from_y = box.y + y;
                break;
            case 3:
                flying_characters[flying_character_count].from_x = 40;
                flying_characters[flying_character_count].from_y = box.y + y;
                break;
            case 4:
                flying_characters[flying_character_count].from_x = box.x + (box.width >> 1);
                flying_characters[flying_character_count].from_y = box.y + (box.height >> 1);
                break;
            case 5:
                distance = slSquart((x - (box.width >> 1)) * (x - (box.width >> 1)) + (y - (box.height >> 1)) * (y - (box.height >> 1)));
                if (distance) {
                    way.x = slDivFX(distance << 16, (x - (box.width >> 1)) << 16);
                    way.y = slDivFX(distance << 16, (y - (box.height >> 1)) << 16);
                } else {
                    way.x = 0;
                    way.y = 0x10000;
                }
                flying_characters[flying_character_count].from_x = box.x + (box.width >> 1) + (way.x * 32 >> 16);
                flying_characters[flying_character_count].from_y = box.y + (box.width >> 2) + (way.y * 32 >> 16);
                break;
            }
            flying_characters[flying_character_count].to_x = box.x + x;
            flying_characters[flying_character_count].to_y = box.y + y;
            flying_characters[flying_character_count].x = -1;
            switch (to) {
            case 0:
                flying_characters[flying_character_count].next_x = box.x + x;
                flying_characters[flying_character_count].next_y = -1;
                break;
            case 1:
                flying_characters[flying_character_count].next_x = box.x + x;
                flying_characters[flying_character_count].next_y = 29;
                break;
            case 2:
                flying_characters[flying_character_count].next_x = -1;
                flying_characters[flying_character_count].next_y = box.y + y;
                break;
            case 3:
                flying_characters[flying_character_count].next_x = 40;
                flying_characters[flying_character_count].next_y = box.y + y;
                break;
            case 4:
                flying_characters[flying_character_count].next_x = box.x + (box.width >> 1);
                flying_characters[flying_character_count].next_y = box.y + (box.height >> 1);
                break;
            case 5:
                distance = slSquart((x - (box.width >> 1)) * (x - (box.width >> 1)) + (y - (box.height >> 1)) * (y - (box.height >> 1)));
                if (distance) {
                    way.x = slDivFX(distance << 16, (x - (box.width >> 1)) << 16);
                    way.y = slDivFX(distance << 16, (y - (box.height >> 1)) << 16);
                } else {
                    way.x = 0;
                    way.y = 0x10000;
                }
                flying_characters[flying_character_count].next_x = box.x + (box.width >> 1) + (way.x * 32 >> 16);
                flying_characters[flying_character_count].next_y = box.y + (box.width >> 2) + (way.y * 32 >> 16);
                break;
            }
            flying_character_count++;
        }
        x++;
        if (x == box.width) {
            x = 0;
            y++;
        }
    }
}



