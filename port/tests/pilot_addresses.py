"""Writes gen/pilot.h for tests/pilot.c: where each stage has the variables that the pilot looks at"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools'))
import translate

NAMES = ('objects next_target_object targets targets_left player player_warp room elevators object_destroyed talk_scene '
         'camera paused bomb_objects room_doors frame_count').split()
g = translate.Generator()
out = ['/* Made by port/tests/pilot_addresses.py */', 'typedef struct { u32 ' + ', '.join(NAMES) + '; } StagePlaces;',
       'static const StagePlaces stage_places[7] = {']
for i in range(1, 8):
    p = f'stage{i}'
    places = [g.by[p].get(n) or 0 for n in NAMES]
    out.append('    { ' + ', '.join(f'0x{a:08X}u' for a in places) + ' },')
    print(p, 'has no', [n for n, a in zip(NAMES, places) if not a])
translate.write(os.path.join(translate.GEN, 'pilot.h'), '\n'.join(out + ['};']) + '\n')
