#include "TextLayout.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* ── Helpers ─────────────────────────────────────────────────────────── */

static void _appendLine(TextLayout * layout, const char * start, size_t length) {
	char * line = (char *) malloc(length + 1);
	memcpy(line, start, length);
	line[length] = '\0';
	layout->lines = (char **) realloc(layout->lines, (layout->count + 1) * sizeof(char *));
	layout->lines[layout->count++] = line;
}

static bool _fits(Font font, float fontSize, float maxWidth, const char * start, size_t length, char * scratch) {
	memcpy(scratch, start, length);
	scratch[length] = '\0';
	return MeasureTextEx(font, scratch, fontSize, 0).x <= maxWidth;
}

static size_t _characterLength(const char * text) {
	int length = 0;
	GetCodepointNext(text, &length);
	return length > 0 ? (size_t) length : 1;
}

/* ── Public API ──────────────────────────────────────────────────────── */

TextLayout TextLayout_create(Font font, float fontSize, float maxWidth, const char * text) {
	TextLayout layout = { NULL, 0 };
	if (text == NULL) return layout;
	char * scratch = (char *) malloc(strlen(text) + 1);
	const char * lineStart = text;
	const char * lineEnd = text; /* End of the last word that fits. */
	const char * cursor = text;

	while (*cursor != '\0') {
		if (*cursor == '\n') {
			_appendLine(&layout, lineStart, lineEnd - lineStart);
			lineStart = lineEnd = ++cursor;
			continue;
		}
		if (*cursor == ' ' || *cursor == '\t' || *cursor == '\r') {
			cursor++;
			continue;
		}
		const char * wordEnd = cursor + strcspn(cursor, " \t\r\n");
		if (_fits(font, fontSize, maxWidth, lineStart, wordEnd - lineStart, scratch)) {
			cursor = lineEnd = wordEnd;
			continue;
		}
		if (lineEnd != lineStart) {
			/* The word goes to the next line, without the spaces before it. */
			_appendLine(&layout, lineStart, lineEnd - lineStart);
			lineStart = lineEnd = cursor;
			continue;
		}
		/* A single word wider than the line: take as many characters as fit. */
		lineStart = cursor;
		const char * cut = cursor + _characterLength(cursor);
		while (cut < wordEnd) {
			size_t next = _characterLength(cut);
			if (!_fits(font, fontSize, maxWidth, lineStart, cut + next - lineStart, scratch)) break;
			cut += next;
		}
		if (cut >= wordEnd) {
			cursor = lineEnd = wordEnd;
			continue;
		}
		_appendLine(&layout, lineStart, cut - lineStart);
		lineStart = lineEnd = cursor = cut;
	}
	if (lineEnd != lineStart || layout.count == 0) {
		_appendLine(&layout, lineStart, lineEnd - lineStart);
	}
	free(scratch);
	return layout;
}

void TextLayout_destroy(TextLayout * layout) {
	if (layout == NULL) return;
	for (int i = 0; i < layout->count; i++) free(layout->lines[i]);
	free(layout->lines);
	layout->lines = NULL;
	layout->count = 0;
}
