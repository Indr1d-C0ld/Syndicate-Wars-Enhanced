GLDIR = ../../../opengl
WRAP = player_cryo_add_cybmod player_agents_init_prev_weapon save_game_write load_game cryo_agents_assign_random_names_and_sex cryo_update_agents_from_player get_cryo_agent_name SDL_PollEvent building_hit_by_bullet draw_object draw_explode draw_ex_face enlist_draw_explode_type3 explode_face_delete draw_phwoar process_things engine_draw_whole_screen_top_down draw_sort_sprite_frame_pers_v SetAlphaScalingData draw_thing_object collapse_building draw_rot_object draw_object_face3_reflect draw_object_face4_reflect draw_object_face3g_textrd draw_object_face4g_textrd draw_sort_sprite_person_shadow apply_super_quick_light draw_hud SDL_CreateWindow SDL_GetWindowSurface SDL_UpperBlit SDL_UpdateWindowSurface SDL_Quit draw_drawlist_2 draw_floor_tile1a draw_floor_tile1b trigpoly draw_object_face3d_textrd draw_object_face4d_textrd
.PHONY: gl-build
gl-build: $(syndwarsfx_OBJECTS) $(syndwarsfx_DEPENDENCIES)
	python3 $(GLDIR)/movement.py ../../fx/src/people.c melchior-people.c
	$(CC) $(DEFS) $(DEFAULT_INCLUDES) $(INCLUDES) $(syndwarsfx_CPPFLAGS) $(CPPFLAGS) $(AM_CFLAGS) $(CFLAGS) -I../../fx/src -c melchior-people.c -o melchior-people.o
	$(CC) $(DEFS) $(DEFAULT_INCLUDES) $(INCLUDES) $(syndwarsfx_CPPFLAGS) $(CPPFLAGS) $(AM_CFLAGS) $(CFLAGS) -I../../fx/src -c melchior-player.c -o melchior-player.o
	$(CC) $(DEFS) $(DEFAULT_INCLUDES) $(INCLUDES) $(syndwarsfx_CPPFLAGS) $(CPPFLAGS) $(AM_CFLAGS) $(CFLAGS) -I../../fx/src -c melchior-weapon.c -o melchior-weapon.o
	python3 $(GLDIR)/shell-hooks.py
	$(CC) $(DEFS) $(DEFAULT_INCLUDES) $(INCLUDES) $(syndwarsfx_CPPFLAGS) $(CPPFLAGS) $(AM_CFLAGS) $(CFLAGS) -I../../fx/src -c melchior-building.c -o melchior-building.o
	$(CC) $(DEFS) $(DEFAULT_INCLUDES) $(INCLUDES) $(syndwarsfx_CPPFLAGS) $(CPPFLAGS) $(AM_CFLAGS) $(CFLAGS) -I../../fx/src -c melchior-thing_expld.c -o melchior-thing_expld.o
	$(CC) $(CPPFLAGS) $(CFLAGS) -I../../fx/src -O2 -std=gnu11 -c $(GLDIR)/renderer.c -o melchior-gl.o
	$(CXXLD) $(CXXFLAGS) $(LDFLAGS) -o ../../gl/syndwarsfx.tmp $(subst syndwarsfx-weapon.o,melchior-weapon.o,$(subst syndwarsfx-player.o,melchior-player.o,$(subst syndwarsfx-people.o,melchior-people.o,$(subst syndwarsfx-building.o,melchior-building.o,$(subst syndwarsfx-thing_expld.o,melchior-thing_expld.o,$(syndwarsfx_OBJECTS)))))) $(syndwarsfx_LDADD) melchior-gl.o $(LIBS) -l:libGL.so.1 -lpng16 $(addprefix -Wl$(comma)--wrap=,$(WRAP))
comma := ,

.PHONY: test-motion
test-motion:
	$(CC) $(CPPFLAGS) $(CFLAGS) -I../../fx/src -O2 -std=gnu11 -fwhole-program -ffunction-sections -fdata-sections -Wl,--gc-sections $(LDFLAGS) $(GLDIR)/test-motion.c -lm -o ../../test-motion
	../../test-motion
