#include <libgen.h>
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime/Engine.h"
#include "runtime/StoryLoader.h"
#include "view/StoryView.h"

static const char * _savePath = ".build/save.json";

static Story * _loadStory(const char * jsonPath) {
	Story * story = StoryLoader_load(jsonPath);
	if (story == NULL) {
		fprintf(stderr, "Failed to load story from %s\n", jsonPath);
		return NULL;
	}
	/* Asset paths are relative to the directory of story.json. */
	char * pathCopy = (char *) malloc(strlen(jsonPath) + 1);
	strcpy(pathCopy, jsonPath);
	StoryLoader_resolveAssetPaths(story, dirname(pathCopy));
	free(pathCopy);
	return story;
}

/** The language has no title, so the name of the first scene is used instead. */
static void _copyTitle(const Story * story, char * title, size_t size) {
	const char * name = "StoryScript";
	if (story->scenes != NULL && story->scenes->head != NULL && story->scenes->head->name != NULL) {
		name = story->scenes->head->name;
	}
	snprintf(title, size, "%s", name);
	for (char * c = title; *c != '\0'; c++) {
		if (*c == '_') *c = ' ';
	}
}

static void _handleStoryInput(Engine * engine, StoryView * view) {
	int choiceCount = Engine_getChoiceCount(engine);
	int chosen = -1;
	if (choiceCount == 0) {
		bool advance = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
		if (advance && !StoryView_advanceText(view)) {
			Engine_advance(engine);
			StoryView_restartText(view);
		}
		return;
	}
	if (IsKeyPressed(KEY_DOWN)) StoryView_moveSelection(view, engine, 1);
	if (IsKeyPressed(KEY_UP)) StoryView_moveSelection(view, engine, -1);
	if (IsKeyPressed(KEY_ENTER)) chosen = StoryView_getSelection(view);
	for (int i = 0; i < choiceCount && i < 9; i++) {
		if (IsKeyPressed(KEY_ONE + i)) chosen = i;
	}
	if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) chosen = StoryView_getHoveredChoice(view, engine);
	if (chosen >= 0) {
		Engine_selectChoice(engine, chosen);
		StoryView_restartText(view);
	}
}

const int main(const int length, const char ** arguments) {
	if (length < 2) {
		printf("Usage: storyscript-player <story.json>\n");
		return 1;
	}
	const char * jsonPath = arguments[1];
	Story * story = _loadStory(jsonPath);
	if (story == NULL) return 1;

	char title[160];
	_copyTitle(story, title, sizeof(title));

	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
	InitWindow(1280, 720, title);
	SetWindowMinSize(640, 360);
	InitAudioDevice();
	SetTargetFPS(60);

	Engine * engine = Engine_create(story);
	StoryView * view = StoryView_create();
	Screen screen = SCREEN_TITLE;

	/* A story that never waits for the reader has nothing to show: close right away. */
	bool running = !Engine_isFinished(engine);
	while (running && !WindowShouldClose()) {
		Engine_update(engine);
		Engine_updateAudio(engine);

		if (IsKeyPressed(KEY_F9)) {
			if (Engine_loadState(engine, _savePath)) {
				screen = SCREEN_STORY;
				StoryView_restartText(view);
				StoryView_notify(view, "Partida cargada");
			} else {
				StoryView_notify(view, "No se pudo cargar una partida de esta historia");
			}
		} else if (screen == SCREEN_TITLE) {
			if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
				screen = SCREEN_STORY;
				StoryView_restartText(view);
			}
		} else if (screen == SCREEN_ENDING) {
			if (IsKeyPressed(KEY_ENTER)) {
				/* Reload the story too, because it holds the variables. */
				Engine_destroy(engine);
				StoryLoader_destroy(story);
				engine = NULL;
				story = _loadStory(jsonPath);
				if (story == NULL) break;
				engine = Engine_create(story);
				StoryView_restartText(view);
				screen = SCREEN_TITLE;
			}
		} else if (IsKeyPressed(KEY_F5)) {
			bool saved = Engine_saveState(engine, _savePath);
			StoryView_notify(view, saved ? "Partida guardada" : "No se pudo escribir .build/save.json");
		} else {
			_handleStoryInput(engine, view);
		}
		if (Engine_isFinished(engine)) screen = SCREEN_ENDING;

		StoryView_update(view, engine, GetFrameTime());
		StoryView_draw(view, engine, screen, title, FileExists(_savePath));
	}

	StoryView_destroy(view);
	Engine_destroy(engine);
	CloseAudioDevice();
	CloseWindow();
	StoryLoader_destroy(story);
	return 0;
}
