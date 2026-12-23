#!/usr/bin/env python3
"""Compile the actual C++ core to WebAssembly and embed it into offline HTML."""
import base64, os, pathlib, subprocess
root = pathlib.Path(__file__).resolve().parents[1]
out = root / 'dist'; out.mkdir(exist_ok=True)
exports = 'reset config advance pause x z raw_x raw_z ticks dropped discarded alpha field field_count actors actors_count camera ball_place ball_launch ball_config ball_x ball_y ball_z ball_speed ball_vx ball_vy ball_vz ball_spin ball_contacts ball_grounded ball_trail_count player_config player_speed player_vx player_vz player_fx player_fz player_contacts football_mode football_enabled football_restart football_action football_config football_state football_event football_goals football_outs football_passes football_shots football_controls football_losses football_charge football_last_power duel_mode duel_enabled duel_config duel_shield duel_tackle duel_rival_x duel_rival_z duel_ai duel_event duel_owner duel_won duel_lost duel_attempts duel_interceptions duel_blue_goals duel_red_goals duel_cooldown duel_shielding'.split()
cmd = [os.environ.get('CXX_WASM','clang++'), '--target=wasm32', '-std=c++23', '-O2', '-nostdlib', '-ffreestanding', '-fno-exceptions', '-fno-rtti', '-I'+str(root/'src'), str(root/'src/core/simulation.cpp'), str(root/'src/platform/wasm.cpp'), str(root/'src/platform/playground_wasm.cpp'), '-Wl,--no-entry', *['-Wl,--export=game_'+x for x in exports], '-o',str(out/'core.wasm')]
subprocess.run(cmd,check=True)
html=(root/'web/index.template.html').read_text(encoding='utf-8'); html=html.replace('__PLAYGROUND_JS__',(root/'web/playground.js').read_text(encoding='utf-8')); html=html.replace('__WASM_BASE64__',base64.b64encode((out/'core.wasm').read_bytes()).decode())
(out/'index.html').write_text(html,encoding='utf-8'); print('Built',out/'index.html')
