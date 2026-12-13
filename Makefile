CC ?= gcc

COMMON_SOURCE = mine.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c
UNIX_LIBS = -lGLEW -lGL -lGLU -lglut -lm -lpthread -ldl
WINDOWS_LIBS = -lglew32 -lfreeglut -lopengl32 -lglu32 -lwinmm

.PHONY: all clean demos syntax test test-worldgen test-inventory test-crafting test-combat test-camera test-horse test-audio test-save test-effects test-chunk-cache test-chunk-file test-world-external test-world-chunks test-world-render test-world-save-integration test-save-migration test-world-travel

all: mine

mine: $(COMMON_SOURCE)
	$(CC) $(COMMON_SOURCE) -o mine $(UNIX_LIBS)

demos: mine-matriz mine-barra mine-mouse mine-pausa

mine-matriz: $(COMMON_SOURCE)
	$(CC) $(COMMON_SOURCE) -DDEMO_UI_MATRIX_ONLY=1 -o demonstracao/mine-matriz $(UNIX_LIBS)

mine-barra: $(COMMON_SOURCE)
	$(CC) $(COMMON_SOURCE) -DDEMO_UI_FIXED_BAR=1 -o demonstracao/mine-barra $(UNIX_LIBS)

mine-mouse: $(COMMON_SOURCE)
	$(CC) $(COMMON_SOURCE) -DDEMO_UI_RAW_MOUSE_Y=1 -o demonstracao/mine-mouse $(UNIX_LIBS)

mine-pausa: $(COMMON_SOURCE)
	$(CC) $(COMMON_SOURCE) -DDEMO_UI_PAUSE_CLOCK=1 -o demonstracao/mine-pausa $(UNIX_LIBS)

syntax:
	$(CC) -fsyntax-only $(COMMON_SOURCE)

test-worldgen:
	$(CC) tests/worldgen_chunks_test.c src/worldgen.c src/chunks.c src/chunk_cache.c src/world.c -o tests/worldgen_chunks_test -lm
	./tests/worldgen_chunks_test

test-inventory:
	$(CC) tests/inventory_test.c src/inventory.c -o tests/inventory_test
	./tests/inventory_test

test-crafting:
	$(CC) tests/crafting_test.c src/crafting.c -o tests/crafting_test
	./tests/crafting_test

test-combat:
	$(CC) -Dmain=game_main -c mine.c -o tests/mine_test.o
	$(CC) tests/combat_progress_test.c tests/mine_test.o src/inventory.c src/crafting.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -o tests/combat_progress_test $(UNIX_LIBS)
	./tests/combat_progress_test

test-camera:
	$(CC) tests/camera_collision_test.c src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -o tests/camera_collision_test $(UNIX_LIBS)
	./tests/camera_collision_test

test-horse:
	$(CC) -Dmain=game_main -c mine.c -o tests/horse_mine_test.o
	$(CC) tests/horse_dismount_test.c tests/horse_mine_test.o src/inventory.c src/crafting.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -o tests/horse_dismount_test $(UNIX_LIBS)
	./tests/horse_dismount_test

test-audio:
	$(CC) tests/audio_animals_test.c -o tests/audio_animals_test -lm -lpthread -ldl
	./tests/audio_animals_test
	$(CC) tests/audio_fade_test.c -o tests/audio_fade_test -lm -lpthread -ldl
	./tests/audio_fade_test

test-save:
	$(CC) -Dmain=game_main -c mine.c -o tests/mine_save_test.o
	$(CC) tests/save_generator_test.c tests/mine_save_test.o src/inventory.c src/crafting.c src/entities.c src/world.c src/world_chunks.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c src/save.c src/effects.c src/audio.c src/player.c -o tests/save_generator_test $(UNIX_LIBS)
	./tests/save_generator_test tests/save_generator_test.dat

test-effects:
	$(CC) tests/effects_test.c -o tests/effects_test $(UNIX_LIBS)
	./tests/effects_test

test-chunk-cache:
	$(CC) tests/chunk_cache_test.c src/chunk_cache.c src/chunks.c -o tests/chunk_cache_test -lm
	./tests/chunk_cache_test

test-chunk-file:
	$(CC) tests/chunk_file_test.c src/chunk_file.c src/chunk_cache.c src/chunks.c src/worldgen.c -o tests/chunk_file_test -lm
	./tests/chunk_file_test

test-world-external:
	$(CC) tests/world_external_test.c src/world.c src/chunks.c src/chunk_cache.c src/worldgen.c src/player.c -o tests/world_external_test -lm
	./tests/world_external_test

test-world-chunks:
	$(CC) tests/world_chunks_test.c src/world_chunks.c src/world.c src/chunks.c src/chunk_cache.c src/chunk_file.c src/worldgen.c -o tests/world_chunks_test -lm
	./tests/world_chunks_test

test-world-render:
	$(CC) tests/world_render_test.c $(filter-out mine.c,$(COMMON_SOURCE)) -o tests/world_render_test $(UNIX_LIBS)
	./tests/world_render_test

test-world-save-integration:
	$(CC) tests/world_save_integration_test.c $(filter-out mine.c,$(COMMON_SOURCE)) -o tests/world_save_integration_test $(UNIX_LIBS)
	@tmp=$$(mktemp -d); (cd "$$tmp" && "$(CURDIR)/tests/world_save_integration_test")

test-save-migration:
	$(CC) tests/save_migration_versions_test.c $(filter-out mine.c,$(COMMON_SOURCE)) -o tests/save_migration_versions_test $(UNIX_LIBS)
	@tmp=$$(mktemp -d); (cd "$$tmp" && "$(CURDIR)/tests/save_migration_versions_test")
	@tmp=$$(mktemp -d); (cd "$$tmp" && "$(CURDIR)/tests/save_migration_versions_test" criar && "$(CURDIR)/tests/save_migration_versions_test" verificar)

test-world-travel:
	$(CC) tests/world_travel_integration_test.c $(filter-out mine.c,$(COMMON_SOURCE)) -o tests/world_travel_integration_test $(UNIX_LIBS)
	@tmp=$$(mktemp -d); (cd "$$tmp" && "$(CURDIR)/tests/world_travel_integration_test")

test: test-worldgen test-inventory test-crafting test-combat test-camera test-horse test-audio test-save test-effects test-chunk-cache test-chunk-file test-world-external test-world-chunks test-world-render test-world-save-integration test-save-migration test-world-travel

clean:
	$(RM) tests/mine_test.o tests/horse_mine_test.o tests/combat_progress_test tests/camera_collision_test tests/horse_dismount_test
	$(RM) tests/audio_animals_test tests/audio_fade_test
	$(RM) tests/mine_save_test.o tests/save_generator_test
	$(RM) tests/effects_test
	$(RM) tests/chunk_cache_test
	$(RM) tests/chunk_file_test
	$(RM) tests/world_external_test
	$(RM) tests/world_chunks_test
	$(RM) tests/world_render_test
	$(RM) tests/world_save_integration_test
	$(RM) tests/save_migration_versions_test
	$(RM) tests/world_travel_integration_test
	$(RM) mine mine.exe
	$(RM) demonstracao/mine-matriz demonstracao/mine-barra demonstracao/mine-mouse demonstracao/mine-pausa
