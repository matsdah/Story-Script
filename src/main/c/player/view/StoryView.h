#ifndef STORY_VIEW_HEADER
#define STORY_VIEW_HEADER

#include "../runtime/Engine.h"
#include <stdbool.h>

/**
 * Everything the reader sees. The view is laid out on a 1280x720 canvas that
 * is scaled to the window, and it never changes the state of the story.
 */
typedef struct StoryView StoryView;

typedef enum {
	SCREEN_TITLE,
	SCREEN_STORY,
	SCREEN_ENDING
} Screen;

/** Needs an open window. Destroy it before closing the window. */
StoryView * StoryView_create(void);
void StoryView_destroy(StoryView * view);

/** Call after the story moves on, so the next line starts from its beginning. */
void StoryView_restartText(StoryView * view);

/**
 * Finishes the line being revealed or turns to its next page. Returns false
 * when there is nothing left to show, so the story itself should advance.
 */
bool StoryView_advanceText(StoryView * view);

void StoryView_moveSelection(StoryView * view, const Engine * engine, int step);
int StoryView_getSelection(const StoryView * view);

/** Index of the choice under the mouse, or -1. */
int StoryView_getHoveredChoice(const StoryView * view, const Engine * engine);

/** Shows a short message for a couple of seconds. */
void StoryView_notify(StoryView * view, const char * message);

void StoryView_update(StoryView * view, const Engine * engine, float seconds);
void StoryView_draw(StoryView * view, const Engine * engine, Screen screen, const char * title, bool hasSave);

#endif
