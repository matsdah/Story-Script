#include "../../../main/c/player/runtime/Engine.h"
#include "../../../main/c/player/runtime/StoryLoader.h"
#include "../../../main/c/player/vendor/cJSON.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Saves at every point where a story waits for the reader, along every path,
 * and checks that a new game loaded from that file goes on exactly the same.
 *
 * The story must not use assets, because there is no window to load them.
 */

static const char * _savePath = ".build/save-test.json";
static const int _maxSteps = 200;
/* Path numbers to try. It must reach the product of the choices along the longest path. */
static const int _pathCount = 64;
static int _failures = 0;

typedef struct {
	Story * story;
	Engine * engine;
} Game;

static Game _startGame(const char * jsonPath) {
	Game game = { StoryLoader_load(jsonPath), NULL };
	if (game.story == NULL) {
		fprintf(stderr, "Cannot load %s\n", jsonPath);
		exit(2);
	}
	game.engine = Engine_create(game.story);
	return game;
}

static void _endGame(Game * game) {
	Engine_destroy(game->engine);
	StoryLoader_destroy(game->story);
}

/** What the reader sees: the line, the choices or the end. */
static void _describe(const Engine * engine, char * out, size_t size) {
	const char * text = Engine_getCurrentDialogueText(engine);
	int choices = Engine_getChoiceCount(engine);
	int used = snprintf(out, size, "%s|%s|%d", Engine_isFinished(engine) ? "end" : "wait", text != NULL ? text : "", choices);
	for (int i = 0; i < choices; i++) {
		used += snprintf(out + used, size - used, "|%s", Engine_getChoiceText(engine, i));
	}
}

/** Moves the story on. The digits of the path number say which choices to take. */
static void _step(Engine * engine, int * path) {
	int choices = Engine_getChoiceCount(engine);
	if (choices == 0) {
		Engine_advance(engine);
		return;
	}
	Engine_selectChoice(engine, *path % choices);
	*path /= choices;
}

static bool _sameState(const Engine * expected, const Engine * actual, int path, int savedAt, int step) {
	char a[512], b[512];
	_describe(expected, a, sizeof(a));
	_describe(actual, b, sizeof(b));
	if (strcmp(a, b) == 0) return true;
	fprintf(stderr, "path %d, saved at step %d: step %d should be '%s' but is '%s'\n", path, savedAt, step, a, b);
	_failures++;
	return false;
}

/** Saves after some steps and follows both games to the end. Returns false when the story ends before. */
static bool _checkSave(const char * jsonPath, int path, int savedAt) {
	Game original = _startGame(jsonPath);
	int rest = path;
	for (int i = 0; i < savedAt; i++) _step(original.engine, &rest);
	if (Engine_isFinished(original.engine)) {
		_endGame(&original);
		return false;
	}
	Game restored = _startGame(jsonPath);
	if (!Engine_saveState(original.engine, _savePath) || !Engine_loadState(restored.engine, _savePath)) {
		fprintf(stderr, "path %d, saved at step %d: cannot save and load\n", path, savedAt);
		_failures++;
	} else {
		int otherRest = rest;
		for (int i = savedAt; i < _maxSteps; i++) {
			if (!_sameState(original.engine, restored.engine, path, savedAt, i)) break;
			if (Engine_isFinished(original.engine)) break;
			_step(original.engine, &rest);
			_step(restored.engine, &otherRest);
		}
	}
	_endGame(&restored);
	_endGame(&original);
	return true;
}

/** A save that points to a missing place is refused, and the current game stays as it was. */
static void _checkDamagedSave(const char * jsonPath, const char * listPath) {
	Game game = _startGame(jsonPath);
	Engine_advance(game.engine);
	Engine_saveState(game.engine, _savePath);
	char * text = LoadFileText(_savePath);
	cJSON * root = cJSON_Parse(text);
	UnloadFileText(text);
	cJSON * frame = cJSON_GetArrayItem(cJSON_GetObjectItem(root, "stack"), 0);
	cJSON_ReplaceItemInObject(frame, "listPath", cJSON_CreateString(listPath));
	char * damaged = cJSON_Print(root);
	SaveFileText(_savePath, damaged);
	free(damaged);
	cJSON_Delete(root);

	char before[512], after[512];
	_describe(game.engine, before, sizeof(before));
	bool loaded = Engine_loadState(game.engine, _savePath);
	_describe(game.engine, after, sizeof(after));
	if (loaded || strcmp(before, after) != 0) {
		fprintf(stderr, "damaged path '%s': loaded=%d, before '%s', after '%s'\n", listPath, loaded, before, after);
		_failures++;
	}
	_endGame(&game);
}

const int main(const int length, const char ** arguments) {
	if (length < 2) {
		printf("Usage: storyscript-save-test <story.json>\n");
		return 2;
	}
	SetTraceLogLevel(LOG_WARNING);
	int saves = 0;
	for (int path = 0; path < _pathCount; path++) {
		for (int savedAt = 0; savedAt < _maxSteps && _checkSave(arguments[1], path, savedAt); savedAt++) saves++;
	}
	_checkDamagedSave(arguments[1], "");
	_checkDamagedSave(arguments[1], "scene:Missing");
	_checkDamagedSave(arguments[1], "scene:Parte 1/stmt:0/then");
	_checkDamagedSave(arguments[1], "scene:Parte 1/stmt:99/opt:0");
	remove(_savePath);
	printf("%d saves, %d failures\n", saves, _failures);
	return _failures == 0 ? 0 : 1;
}
