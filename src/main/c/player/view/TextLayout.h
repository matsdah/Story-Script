#ifndef TEXT_LAYOUT_HEADER
#define TEXT_LAYOUT_HEADER

#include <raylib.h>

/** A text split into lines that fit a given width. */
typedef struct {
	char ** lines;
	int count;
} TextLayout;

/**
 * Wraps a UTF-8 text by words. Line breaks in the text are kept, and a word
 * wider than the available width is split between characters.
 */
TextLayout TextLayout_create(Font font, float fontSize, float maxWidth, const char * text);
void TextLayout_destroy(TextLayout * layout);

#endif
